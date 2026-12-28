#include "ui/ozone/platform/kanso/kanso_event_source.h"

#include <array>

#include "base/check.h"
#include "base/logging.h"
#include "base/task/current_thread.h"
#include "ui/events/base_event_utils.h"
#include "ui/events/event.h"
#include "ui/gfx/geometry/point_f.h"
#include "ui/gfx/geometry/rect.h"
#include "ui/gfx/geometry/vector2d.h"
#include "ui/ozone/platform/kanso/kanso_keys.h"
#include "ui/ozone/platform/kanso/kanso_library.h"
#include "ui/ozone/platform/kanso/kanso_window.h"

namespace ui {

namespace {

constexpr int kEventsPerWake = 32;
constexpr int kWheelTick = 120;

int ClickFlags(int32_t clicks) {
  if (clicks == 2) {
    return EF_IS_DOUBLE_CLICK;
  }
  return clicks >= 3 ? EF_IS_TRIPLE_CLICK : EF_NONE;
}

}  // namespace

KansoEventSource::KansoEventSource(int event_fd) : event_fd_(event_fd) {}

KansoEventSource::~KansoEventSource() = default;

void KansoEventSource::StartWatching() {
  CHECK(base::CurrentUIThread::Get()->WatchFileDescriptor(
      event_fd_, /*persistent=*/true, base::MessagePumpForUI::WATCH_READ,
      &watcher_, this));
}

void KansoEventSource::StopWatching() {
  watcher_.StopWatchingFileDescriptor();
}

void KansoEventSource::AddWindow(KansoWindow* window) {
  windows_[window->widget()] = window;
}

void KansoEventSource::RemoveWindow(KansoWindow* window) {
  if (capture_ == window) {
    capture_ = nullptr;
    native_capture_ = false;
  }
  windows_.erase(window->widget());
}

KansoWindow* KansoEventSource::GetWindow(gfx::AcceleratedWidget widget) const {
  auto it = windows_.find(widget);
  return it == windows_.end() ? nullptr : it->second.get();
}

KansoWindow* KansoEventSource::GetWindowAt(const gfx::Point& point_px) const {
  // Popups are created after the window they belong to and lie above it.
  for (auto it = windows_.rbegin(); it != windows_.rend(); ++it) {
    if (it->second->IsVisible() &&
        it->second->GetBoundsInPixels().Contains(point_px)) {
      return it->second;
    }
  }
  return nullptr;
}

void KansoEventSource::SetCapture(KansoWindow* window) {
  if (capture_ == window) {
    return;
  }
  KansoWindow* previous = capture_;
  if (previous) {
    KansoLibrary::Get()->window_set_capture(
        static_cast<int32_t>(previous->widget()), 0);
  }
  capture_ = window;
  native_capture_ = KansoLibrary::Get()->window_set_capture(
                        static_cast<int32_t>(window->widget()), 1) == 0;
  if (previous) {
    previous->OnCaptureLost();
  }
}

void KansoEventSource::ReleaseCapture(KansoWindow* window) {
  if (capture_ != window) {
    return;
  }
  KansoLibrary::Get()->window_set_capture(
      static_cast<int32_t>(window->widget()), 0);
  capture_ = nullptr;
  native_capture_ = false;
  window->OnCaptureLost();
}

void KansoEventSource::OnFileCanReadWithoutBlocking(int fd) {
  std::array<kanso_ozone_event, kEventsPerWake> events;
  const int count = KansoLibrary::Get()->poll(events.data(), kEventsPerWake);
  if (count < 0) {
    LOG(ERROR) << "Reading Kanso events failed: " << count;
    StopWatching();
    return;
  }
  for (int i = 0; i < count; ++i) {
    // Only the newest position matters. A slow frame would otherwise leave
    // the pointer trailing behind.
    const bool stale_move =
        i + 1 < count && events[i].type == KANSO_OZONE_EVENT_MOUSE_MOVE &&
        events[i + 1].type == KANSO_OZONE_EVENT_MOUSE_MOVE &&
        events[i].window == events[i + 1].window;
    if (!stale_move) {
      Dispatch(events[i]);
    }
  }
}

void KansoEventSource::OnFileCanWriteWithoutBlocking(int fd) {}

void KansoEventSource::Dispatch(const kanso_ozone_event& event) {
  // Looked up for every event. The one before may have closed the window.
  KansoWindow* window =
      GetWindow(static_cast<gfx::AcceleratedWidget>(event.window));
  if (!window) {
    return;
  }
  switch (event.type) {
    case KANSO_OZONE_EVENT_MOUSE_MOVE:
    case KANSO_OZONE_EVENT_MOUSE_DOWN:
    case KANSO_OZONE_EVENT_MOUSE_UP:
    case KANSO_OZONE_EVENT_MOUSE_ENTER:
    case KANSO_OZONE_EVENT_MOUSE_EXIT:
    case KANSO_OZONE_EVENT_WHEEL:
      DispatchPointer(window, event);
      break;
    case KANSO_OZONE_EVENT_KEY_DOWN:
    case KANSO_OZONE_EVENT_KEY_UP:
      DispatchKey(window, event);
      break;
    case KANSO_OZONE_EVENT_BOUNDS:
    case KANSO_OZONE_EVENT_ZOOM:
      window->OnNativeBounds(gfx::Rect(
          static_cast<int>(event.x), static_cast<int>(event.y),
          static_cast<int>(event.dx), static_cast<int>(event.dy)));
      break;
    case KANSO_OZONE_EVENT_ACTIVATED:
      if (!event.detail) {
        keys_down_.clear();
      }
      window->OnNativeActivated(event.detail != 0);
      break;
    case KANSO_OZONE_EVENT_CLOSE:
      window->OnNativeClose();
      break;
    case KANSO_OZONE_EVENT_MINIMIZE:
      window->OnNativeMinimized(event.detail != 0);
      break;
    default:
      break;
  }
}

void KansoEventSource::DispatchPointer(KansoWindow* window,
                                       const kanso_ozone_event& event) {
  gfx::PointF location(event.x, event.y);
  const gfx::Point origin = window->GetBoundsInPixels().origin();
  cursor_px_ = gfx::Point(origin.x() + static_cast<int>(event.x),
                          origin.y() + static_cast<int>(event.y));

  if (capture_ && capture_ != window) {
    // With a native capture the same event also arrives on that window.
    if (native_capture_ && event.type != KANSO_OZONE_EVENT_WHEEL) {
      return;
    }
    const gfx::Point target = capture_->GetBoundsInPixels().origin();
    location.Offset(origin.x() - target.x(), origin.y() - target.y());
    window = capture_;
  }

  const base::TimeTicks now = EventTimeForNow();
  int flags = KansoModifiersToEventFlags(event.modifiers) |
              KansoButtonsToEventFlags(event.buttons);

  if (event.type == KANSO_OZONE_EVENT_WHEEL) {
    // Be counts down as positive, Chromium counts up as positive.
    const gfx::Vector2d ticks(static_cast<int>(-event.dx * kWheelTick),
                              static_cast<int>(-event.dy * kWheelTick));
    MouseWheelEvent wheel(ticks, location, location, now, flags, EF_NONE,
                          ticks);
    window->DispatchInput(&wheel);
    return;
  }

  EventType type = EventType::kMouseMoved;
  int changed = EF_NONE;
  if (event.type == KANSO_OZONE_EVENT_MOUSE_DOWN) {
    type = EventType::kMousePressed;
    clicks_ = event.clicks;
    changed = KansoButtonsToEventFlags(event.detail);
  } else if (event.type == KANSO_OZONE_EVENT_MOUSE_UP) {
    type = EventType::kMouseReleased;
    changed = KansoButtonsToEventFlags(event.detail);
  } else if (event.type == KANSO_OZONE_EVENT_MOUSE_EXIT) {
    if (capture_) {
      return;
    }
    type = EventType::kMouseExited;
  } else if (event.buttons != 0) {
    type = EventType::kMouseDragged;
  }
  if (changed != EF_NONE) {
    flags |= changed | ClickFlags(clicks_);
  }
  MouseEvent mouse(type, location, location, now, flags, changed);
  window->DispatchInput(&mouse);
}

void KansoEventSource::DispatchKey(KansoWindow* window,
                                   const kanso_ozone_event& event) {
  bool repeat = false;
  if (event.type == KANSO_OZONE_EVENT_KEY_DOWN) {
    repeat = !keys_down_.insert(event.key).second;
  } else {
    keys_down_.erase(event.key);
  }
  KeyEvent key = KansoKeyEvent(event, repeat);
  window->DispatchInput(&key);
}

}  // namespace ui
