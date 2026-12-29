/****************************************************************************
**
** Copyright (C) 2017 The Qt Company Ltd.
** Copyright (C) 2015-2022 Gerasim Troeglazov,
** Contact: 3dEyes@gmail.com
**
** This file is part of the plugins of the Qt Toolkit.
**
** $QT_BEGIN_LICENSE:LGPL$
** Commercial License Usage
** Licensees holding valid commercial Qt licenses may use this file in
** accordance with the commercial license agreement provided with the
** Software or, alternatively, in accordance with the terms contained in
** a written agreement between you and The Qt Company. For licensing terms
** and conditions see https://www.qt.io/terms-conditions. For further
** information use the contact form at https://www.qt.io/contact-us.
**
** GNU Lesser General Public License Usage
** Alternatively, this file may be used under the terms of the GNU Lesser
** General Public License version 3 as published by the Free Software
** Foundation and appearing in the file LICENSE.LGPL3 included in the
** packaging of this file. Please review the following information to
** ensure the GNU Lesser General Public License version 3 requirements
** will be met: https://www.gnu.org/licenses/lgpl-3.0.html.
**
** GNU General Public License Usage
** Alternatively, this file may be used under the terms of the GNU
** General Public License version 2.0 or (at your option) the GNU General
** Public license version 3 or any later version approved by the KDE Free
** Qt Foundation. The licenses are as published by the Free Software
** Foundation and appearing in the file LICENSE.GPL2 and LICENSE.GPL3
** included in the packaging of this file. Please review the following
** information to ensure the GNU General Public License requirements will
** be met: https://www.gnu.org/licenses/gpl-2.0.html and
** https://www.gnu.org/licenses/gpl-3.0.html.
**
** $QT_END_LICENSE$
**
****************************************************************************/

#include "qhaikuglcontext.h"
#include "qhaikuoffscreensurface.h"
#include "qhaikuwindow.h"

#include <QtCore/QLoggingCategory>
#include <QtCore/QMutex>
#include <QtGui/QOpenGLContext>
#include <QtGui/QWindow>
#include <qpa/qwindowsysteminterface.h>

#include <Bitmap.h>

#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <GL/gl.h>
#include <GL/glext.h>

#include <dlfcn.h>
#include <stdlib.h>
#include <string.h>

#include <vector>

QT_BEGIN_NAMESPACE

Q_LOGGING_CATEGORY(lcQpaOpenGLContext, "qt.qpa.openglcontext", QtWarningMsg);

namespace {

// Programs that do not use OpenGL load this plug-in too, so nothing here is
// linked: the plug-in looks EGL up when a program asks for OpenGL.
struct Egl {
	PFNEGLGETPLATFORMDISPLAYPROC getPlatformDisplay;
	PFNEGLINITIALIZEPROC initialize;
	PFNEGLBINDAPIPROC bindAPI;
	PFNEGLCHOOSECONFIGPROC chooseConfig;
	PFNEGLCREATECONTEXTPROC createContext;
	PFNEGLDESTROYCONTEXTPROC destroyContext;
	PFNEGLMAKECURRENTPROC makeCurrent;
	PFNEGLGETCURRENTCONTEXTPROC getCurrentContext;
	PFNEGLGETPROCADDRESSPROC getProcAddress;
	PFNEGLGETERRORPROC getError;
	EGLDisplay display = EGL_NO_DISPLAY;
	EGLConfig config = nullptr;

