#ifndef UI_OZONE_PLATFORM_KANSO_KANSO_WINDOW_H_
#define UI_OZONE_PLATFORM_KANSO_KANSO_WINDOW_H_

#include <optional>
#include <string>

#include "base/memory/raw_ptr.h"
#include "base/memory/scoped_refptr.h"
#include "base/memory/weak_ptr.h"
#include "ui/gfx/geometry/rect.h"
#include "ui/gfx/native_ui_types.h"
#include "ui/ozone/platform/kanso/kanso_ozone.h"
#include "ui/platform_window/platform_window.h"
#include "ui/platform_window/platform_window_delegate.h"
#include "ui/platform_window/platform_window_init_properties.h"

namespace ui {

class Event;
class KansoEventSource;

// One BWindow. The accelerated widget is the id libkanso_ozone gave it.
class KansoWindow : public PlatformWindow {
 public:
  KansoWindow(PlatformWindowDelegate* delegate,
              KansoEventSource* events,
              const PlatformWindowInitProperties& properties);
  KansoWindow(const KansoWindow&) = delete;
  KansoWindow& operator=(const KansoWindow&) = delete;
  ~KansoWindow() override;

  // False when app_server refused the window.
  bool Initialize(const PlatformWindowInitProperties& properties);

  gfx::AcceleratedWidget widget() const { return widget_; }

  // Input is sent straight to the delegate. The window can be deleted by any
  // of these calls.
  void DispatchInput(Event* event);
  void OnNativeBounds(const gfx::Rect& bounds);
  void OnNativeActivated(bool active);
  void OnNativeMinimized(bool minimized);
  void OnNativeClose();
  void OnCaptureLost();

  // PlatformWindow:
  void Show(bool inactive) override;
  void Hide() override;
  void Close() override;
  bool IsVisible() const override;
  void PrepareForShutdown() override;
  void SetBoundsInPixels(const gfx::Rect& bounds) override;
  gfx::Rect GetBoundsInPixels() const override;
  void SetBoundsInDIP(const gfx::Rect& bounds) override;
  gfx::Rect GetBoundsInDIP() const override;
  void SetTitle(const std::u16string& title) override;
  void SetCapture() override;
  void ReleaseCapture() override;
  bool HasCapture() const override;
  void SetFullscreen(bool fullscreen, int64_t target_display_id) override;
  void Maximize() override;
  void Minimize() override;
  void Restore() override;
  PlatformWindowState GetPlatformWindowState() const override;
  void Activate() override;
  void Deactivate() override;
  void SetUseNativeFrame(bool use_native_frame) override;
  bool ShouldUseNativeFrame() const override;
  void SetCursor(scoped_refptr<PlatformCursor> cursor) override;
  void MoveCursorTo(const gfx::Point& location) override;
  void ConfineCursorToBounds(const gfx::Rect& bounds) override;
  void SetRestoredBoundsInDIP(const gfx::Rect& bounds) override;
  gfx::Rect GetRestoredBoundsInDIP() const override;
  void SetWindowIcons(const gfx::ImageSkia& window_icon,
                      const gfx::ImageSkia& app_icon) override;
  void SizeConstraintsChanged() override;

 private:
  void ChangeState(int32_t native_state, PlatformWindowState state);
  void RefreshBounds();
  void DestroyNative();

  const raw_ptr<PlatformWindowDelegate> delegate_;
  const raw_ptr<KansoEventSource> events_;
  const PlatformWindowType type_;
  bool native_frame_;
  gfx::AcceleratedWidget widget_ = gfx::kNullAcceleratedWidget;
  gfx::Rect bounds_;
  std::optional<gfx::Rect> restored_bounds_;
  PlatformWindowState state_ = PlatformWindowState::kNormal;
  PlatformWindowState before_minimize_ = PlatformWindowState::kNormal;
  bool visible_ = false;
  bool active_ = false;
  int32_t cursor_ = KANSO_OZONE_CURSOR_DEFAULT;

  base::WeakPtrFactory<KansoWindow> weak_factory_{this};
};

}  // namespace ui

#endif  // UI_OZONE_PLATFORM_KANSO_KANSO_WINDOW_H_
