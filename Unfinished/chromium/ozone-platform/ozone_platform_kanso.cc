#include "ui/ozone/platform/kanso/ozone_platform_kanso.h"

#include <memory>
#include <utility>

#include "base/logging.h"
#include "ui/base/cursor/cursor_factory.h"
#include "ui/base/ime/input_method_minimal.h"
#include "ui/display/types/native_display_delegate.h"
#include "ui/events/ozone/layout/keyboard_layout_engine_manager.h"
#include "ui/events/ozone/layout/stub/stub_keyboard_layout_engine.h"
#include "ui/ozone/common/bitmap_cursor_factory.h"
#include "ui/ozone/common/stub_overlay_manager.h"
#include "ui/ozone/platform/kanso/kanso_canvas.h"
#include "ui/ozone/platform/kanso/kanso_event_source.h"
#include "ui/ozone/platform/kanso/kanso_library.h"
#include "ui/ozone/platform/kanso/kanso_screen.h"
#include "ui/ozone/platform/kanso/kanso_window.h"
#include "ui/ozone/public/gpu_platform_support_host.h"
#include "ui/ozone/public/ozone_platform.h"
#include "ui/ozone/public/stub_input_controller.h"
#include "ui/ozone/public/system_input_injector.h"
#include "ui/platform_window/platform_window_init_properties.h"

namespace ui {

namespace {

constexpr char kSignature[] = "application/x-vnd.kanso-chromium";

class OzonePlatformKanso : public OzonePlatform {
 public:
  OzonePlatformKanso() = default;
  OzonePlatformKanso(const OzonePlatformKanso&) = delete;
  OzonePlatformKanso& operator=(const OzonePlatformKanso&) = delete;
  ~OzonePlatformKanso() override = default;

  // OzonePlatform:
  SurfaceFactoryOzone* GetSurfaceFactoryOzone() override {
    return surface_factory_.get();
  }
  OverlayManagerOzone* GetOverlayManager() override {
    return overlay_manager_.get();
  }
  CursorFactory* GetCursorFactory() override { return cursor_factory_.get(); }
  InputController* GetInputController() override {
    return input_controller_.get();
  }
  GpuPlatformSupportHost* GetGpuPlatformSupportHost() override {
    return gpu_platform_support_host_.get();
  }
  std::unique_ptr<SystemInputInjector> CreateSystemInputInjector() override {
    return nullptr;
  }
  std::unique_ptr<PlatformWindow> CreatePlatformWindow(
      PlatformWindowDelegate* delegate,
      PlatformWindowInitProperties properties) override {
    auto window = std::make_unique<KansoWindow>(delegate, event_source_.get(),
                                                properties);
    if (!window->Initialize(properties)) {
      return nullptr;
    }
    return window;
  }
  std::unique_ptr<display::NativeDisplayDelegate> CreateNativeDisplayDelegate()
      override {
    return nullptr;
  }
  std::unique_ptr<PlatformScreen> CreateScreen() override {
    return std::make_unique<KansoScreen>(event_source_.get());
  }
  void InitScreen(PlatformScreen* screen) override {}
  std::unique_ptr<InputMethod> CreateInputMethod(
      ImeKeyEventDispatcher* ime_key_event_dispatcher,
      gfx::AcceleratedWidget widget) override {
    return std::make_unique<InputMethodMinimal>(ime_key_event_dispatcher);
  }
  // app_server has no per-pixel window alpha.
  bool IsWindowCompositingSupported() const override { return false; }

  void PostCreateMainMessageLoop(
      base::OnceCallback<void()> shutdown_cb,
      scoped_refptr<base::SingleThreadTaskRunner> user_input_task_runner)
      override {
    event_source_->StartWatching();
  }
  void PostMainMessageLoopRun() override { event_source_->StopWatching(); }

 private:
  bool InitializeUI(const InitParams& params) override {
    const KansoLibrary* library = KansoLibrary::Get();
    if (!library) {
      return false;
    }
    int32_t event_fd = -1;
    const int status = library->initialize(kSignature, &event_fd);
    if (status != 0) {
      LOG(ERROR) << "Cannot connect to app_server: " << status;
      return false;
    }
    event_source_ = std::make_unique<KansoEventSource>(event_fd);
    surface_factory_ = std::make_unique<KansoSurfaceFactory>();
    keyboard_layout_engine_ = std::make_unique<StubKeyboardLayoutEngine>();
    KeyboardLayoutEngineManager::SetKeyboardLayoutEngine(
        keyboard_layout_engine_.get());
    overlay_manager_ = std::make_unique<StubOverlayManager>();
    input_controller_ = std::make_unique<StubInputController>();
    cursor_factory_ = std::make_unique<BitmapCursorFactory>();
    gpu_platform_support_host_.reset(CreateStubGpuPlatformSupportHost());
    return true;
  }

  void InitializeGPU(const InitParams& params) override {
    if (!surface_factory_) {
      surface_factory_ = std::make_unique<KansoSurfaceFactory>();
    }
  }

  std::unique_ptr<KeyboardLayoutEngine> keyboard_layout_engine_;
  std::unique_ptr<KansoEventSource> event_source_;
  std::unique_ptr<KansoSurfaceFactory> surface_factory_;
  std::unique_ptr<CursorFactory> cursor_factory_;
  std::unique_ptr<InputController> input_controller_;
  std::unique_ptr<GpuPlatformSupportHost> gpu_platform_support_host_;
  std::unique_ptr<OverlayManagerOzone> overlay_manager_;
};

}  // namespace

OzonePlatform* CreateOzonePlatformKanso() {
  return new OzonePlatformKanso();
}

}  // namespace ui
