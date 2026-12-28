#include "ui/ozone/platform/kanso/kanso_window.h"

#include "base/logging.h"
#include "base/strings/utf_string_conversions.h"
#include "ui/base/cursor/mojom/cursor_type.mojom-shared.h"
#include "ui/base/cursor/platform_cursor.h"
#include "ui/events/event.h"
#include "ui/gfx/geometry/point.h"
#include "ui/gfx/geometry/size.h"
#include "ui/ozone/common/bitmap_cursor.h"
#include "ui/ozone/platform/kanso/kanso_event_source.h"
#include "ui/ozone/platform/kanso/kanso_library.h"

namespace ui {

namespace {

int32_t KindForType(PlatformWindowType type) {
  switch (type) {
    case PlatformWindowType::kWindow:
      return KANSO_OZONE_WINDOW_TOPLEVEL;
    case PlatformWindowType::kPopup:
    case PlatformWindowType::kMenu:
    case PlatformWindowType::kTooltip:
    case PlatformWindowType::kDrag:
    case PlatformWindowType::kBubble:
      return KANSO_OZONE_WINDOW_POPUP;
  }
}

int32_t NativeCursor(mojom::CursorType type) {
  using mojom::CursorType;
  switch (type) {
    case CursorType::kIBeam:
      return KANSO_OZONE_CURSOR_IBEAM;
    case CursorType::kCross:
    case CursorType::kCell:
      return KANSO_OZONE_CURSOR_CROSS;
    case CursorType::kHand:
      return KANSO_OZONE_CURSOR_HAND;
    case CursorType::kWait:
      return KANSO_OZONE_CURSOR_WAIT;
    case CursorType::kProgress:
      return KANSO_OZONE_CURSOR_PROGRESS;
    case CursorType::kHelp:
      return KANSO_OZONE_CURSOR_HELP;
    case CursorType::kMove:
    case CursorType::kMiddlePanning:
      return KANSO_OZONE_CURSOR_MOVE;
    case CursorType::kNotAllowed:
      return KANSO_OZONE_CURSOR_NOT_ALLOWED;
    case CursorType::kNoDrop:
    case CursorType::kDndNone:
      return KANSO_OZONE_CURSOR_NO_DROP;
    case CursorType::kGrab:
      return KANSO_OZONE_CURSOR_GRAB;
    case CursorType::kGrabbing:
      return KANSO_OZONE_CURSOR_GRABBING;
    case CursorType::kNorthResize:
      return KANSO_OZONE_CURSOR_NORTH;
    case CursorType::kSouthResize:
      return KANSO_OZONE_CURSOR_SOUTH;
    case CursorType::kEastResize:
      return KANSO_OZONE_CURSOR_EAST;
    case CursorType::kWestResize:
      return KANSO_OZONE_CURSOR_WEST;
    case CursorType::kNorthEastResize:
      return KANSO_OZONE_CURSOR_NORTH_EAST;
    case CursorType::kNorthWestResize:
      return KANSO_OZONE_CURSOR_NORTH_WEST;
    case CursorType::kSouthEastResize:
      return KANSO_OZONE_CURSOR_SOUTH_EAST;
    case CursorType::kSouthWestResize:
      return KANSO_OZONE_CURSOR_SOUTH_WEST;
    case CursorType::kNorthSouthResize:
      return KANSO_OZONE_CURSOR_NORTH_SOUTH;
    case CursorType::kEastWestResize:
      return KANSO_OZONE_CURSOR_EAST_WEST;
    case CursorType::kNorthEastSouthWestResize:
      return KANSO_OZONE_CURSOR_NORTH_EAST_SOUTH_WEST;
    case CursorType::kNorthWestSouthEastResize:
      return KANSO_OZONE_CURSOR_NORTH_WEST_SOUTH_EAST;
    case CursorType::kRowResize:
      return KANSO_OZONE_CURSOR_ROW_RESIZE;
    case CursorType::kColumnResize:
      return KANSO_OZONE_CURSOR_COLUMN_RESIZE;
    case CursorType::kVerticalText:
      return KANSO_OZONE_CURSOR_VERTICAL_TEXT;
    case CursorType::kContextMenu:
      return KANSO_OZONE_CURSOR_CONTEXT_MENU;
    case CursorType::kCopy:
    case CursorType::kDndCopy:
      return KANSO_OZONE_CURSOR_COPY;
    case CursorType::kZoomIn:
      return KANSO_OZONE_CURSOR_ZOOM_IN;
    case CursorType::kZoomOut:
      return KANSO_OZONE_CURSOR_ZOOM_OUT;
    case CursorType::kNone:
      return KANSO_OZONE_CURSOR_NONE;
    default:
      return KANSO_OZONE_CURSOR_DEFAULT;
  }
}

}  // namespace

KansoWindow::KansoWindow(PlatformWindowDelegate* delegate,
                         KansoEventSource* events,
                         const PlatformWindowInitProperties& properties)
    : delegate_(delegate),
      events_(events),
      type_(properties.type),
      native_frame_(properties.type == PlatformWindowType::kWindow &&
                    !properties.remove_standard_frame),
      bounds_(properties.bounds) {}

KansoWindow::~KansoWindow() {
  DestroyNative();
}

bool KansoWindow::Initialize(const PlatformWindowInitProperties& properties) {
  if (bounds_.IsEmpty()) {
    bounds_.set_size(gfx::Size(1, 1));
  }
  kanso_ozone_window_spec spec = {};
  spec.kind = KindForType(type_);
  spec.x = bounds_.x();
  spec.y = bounds_.y();
  spec.width = bounds_.width();
  spec.height = bounds_.height();
  spec.borderless = !native_frame_;
  spec.always_on_top = properties.keep_on_top;
  spec.title = "";
  const int32_t id = KansoLibrary::Get()->window_create(&spec);
  if (id <= 0) {
    LOG(ERROR) << "app_server refused a window " << bounds_.ToString() << ": "
               << id;
    return false;
  }
  widget_ = static_cast<gfx::AcceleratedWidget>(id);
  events_->AddWindow(this);
  delegate_->OnAcceleratedWidgetAvailable(widget_);
  return true;
}

void KansoWindow::DispatchInput(Event* event) {
  delegate_->DispatchEvent(event);
}

void KansoWindow::OnNativeBounds(const gfx::Rect& bounds) {
  if (bounds.IsEmpty() || bounds == bounds_) {
    return;
  }
  const bool origin_changed = bounds.origin() != bounds_.origin();
  bounds_ = bounds;
  delegate_->OnBoundsChanged({origin_changed});
}

void KansoWindow::OnNativeActivated(bool active) {
  if (active == active_) {
    return;
  }
  active_ = active;
  delegate_->OnActivationChanged(active);
}

void KansoWindow::OnNativeMinimized(bool minimized) {
  const bool was_minimized = state_ == PlatformWindowState::kMinimized;
  if (minimized == was_minimized) {
    return;
  }
  const PlatformWindowState old_state = state_;
  if (minimized) {
    before_minimize_ = state_;
    state_ = PlatformWindowState::kMinimized;
  } else {
    state_ = before_minimize_;
  }
  delegate_->OnWindowStateChanged(old_state, state_);
}

void KansoWindow::OnNativeClose() {
  delegate_->OnCloseRequest();
}

void KansoWindow::OnCaptureLost() {
  delegate_->OnLostCapture();
}

void KansoWindow::Show(bool inactive) {
  visible_ = true;
  KansoLibrary::Get()->window_show(static_cast<int32_t>(widget_), 1);
  RefreshBounds();
}

void KansoWindow::Hide() {
  visible_ = false;
  ReleaseCapture();
  KansoLibrary::Get()->window_show(static_cast<int32_t>(widget_), 0);
}

void KansoWindow::Close() {
  DestroyNative();
  delegate_->OnClosed();
}

bool KansoWindow::IsVisible() const {
  return visible_;
}

void KansoWindow::PrepareForShutdown() {}

void KansoWindow::SetBoundsInPixels(const gfx::Rect& bounds) {
  gfx::Rect wanted = bounds;
  if (wanted.IsEmpty()) {
    wanted.set_size(gfx::Size(1, 1));
  }
  KansoLibrary::Get()->window_set_bounds(static_cast<int32_t>(widget_),
                                         wanted.x(), wanted.y(),
                                         wanted.width(), wanted.height());
  // The delegate is told even when nothing moved. The scale may have changed.
  const bool origin_changed = wanted.origin() != bounds_.origin();
  bounds_ = wanted;
  delegate_->OnBoundsChanged({origin_changed});
}

gfx::Rect KansoWindow::GetBoundsInPixels() const {
  return bounds_;
}

void KansoWindow::SetBoundsInDIP(const gfx::Rect& bounds) {
  SetBoundsInPixels(delegate_->ConvertRectToPixels(bounds));
}

gfx::Rect KansoWindow::GetBoundsInDIP() const {
  return delegate_->ConvertRectToDIP(bounds_);
}

void KansoWindow::SetTitle(const std::u16string& title) {
  KansoLibrary::Get()->window_set_title(static_cast<int32_t>(widget_),
                                        base::UTF16ToUTF8(title).c_str());
}

void KansoWindow::SetCapture() {
  events_->SetCapture(this);
}

void KansoWindow::ReleaseCapture() {
  events_->ReleaseCapture(this);
}

bool KansoWindow::HasCapture() const {
  return events_->capture() == this;
}

void KansoWindow::SetFullscreen(bool fullscreen, int64_t target_display_id) {
  if (fullscreen) {
    ChangeState(KANSO_OZONE_STATE_FULLSCREEN, PlatformWindowState::kFullScreen);
  } else if (state_ == PlatformWindowState::kFullScreen) {
    ChangeState(KANSO_OZONE_STATE_NORMAL, PlatformWindowState::kNormal);
  }
}

void KansoWindow::Maximize() {
  ChangeState(KANSO_OZONE_STATE_MAXIMIZED, PlatformWindowState::kMaximized);
}

void KansoWindow::Minimize() {
  ChangeState(KANSO_OZONE_STATE_MINIMIZED, PlatformWindowState::kMinimized);
}

void KansoWindow::Restore() {
  ChangeState(KANSO_OZONE_STATE_NORMAL, PlatformWindowState::kNormal);
}

PlatformWindowState KansoWindow::GetPlatformWindowState() const {
  return state_;
}

void KansoWindow::Activate() {
  KansoLibrary::Get()->window_activate(static_cast<int32_t>(widget_));
}

void KansoWindow::Deactivate() {}

void KansoWindow::SetUseNativeFrame(bool use_native_frame) {}

bool KansoWindow::ShouldUseNativeFrame() const {
  return native_frame_;
}

void KansoWindow::SetCursor(scoped_refptr<PlatformCursor> cursor) {
  int32_t wanted = KANSO_OZONE_CURSOR_DEFAULT;
  if (cursor) {
    wanted = NativeCursor(BitmapCursor::FromPlatformCursor(cursor)->type());
  }
  if (wanted == cursor_) {
    return;
  }
  if (KansoLibrary::Get()->window_set_cursor(static_cast<int32_t>(widget_),
                                             wanted) == 0) {
    cursor_ = wanted;
  }
}

void KansoWindow::MoveCursorTo(const gfx::Point& location) {}

void KansoWindow::ConfineCursorToBounds(const gfx::Rect& bounds) {}

void KansoWindow::SetRestoredBoundsInDIP(const gfx::Rect& bounds) {
  restored_bounds_ = delegate_->ConvertRectToPixels(bounds);
}

gfx::Rect KansoWindow::GetRestoredBoundsInDIP() const {
  return delegate_->ConvertRectToDIP(restored_bounds_.value_or(bounds_));
}

void KansoWindow::SetWindowIcons(const gfx::ImageSkia& window_icon,
                                 const gfx::ImageSkia& app_icon) {}

void KansoWindow::SizeConstraintsChanged() {
  if (type_ != PlatformWindowType::kWindow) {
    return;
  }
  const gfx::Size minimum = delegate_->ConvertRectToPixels(
      gfx::Rect(delegate_->GetMinimumSizeForWindow().value_or(gfx::Size())))
      .size();
  const gfx::Size maximum = delegate_->ConvertRectToPixels(
      gfx::Rect(delegate_->GetMaximumSizeForWindow().value_or(gfx::Size())))
      .size();
  KansoLibrary::Get()->window_set_size_limits(
      static_cast<int32_t>(widget_), minimum.width(), minimum.height(),
      maximum.width(), maximum.height());
}

void KansoWindow::ChangeState(int32_t native_state,
                              PlatformWindowState state) {
  if (state == state_) {
    return;
  }
  if (state_ == PlatformWindowState::kNormal) {
    restored_bounds_ = bounds_;
  }
  if (state == PlatformWindowState::kMinimized) {
    before_minimize_ = state_;
  }
  if (KansoLibrary::Get()->window_set_state(static_cast<int32_t>(widget_),
                                            native_state) != 0) {
    return;
  }
  const PlatformWindowState old_state = state_;
  state_ = state;
  if (state == PlatformWindowState::kNormal) {
    restored_bounds_.reset();
  }
  base::WeakPtr<KansoWindow> self = weak_factory_.GetWeakPtr();
  delegate_->OnWindowStateChanged(old_state, state);
  if (self) {
    RefreshBounds();
  }
}

void KansoWindow::RefreshBounds() {
  kanso_ozone_bounds bounds = {};
  if (KansoLibrary::Get()->window_bounds(static_cast<int32_t>(widget_),
                                         &bounds) == 0) {
    OnNativeBounds(
        gfx::Rect(bounds.x, bounds.y, bounds.width, bounds.height));
  }
}

void KansoWindow::DestroyNative() {
  if (widget_ == gfx::kNullAcceleratedWidget) {
    return;
  }
  events_->RemoveWindow(this);
  KansoLibrary::Get()->window_destroy(static_cast<int32_t>(widget_));
  widget_ = gfx::kNullAcceleratedWidget;
}

}  // namespace ui