	Egl()
	{
		void *library = dlopen("libEGL.so.1", RTLD_LAZY | RTLD_LOCAL);
		if (library == nullptr) {
			qCWarning(lcQpaOpenGLContext, "%s", dlerror());
			return;
		}
		bool found = true;
		auto resolve = [&](auto &function, const char *name) {
			function = reinterpret_cast<std::decay_t<decltype(function)>>(
				dlsym(library, name));
			if (function == nullptr) {
				qCWarning(lcQpaOpenGLContext, "libEGL.so.1 has no %s", name);
				found = false;
			}
		};
		resolve(getPlatformDisplay, "eglGetPlatformDisplay");
		resolve(initialize, "eglInitialize");
		resolve(bindAPI, "eglBindAPI");
		resolve(chooseConfig, "eglChooseConfig");
		resolve(createContext, "eglCreateContext");
		resolve(destroyContext, "eglDestroyContext");
		resolve(makeCurrent, "eglMakeCurrent");
		resolve(getCurrentContext, "eglGetCurrentContext");
		resolve(getProcAddress, "eglGetProcAddress");
		resolve(getError, "eglGetError");
		if (!found)
			return;

		EGLDisplay candidate = getPlatformDisplay(EGL_PLATFORM_SURFACELESS_MESA,
			EGL_DEFAULT_DISPLAY, nullptr);
		if (candidate == EGL_NO_DISPLAY
				|| !initialize(candidate, nullptr, nullptr)
				|| !bindAPI(EGL_OPENGL_API)) {
			qCWarning(lcQpaOpenGLContext, "EGL does not start (%#x)", getError());
			return;
		}
		// The default for EGL_SURFACE_TYPE is EGL_WINDOW_BIT, and no config
		// of this display has it.
		const EGLint attributes[] = {
			EGL_SURFACE_TYPE, EGL_DONT_CARE,
			EGL_RENDERABLE_TYPE, EGL_OPENGL_BIT,
			EGL_RED_SIZE, 8, EGL_GREEN_SIZE, 8, EGL_BLUE_SIZE, 8,
			EGL_ALPHA_SIZE, 8, EGL_DEPTH_SIZE, 24, EGL_STENCIL_SIZE, 8,
			EGL_NONE
		};
		EGLint count = 0;
		if (!chooseConfig(candidate, attributes, &config, 1, &count) || count < 1) {
			qCWarning(lcQpaOpenGLContext, "EGL has no 24-bit depth config (%#x)",
				getError());
			return;
		}
		display = candidate;
	}
};

const Egl &egl()
{
	static const Egl instance;
	return instance;
}

template <typename Function>
Function gl(const char *name)
{
	return reinterpret_cast<Function>(egl().getProcAddress(name));
}

// The functions the plug-in calls itself. They are the same for every
// context of the one EGL display.
struct Gl {
	PFNGLGENFRAMEBUFFERSPROC genFramebuffers = gl<PFNGLGENFRAMEBUFFERSPROC>("glGenFramebuffers");
	PFNGLBINDFRAMEBUFFERPROC bindFramebuffer = gl<PFNGLBINDFRAMEBUFFERPROC>("glBindFramebuffer");
	PFNGLDELETEFRAMEBUFFERSPROC deleteFramebuffers = gl<PFNGLDELETEFRAMEBUFFERSPROC>("glDeleteFramebuffers");
	PFNGLGENRENDERBUFFERSPROC genRenderbuffers = gl<PFNGLGENRENDERBUFFERSPROC>("glGenRenderbuffers");
	PFNGLBINDRENDERBUFFERPROC bindRenderbuffer = gl<PFNGLBINDRENDERBUFFERPROC>("glBindRenderbuffer");
	PFNGLDELETERENDERBUFFERSPROC deleteRenderbuffers = gl<PFNGLDELETERENDERBUFFERSPROC>("glDeleteRenderbuffers");
	PFNGLRENDERBUFFERSTORAGEPROC renderbufferStorage = gl<PFNGLRENDERBUFFERSTORAGEPROC>("glRenderbufferStorage");
	PFNGLFRAMEBUFFERRENDERBUFFERPROC framebufferRenderbuffer = gl<PFNGLFRAMEBUFFERRENDERBUFFERPROC>("glFramebufferRenderbuffer");
	PFNGLCHECKFRAMEBUFFERSTATUSPROC checkFramebufferStatus = gl<PFNGLCHECKFRAMEBUFFERSTATUSPROC>("glCheckFramebufferStatus");
	PFNGLBINDBUFFERPROC bindBuffer = gl<PFNGLBINDBUFFERPROC>("glBindBuffer");
	decltype(&glGetIntegerv) getIntegerv = gl<decltype(&glGetIntegerv)>("glGetIntegerv");
	decltype(&glGetString) getString = gl<decltype(&glGetString)>("glGetString");
	decltype(&glPixelStorei) pixelStorei = gl<decltype(&glPixelStorei)>("glPixelStorei");
	decltype(&glReadPixels) readPixels = gl<decltype(&glReadPixels)>("glReadPixels");
	decltype(&glViewport) viewport = gl<decltype(&glViewport)>("glViewport");
};

const Gl &functions()
{
	static const Gl instance;
	return instance;
}

QMutex sContextsLock;
QList<QHaikuGLContext *> sContexts;

} // namespace


bool QHaikuGLContext::isAvailable()
{
	const char *wanted = getenv("KANSO_QT_OPENGL");
	return wanted != nullptr && strcmp(wanted, "1") == 0
		&& egl().display != EGL_NO_DISPLAY;
}


