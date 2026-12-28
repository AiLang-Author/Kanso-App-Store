#ifndef UI_OZONE_PLATFORM_KANSO_KANSO_LIBRARY_H_
#define UI_OZONE_PLATFORM_KANSO_KANSO_LIBRARY_H_

#include "ui/ozone/platform/kanso/kanso_ozone.h"

namespace ui {

// The entry points of libkanso_ozone.so. The library is opened at run time so
// that only the browser process connects to app_server.
struct KansoLibrary {
  decltype(&kanso_ozone_initialize) initialize = nullptr;
  decltype(&kanso_ozone_poll) poll = nullptr;
  decltype(&kanso_ozone_screen) screen = nullptr;
  decltype(&kanso_ozone_window_create) window_create = nullptr;
  decltype(&kanso_ozone_window_destroy) window_destroy = nullptr;
  decltype(&kanso_ozone_window_show) window_show = nullptr;
  decltype(&kanso_ozone_window_set_title) window_set_title = nullptr;
  decltype(&kanso_ozone_window_set_bounds) window_set_bounds = nullptr;
  decltype(&kanso_ozone_window_activate) window_activate = nullptr;
  decltype(&kanso_ozone_window_set_state) window_set_state = nullptr;
  decltype(&kanso_ozone_window_bounds) window_bounds = nullptr;
  decltype(&kanso_ozone_window_set_capture) window_set_capture = nullptr;
  decltype(&kanso_ozone_window_set_size_limits) window_set_size_limits =
      nullptr;
  decltype(&kanso_ozone_window_set_cursor) window_set_cursor = nullptr;
  decltype(&kanso_ozone_window_present) window_present = nullptr;

  // Null when the library or one of its functions is missing.
  static const KansoLibrary* Get();
};

}  // namespace ui

#endif  // UI_OZONE_PLATFORM_KANSO_KANSO_LIBRARY_H_
