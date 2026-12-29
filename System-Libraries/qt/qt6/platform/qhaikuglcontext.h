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

#ifndef QHAIKUGLCONTEXT_H
#define QHAIKUGLCONTEXT_H

#include <qpa/qplatformopenglcontext.h>
#include <QtGui/QSurfaceFormat>
#include <QtCore/QHash>
#include <QtCore/QList>
#include <QtCore/QSize>

QT_BEGIN_NAMESPACE

// OpenGL through EGL with no window surface, as BGLView in Kanso OS does it.
// Each context draws a window into a framebuffer object of its own, and
// swapBuffers() copies the pixels into the window's bitmap.
//
// A program has to ask for it with KANSO_QT_OPENGL=1.
class QHaikuGLContext : public QPlatformOpenGLContext
{
public:
	QHaikuGLContext(QOpenGLContext *context);
	~QHaikuGLContext();

	static bool isAvailable();
	static void surfaceDestroyed(QPlatformSurface *surface);

	bool makeCurrent(QPlatformSurface *surface) override;
	void doneCurrent() override;
	void swapBuffers(QPlatformSurface *surface) override;
	QFunctionPointer getProcAddress(const char *procName) override;
	GLuint defaultFramebufferObject(QPlatformSurface *surface) const override;

	QSurfaceFormat format() const override { return m_format; }
	bool isSharing() const override { return m_shared; }
	bool isValid() const override { return m_context != nullptr; }

private:
	struct Target {
		GLuint framebuffer = 0;
		GLuint color = 0;
		GLuint depthStencil = 0;
		QSize size;
	};

	bool prepareTarget(Target &target, const QSize &size);
	void deleteTarget(const Target &target);
	void readPixels(const Target &target, void *bits, int bytesPerRow);

	void *m_context;
	bool m_shared;
	QSurfaceFormat m_format;
	QHash<QPlatformSurface *, Target> m_targets;
	QList<Target> m_dead;
};

QT_END_NAMESPACE

#endif // QHAIKUGLCONTEXT_H