QHaikuGLContext::QHaikuGLContext(QOpenGLContext *context)
	: QPlatformOpenGLContext()
	, m_context(nullptr)
	, m_shared(false)
	, m_format(context->format())
{
	const Egl &e = egl();
	if (m_format.renderableType() == QSurfaceFormat::DefaultRenderableType)
		m_format.setRenderableType(QSurfaceFormat::OpenGL);
	if (e.display == EGL_NO_DISPLAY
			|| m_format.renderableType() != QSurfaceFormat::OpenGL)
		return;

	// Up to 3.1 there are no profiles. Asking for no version gets the newest
	// one that still has every old function.
	std::vector<EGLint> attributes;
	const int version = m_format.majorVersion() * 10 + m_format.minorVersion();
	if (version >= 32) {
		const bool core = m_format.profile() == QSurfaceFormat::CoreProfile;
		attributes = {
			EGL_CONTEXT_MAJOR_VERSION, m_format.majorVersion(),
			EGL_CONTEXT_MINOR_VERSION, m_format.minorVersion(),
			EGL_CONTEXT_OPENGL_PROFILE_MASK, core
				? EGL_CONTEXT_OPENGL_CORE_PROFILE_BIT
				: EGL_CONTEXT_OPENGL_COMPATIBILITY_PROFILE_BIT
		};
	}
	attributes.push_back(EGL_NONE);

	void *share = nullptr;
	if (QPlatformOpenGLContext *handle = context->shareHandle())
		share = static_cast<QHaikuGLContext *>(handle)->m_context;

	e.bindAPI(EGL_OPENGL_API);
	m_context = e.createContext(e.display, e.config, share, attributes.data());
	if (m_context == nullptr && share != nullptr) {
		share = nullptr;
		m_context = e.createContext(e.display, e.config, nullptr, attributes.data());
	}
	if (m_context == nullptr) {
		qCWarning(lcQpaOpenGLContext, "No OpenGL %d.%d context (%#x)",
			m_format.majorVersion(), m_format.minorVersion(), e.getError());
		return;
	}
	m_shared = share != nullptr;

	// Tell Qt what it got: it chooses its shaders from this.
	const EGLContext before = e.getCurrentContext();
	if (before == EGL_NO_CONTEXT
			&& e.makeCurrent(e.display, EGL_NO_SURFACE, EGL_NO_SURFACE, m_context)) {
		const Gl &f = functions();
		GLint major = 0;
		GLint minor = 0;
		GLint profile = 0;
		f.getIntegerv(GL_MAJOR_VERSION, &major);
		f.getIntegerv(GL_MINOR_VERSION, &minor);
		if (major * 10 + minor >= 32)
			f.getIntegerv(GL_CONTEXT_PROFILE_MASK, &profile);
		if (major > 0)
			m_format.setVersion(major, minor);
		m_format.setProfile((profile & GL_CONTEXT_CORE_PROFILE_BIT) != 0
			? QSurfaceFormat::CoreProfile
			: profile != 0 ? QSurfaceFormat::CompatibilityProfile
				: QSurfaceFormat::NoProfile);
		m_format.setOption(QSurfaceFormat::DeprecatedFunctions,
			(profile & GL_CONTEXT_CORE_PROFILE_BIT) == 0);
		qCDebug(lcQpaOpenGLContext, "%s, %s",
			reinterpret_cast<const char *>(f.getString(GL_RENDERER)),
			reinterpret_cast<const char *>(f.getString(GL_VERSION)));
		e.makeCurrent(e.display, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
	}
	m_format.setRedBufferSize(8);
	m_format.setGreenBufferSize(8);
	m_format.setBlueBufferSize(8);
	m_format.setAlphaBufferSize(8);
	m_format.setDepthBufferSize(24);
	m_format.setStencilBufferSize(8);
	m_format.setSamples(0);
	m_format.setStereo(false);
	m_format.setSwapBehavior(QSurfaceFormat::DoubleBuffer);

	QMutexLocker locker(&sContextsLock);
	sContexts.append(this);
}


QHaikuGLContext::~QHaikuGLContext()
{
	{
		QMutexLocker locker(&sContextsLock);
		sContexts.removeAll(this);
	}
	// The framebuffers belong to the context and go with it. The
	// renderbuffers are shared, so they have to be deleted.
	const Egl &e = egl();
	if (m_context == nullptr)
		return;
	const EGLContext before = e.getCurrentContext();
	if (e.makeCurrent(e.display, EGL_NO_SURFACE, EGL_NO_SURFACE, m_context)) {
		for (const Target &target : std::as_const(m_targets))
			deleteTarget(target);
		for (const Target &target : std::as_const(m_dead))
			deleteTarget(target);
	}
	e.makeCurrent(e.display, EGL_NO_SURFACE, EGL_NO_SURFACE,
		before == m_context ? EGL_NO_CONTEXT : before);
	e.destroyContext(e.display, m_context);
}


void QHaikuGLContext::surfaceDestroyed(QPlatformSurface *surface)
{
	QMutexLocker locker(&sContextsLock);
	for (QHaikuGLContext *context : std::as_const(sContexts)) {
		auto found = context->m_targets.find(surface);
		if (found != context->m_targets.end()) {
			context->m_dead.append(found.value());
			context->m_targets.erase(found);
		}
	}
}


QFunctionPointer QHaikuGLContext::getProcAddress(const char *procName)
{
	return reinterpret_cast<QFunctionPointer>(egl().getProcAddress(procName));
}


bool QHaikuGLContext::prepareTarget(Target &target, const QSize &size)
{
	if (target.framebuffer != 0 && target.size == size)
		return true;
	deleteTarget(target);
	target = Target();

	const Gl &f = functions();
	GLint renderbuffer = 0;
	f.getIntegerv(GL_RENDERBUFFER_BINDING, &renderbuffer);
	f.genFramebuffers(1, &target.framebuffer);
	f.bindFramebuffer(GL_FRAMEBUFFER, target.framebuffer);
	f.genRenderbuffers(1, &target.color);
	f.bindRenderbuffer(GL_RENDERBUFFER, target.color);
	f.renderbufferStorage(GL_RENDERBUFFER, GL_RGBA8, size.width(), size.height());
	f.framebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0,
		GL_RENDERBUFFER, target.color);
	f.genRenderbuffers(1, &target.depthStencil);
	f.bindRenderbuffer(GL_RENDERBUFFER, target.depthStencil);
	f.renderbufferStorage(GL_RENDERBUFFER, GL_DEPTH24_STENCIL8,
		size.width(), size.height());
	f.framebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT,
		GL_RENDERBUFFER, target.depthStencil);
	f.bindRenderbuffer(GL_RENDERBUFFER, renderbuffer);

	const GLenum status = f.checkFramebufferStatus(GL_FRAMEBUFFER);
	if (status != GL_FRAMEBUFFER_COMPLETE) {
		qCWarning(lcQpaOpenGLContext, "Framebuffer %dx%d is not complete (%#x)",
			size.width(), size.height(), status);
		deleteTarget(target);
		target = Target();
		return false;
	}
	target.size = size;
	return true;
}


