#ifndef UI_OZONE_PLATFORM_KANSO_KANSO_CANVAS_H_
#define UI_OZONE_PLATFORM_KANSO_KANSO_CANVAS_H_

#include <memory>

#include "base/memory/weak_ptr.h"
#include "third_party/skia/include/core/SkRefCnt.h"
#include "third_party/skia/include/core/SkSurface.h"
#include "ui/gfx/geometry/rect.h"
#include "ui/gfx/native_ui_types.h"
#include "ui/ozone/platform/headless/headless_surface_factory.h"
#include "ui/ozone/public/surface_ozone_canvas.h"

namespace ui {

// Software frames for one native window. Lives on the compositor thread.
class KansoCanvas : public SurfaceOzoneCanvas {
 public:
  explicit KansoCanvas(gfx::AcceleratedWidget widget);
  KansoCanvas(const KansoCanvas&) = delete;
  KansoCanvas& operator=(const KansoCanvas&) = delete;
  ~KansoCanvas() override;

  // SurfaceOzoneCanvas:
  SkCanvas* GetCanvas() override;
  void ResizeCanvas(const gfx::Size& viewport_size, float scale) override;
  void PresentCanvas(const gfx::Rect& damage) override;
  std::unique_ptr<gfx::VSyncProvider> CreateVSyncProvider() override;

 private:
  void Flush();

  const gfx::AcceleratedWidget widget_;
  sk_sp<SkSurface> surface_;
  gfx::Rect pending_damage_;
  bool retry_scheduled_ = false;
  base::WeakPtrFactory<KansoCanvas> weak_factory_{this};
};

// Offscreen GL (WebGL on SwiftShader) is the headless platform's. Windows are
// drawn with KansoCanvas.
class KansoSurfaceFactory : public HeadlessSurfaceFactory {
 public:
  KansoSurfaceFactory();
  ~KansoSurfaceFactory() override;

  std::unique_ptr<SurfaceOzoneCanvas> CreateCanvasForWidget(
      gfx::AcceleratedWidget widget) override;
};

}  // namespace ui

#endif  // UI_OZONE_PLATFORM_KANSO_KANSO_CANVAS_H_
