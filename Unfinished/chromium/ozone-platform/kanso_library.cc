#include "ui/ozone/platform/kanso/kanso_library.h"

#include <dlfcn.h>

#include "base/logging.h"

namespace ui {

namespace {

template <typename Fn>
bool Resolve(void* handle, const char* name, Fn* out) {
  *out = reinterpret_cast<Fn>(dlsym(handle, name));
  if (!*out) {
    LOG(ERROR) << "libkanso_ozone.so has no " << name;
    return false;
  }
  return true;
}

const KansoLibrary* Load() {
  void* handle = dlopen("libkanso_ozone.so", RTLD_NOW | RTLD_LOCAL);
  if (!handle) {
    LOG(ERROR) << "Cannot open libkanso_ozone.so: " << dlerror();
    return nullptr;
  }
  static KansoLibrary lib;
  const bool complete =
      Resolve(handle, "kanso_ozone_initialize", &lib.initialize) &&
      Resolve(handle, "kanso_ozone_poll", &lib.poll) &&
      Resolve(handle, "kanso_ozone_screen", &lib.screen) &&
      Resolve(handle, "kanso_ozone_window_create", &lib.window_create) &&
      Resolve(handle, "kanso_ozone_window_destroy", &lib.window_destroy) &&
      Resolve(handle, "kanso_ozone_window_show", &lib.window_show) &&
      Resolve(handle, "kanso_ozone_window_set_title", &lib.window_set_title) &&
      Resolve(handle, "kanso_ozone_window_set_bounds",
              &lib.window_set_bounds) &&
      Resolve(handle, "kanso_ozone_window_activate", &lib.window_activate) &&
      Resolve(handle, "kanso_ozone_window_set_state", &lib.window_set_state) &&
      Resolve(handle, "kanso_ozone_window_bounds", &lib.window_bounds) &&
      Resolve(handle, "kanso_ozone_window_set_capture",
              &lib.window_set_capture) &&
      Resolve(handle, "kanso_ozone_window_set_size_limits",
              &lib.window_set_size_limits) &&
      Resolve(handle, "kanso_ozone_window_set_cursor",
              &lib.window_set_cursor) &&
      Resolve(handle, "kanso_ozone_window_present", &lib.window_present);
  return complete ? &lib : nullptr;
}

}  // namespace

// static
const KansoLibrary* KansoLibrary::Get() {
  static const KansoLibrary* const library = Load();
  return library;
}

}  // namespace ui