void QHaikuGLContext::deleteTarget(const Target &target)
{
	const Gl &f = functions();
	if (target.framebuffer != 0)
		f.deleteFramebuffers(1, &target.framebuffer);
	if (target.color != 0)
		f.deleteRenderbuffers(1, &target.color);
	if (target.depthStencil != 0)
		f.deleteRenderbuffers(1, &target.depthStencil);
}


bool QHaikuGLContext::makeCurrent(QPlatformSurface *surface)
{
	const Egl &e = egl();
	if (m_context == nullptr || !surface->surface()->supportsOpenGL())
		return false;

	const QSize size = surface->surface()->size();
	if (size.isEmpty())
		return false;
	if (surface->surface()->surfaceClass() == QSurface::Window
			&& !static_cast<QHaikuWindow *>(surface)->makeCurrent())
		return false;

	e.bindAPI(EGL_OPENGL_API);
	if (!e.makeCurrent(e.display, EGL_NO_SURFACE, EGL_NO_SURFACE, m_context)) {
		qCWarning(lcQpaOpenGLContext, "eglMakeCurrent failed (%#x)", e.getError());
		return false;
	}

	QMutexLocker locker(&sContextsLock);
	for (const Target &target : std::as_const(m_dead))
		deleteTarget(target);
	m_dead.clear();
	Target &target = m_targets[surface];
	if (!prepareTarget(target, size))
		return false;
	functions().bindFramebuffer(GL_FRAMEBUFFER, target.framebuffer);
	return true;
}


