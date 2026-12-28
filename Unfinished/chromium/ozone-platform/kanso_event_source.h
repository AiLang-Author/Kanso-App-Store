#ifndef UI_OZONE_PLATFORM_KANSO_KANSO_EVENT_SOURCE_H_
#define UI_OZONE_PLATFORM_KANSO_KANSO_EVENT_SOURCE_H_

#include <map>
#include <set>

#include "base/memory/raw_ptr.h"
#include "base/message_loop/message_pump_for_ui.h"
#include "ui/events/platform/platform_event_source.h"
#include "ui/gfx/geometry/point.h"
#include "ui/gfx/native_ui_types.h"
#include "ui/ozone/platform/kanso/kanso_ozone.h"

namespace ui {

class KansoWindow;

// Reads the event pipe of libkanso_ozone on the UI thread.
class KansoEventSource : public PlatformEventSource,
                         public base::MessagePumpForUI::FdWatcher {
 public:
  explicit KansoEventSource(int event_fd);
  KansoEventSource(const KansoEventSource&) = delete;
  KansoEventSource& operator=(const KansoEventSource&) = delete;
  ~KansoEventSource() override;

  void StartWatching();
  void StopWatching();

  void AddWindow(KansoWindow* window);
  void RemoveWindow(KansoWindow* window);
  KansoWindow* GetWindow(gfx::AcceleratedWidget widget) const;
  KansoWindow* GetWindowAt(const gfx::Point& point_px) const;

  void SetCapture(KansoWindow* window);
  void ReleaseCapture(KansoWindow* window);
  const KansoWindow* capture() const { return capture_; }

  // The last pointer position seen by any of our windows, in screen pixels.
  gfx::Point cursor_px() const { return cursor_px_; }

 private:
  // base::MessagePumpForUI::FdWatcher:
  void OnFileCanReadWithoutBlocking(int fd) override;
  void OnFileCanWriteWithoutBlocking(int fd) override;

  void Dispatch(const kanso_ozone_event& event);
  void DispatchPointer(KansoWindow* window, const kanso_ozone_event& event);
  void DispatchKey(KansoWindow* window, const kanso_ozone_event& event);

  const int event_fd_;
  base::MessagePumpForUI::FdWatchController watcher_{FROM_HERE};
  std::map<gfx::AcceleratedWidget, raw_ptr<KansoWindow>> windows_;
  raw_ptr<KansoWindow> capture_ = nullptr;
  // app_server is sending every pointer event to the capture window.
  bool native_capture_ = false;
  gfx::Point cursor_px_;
  int32_t clicks_ = 1;
  std::set<int32_t> keys_down_;
};

}  // namespace ui

#endif  // UI_OZONE_PLATFORM_KANSO_KANSO_EVENT_SOURCE_H_
