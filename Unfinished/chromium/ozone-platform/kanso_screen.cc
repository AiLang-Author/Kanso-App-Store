#include "ui/ozone/platform/kanso/kanso_screen.h"

#include "base/logging.h"
#include "ui/display/display.h"
#include "ui/gfx/geometry/point_conversions.h"
#include "ui/gfx/geometry/rect.h"
#include "ui/gfx/geometry/rect_conversions.h"
#include "ui/ozone/platform/kanso/kanso_event_source.h"
#include "ui/ozone/platform/kanso/kanso_library.h"
#include "ui/ozone/platform/kanso/kanso_window.h"

namespace ui {

namespace {

constexpr int64_t kMainDisplayId = 1;

}  // namespace

KansoScreen::KansoScreen(const KansoEventSource* events) : events_(events) {
  struct kanso_ozone_screen screen = {};
  const int status = KansoLibrary::Get()->screen(&screen);
  if (status != 0) {
    LOG(FATAL) << "app_server has no main screen: " << status;
  }
  const float scale = static_cast<float>(screen.scale);
  display::Display display(kMainDisplayId);
  display.SetScaleAndBounds(
      scale, gfx::Rect(screen.x, screen.y, screen.width, screen.height));
  display.set_work_area(gfx::ScaleToEnclosedRect(
      gfx::Rect(screen.work_x, screen.work_y, screen.work_width,
                screen.work_height),
      1.0f / scale));
  displays_.AddDisplay(display, display::DisplayList::Type::PRIMARY);
}

KansoScreen::~KansoScreen() = default;

const std::vector<display::Display>& KansoScreen::GetAllDisplays() const {
  return displays_.displays();
}

display::Display KansoScreen::GetPrimaryDisplay() const {
  return displays_.displays().front();
}

display::Display KansoScreen::GetDisplayForAcceleratedWidget(
    gfx::AcceleratedWidget widget) const {
  return GetPrimaryDisplay();
}

gfx::Point KansoScreen::GetCursorScreenPoint() const {
  return gfx::ScaleToFlooredPoint(
      events_->cursor_px(), 1.0f / GetPrimaryDisplay().device_scale_factor());
}

gfx::AcceleratedWidget KansoScreen::GetAcceleratedWidgetAtScreenPoint(
    const gfx::Point& point_in_dip) const {
  const KansoWindow* window = events_->GetWindowAt(gfx::ScaleToFlooredPoint(
      point_in_dip, GetPrimaryDisplay().device_scale_factor()));
  return window ? window->widget() : gfx::kNullAcceleratedWidget;
}

display::Display KansoScreen::GetDisplayNearestPoint(
    const gfx::Point& point_in_dip) const {
  return GetPrimaryDisplay();
}

display::Display KansoScreen::GetDisplayMatching(
    const gfx::Rect& match_rect) const {
  return GetPrimaryDisplay();
}

void KansoScreen::AddObserver(display::DisplayObserver* observer) {
  displays_.AddObserver(observer);
}

void KansoScreen::RemoveObserver(display::DisplayObserver* observer) {
  displays_.RemoveObserver(observer);
}

}  // namespace ui
