#ifndef UI_OZONE_PLATFORM_KANSO_KANSO_SCREEN_H_
#define UI_OZONE_PLATFORM_KANSO_KANSO_SCREEN_H_

#include <vector>

#include "base/memory/raw_ptr.h"
#include "ui/display/display_list.h"
#include "ui/ozone/public/platform_screen.h"

namespace ui {

class KansoEventSource;

// The main screen, as it was when the browser started.
class KansoScreen : public PlatformScreen {
 public:
  explicit KansoScreen(const KansoEventSource* events);
  KansoScreen(const KansoScreen&) = delete;
  KansoScreen& operator=(const KansoScreen&) = delete;
  ~KansoScreen() override;

  // PlatformScreen:
  const std::vector<display::Display>& GetAllDisplays() const override;
  display::Display GetPrimaryDisplay() const override;
  display::Display GetDisplayForAcceleratedWidget(
      gfx::AcceleratedWidget widget) const override;
  gfx::Point GetCursorScreenPoint() const override;
  gfx::AcceleratedWidget GetAcceleratedWidgetAtScreenPoint(
      const gfx::Point& point_in_dip) const override;
  display::Display GetDisplayNearestPoint(
      const gfx::Point& point_in_dip) const override;
  display::Display GetDisplayMatching(
      const gfx::Rect& match_rect) const override;
  void AddObserver(display::DisplayObserver* observer) override;
  void RemoveObserver(display::DisplayObserver* observer) override;

 private:
  const raw_ptr<const KansoEventSource> events_;
  display::DisplayList displays_;
};

}  // namespace ui

#endif  // UI_OZONE_PLATFORM_KANSO_KANSO_SCREEN_H_
