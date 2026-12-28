#include "ui/ozone/platform/kanso/kanso_canvas.h"

#include <errno.h>

#include "base/files/file_path.h"
#include "base/functional/bind.h"
#include "base/location.h"
#include "base/logging.h"
#include "base/task/sequenced_task_runner.h"
#include "base/time/time.h"
#include "skia/ext/legacy_display_globals.h"
#include "third_party/skia/include/core/SkCanvas.h"
#include "third_party/skia/include/core/SkImageInfo.h"
#include "third_party/skia/include/core/SkPixmap.h"
#include "third_party/skia/include/core/SkSurfaceProps.h"
#include "ui/gfx/vsync_provider.h"
#include "ui/ozone/platform/kanso/kanso_library.h"

namespace ui {

namespace {

constexpr base::TimeDelta kRetryDelay = base::Milliseconds(16);

}  // namespace

KansoCanvas::KansoCanvas(gfx::AcceleratedWidget widget) : widget_(widget) {}

KansoCanvas::~KansoCanvas() = default;

SkCanvas* KansoCanvas::GetCanvas() {
  return surface_->getCanvas();
}

void KansoCanvas::ResizeCanvas(const gfx::Size& viewport_size, float scale) {
  SkSurfaceProps props = skia::LegacyDisplayGlobals::GetSkSurfaceProps();
  surface_ = SkSurfaces::Raster(
      SkImageInfo::Make(viewport_size.width(), viewport_size.height(),
                        kBGRA_8888_SkColorType, kPremul_SkAlphaType),
      &props);
  pending_damage_ = gfx::Rect();
}

void KansoCanvas::PresentCanvas(const gfx::Rect& damage) {
  pending_damage_.Union(damage);
  if (!retry_scheduled_) {
    Flush();
  }
}

void KansoCanvas::Flush() {
  retry_scheduled_ = false;
  SkPixmap pixels;
  if (!surface_ || !surface_->peekPixels(&pixels)) {
    return;
  }
  pending_damage_.Intersect(gfx::Rect(pixels.width(), pixels.height()));
  if (pending_damage_.IsEmpty()) {
    return;
  }

  kanso_ozone_present frame = {};
  frame.x = pending_damage_.x();
  frame.y = pending_damage_.y();
  frame.width = pending_damage_.width();
  frame.height = pending_damage_.height();
  frame.src = static_cast<const uint8_t*>(
      pixels.addr(pending_damage_.x(), pending_damage_.y()));
  frame.src_stride = static_cast<int32_t>(pixels.rowBytes());

  const int status = KansoLibrary::Get()->window_present(
      static_cast<int32_t>(widget_), &frame);
  // The window is locked while it is hidden or busy. Nothing else would draw
  // this frame again, so it has to be kept.
  if (status == -EBUSY) {
    retry_scheduled_ = true;
    base::SequencedTaskRunner::GetCurrentDefault()->PostDelayedTask(
        FROM_HERE,
        base::BindOnce(&KansoCanvas::Flush, weak_factory_.GetWeakPtr()),
        kRetryDelay);
    return;
  }
  // -EINVAL is damage outside a window that just shrank, and -ENOENT is a
  // window that was closed.
  if (status != 0 && status != -EINVAL && status != -ENOENT) {
    LOG(ERROR) << "Present failed on window " << widget_ << ": " << status;
  }
  pending_damage_ = gfx::Rect();
}

std::unique_ptr<gfx::VSyncProvider> KansoCanvas::CreateVSyncProvider() {
  return nullptr;
}

KansoSurfaceFactory::KansoSurfaceFactory()
    : HeadlessSurfaceFactory(base::FilePath()) {}

KansoSurfaceFactory::~KansoSurfaceFactory() = default;

std::unique_ptr<SurfaceOzoneCanvas> KansoSurfaceFactory::CreateCanvasForWidget(
    gfx::AcceleratedWidget widget) {
  // Window ids only mean something in the process that opened app_server.
  if (!KansoLibrary::Get()) {
    return nullptr;
  }
  return std::make_unique<KansoCanvas>(widget);
}

}  // namespace ui