void QHaikuGLContext::doneCurrent()
{
	const Egl &e = egl();
	e.makeCurrent(e.display, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
}


GLuint QHaikuGLContext::defaultFramebufferObject(QPlatformSurface *surface) const
{
	QMutexLocker locker(&sContextsLock);
	return m_targets.value(surface).framebuffer;
}


// Copy the picture out. Row 0 is the bottom one in OpenGL and the top one in
// a bitmap. The program's own OpenGL state stays as it was.
void QHaikuGLContext::readPixels(const Target &target, void *bits, int bytesPerRow)
{
	const Gl &f = functions();
	const GLenum names[] = {
		GL_PACK_ALIGNMENT, GL_PACK_ROW_LENGTH, GL_PACK_SKIP_ROWS, GL_PACK_SKIP_PIXELS
	};
	GLint saved[4];
	GLint framebuffer = 0;
	GLint buffer = 0;
	for (int i = 0; i < 4; i++) {
		f.getIntegerv(names[i], &saved[i]);
		f.pixelStorei(names[i], i == 0 ? 4 : 0);
	}
	f.getIntegerv(GL_READ_FRAMEBUFFER_BINDING, &framebuffer);
	f.getIntegerv(GL_PIXEL_PACK_BUFFER_BINDING, &buffer);
	f.bindBuffer(GL_PIXEL_PACK_BUFFER, 0);
	f.bindFramebuffer(GL_READ_FRAMEBUFFER, target.framebuffer);

	const int width = target.size.width();
	const int height = target.size.height();
	f.pixelStorei(GL_PACK_ROW_LENGTH, bytesPerRow / 4);
	f.readPixels(0, 0, width, height, GL_BGRA, GL_UNSIGNED_BYTE, bits);

	f.bindFramebuffer(GL_READ_FRAMEBUFFER, framebuffer);
	f.bindBuffer(GL_PIXEL_PACK_BUFFER, buffer);
	for (int i = 0; i < 4; i++)
		f.pixelStorei(names[i], saved[i]);

	char *top = static_cast<char *>(bits);
	char *bottom = top + size_t(height - 1) * bytesPerRow;
	std::vector<char> row(size_t(width) * 4);
	for (; top < bottom; top += bytesPerRow, bottom -= bytesPerRow) {
		memcpy(row.data(), top, row.size());
		memcpy(top, bottom, row.size());
		memcpy(bottom, row.data(), row.size());
	}
}


void QHaikuGLContext::swapBuffers(QPlatformSurface *surface)
{
	if (surface->surface()->surfaceClass() != QSurface::Window)
		return;

	QHaikuWindow *window = static_cast<QHaikuWindow *>(surface);
	Target target;
	{
		QMutexLocker locker(&sContextsLock);
		target = m_targets.value(surface);
	}
	BBitmap *bitmap = window->openGLRenderBitmap();
	if (target.framebuffer == 0 || bitmap == NULL
			|| target.size.width() != bitmap->Bounds().IntegerWidth() + 1
			|| target.size.height() != bitmap->Bounds().IntegerHeight() + 1)
		return;
	readPixels(target, bitmap->Bits(), bitmap->BytesPerRow());

	QHaikuSurfaceView *view = QHaikuWindow::viewForWinId(window->window()->winId());
	window->swapBuffers();

	if (window->openGLBitmap() != NULL) {
		if (window->window()->isTopLevel()) {
			if (view->LockLooperWithTimeout(10000) == B_OK) {
				QHaikuWindow *topHaikuWin = QHaikuWindow::windowForWinId(window->topLevelWindow()->winId());

				view->SetDrawingMode(B_OP_COPY);
				BRegion region = topHaikuWin->getClippingRegion();
				view->ConstrainClippingRegion(&region);
				view->DrawBitmapAsync(window->openGLBitmap());
				BRegion allregion(BRect(0, 0, window->window()->width(), window->window()->height()));
				allregion.Exclude(&region);
				view->ConstrainClippingRegion(&allregion);

				for (int i = 0; i < topHaikuWin->fakeChildList()->size(); ++i) {
					QHaikuWindow *win = topHaikuWin->fakeChildList()->at(i);
					if (!win->window()->isTopLevel() && win->window()->isVisible()) {
						QPoint origin = win->mapToGlobal(QPoint()) - topHaikuWin->mapToGlobal(QPoint());
						view->DrawBitmapAsync(win->openGLBitmap(), BPoint(origin.x(), origin.y()));
					}
				}

				view->Sync();
				view->UnlockLooper();
			} else {
				window->exposeLater();
			}
		} else {
			QHaikuWindow *topWindow = QHaikuWindow::windowForWinId(window->topLevelWindow()->winId());
			view = QHaikuWindow::viewForWinId(window->topLevelWindow()->winId());

			QPoint origin = window->window()->mapToGlobal(QPoint()) - topWindow->window()->mapToGlobal(QPoint());
			QRect invalidateRect(origin.x(), origin.y(), window->window()->width(), window->window()->height());
			QWindowSystemInterface::handleExposeEvent(topWindow->window(), invalidateRect);
		}
	}
}

QT_END_NAMESPACE
