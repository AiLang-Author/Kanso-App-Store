#ifndef UI_OZONE_PLATFORM_KANSO_KANSO_KEYS_H_
#define UI_OZONE_PLATFORM_KANSO_KANSO_KEYS_H_

#include <stdint.h>

#include "ui/events/event.h"
#include "ui/ozone/platform/kanso/kanso_ozone.h"

namespace ui {

// Command is Control and Control is Alt, as in Iceweasel.
int KansoModifiersToEventFlags(int32_t modifiers);

int KansoButtonsToEventFlags(int32_t buttons);

KeyEvent KansoKeyEvent(const kanso_ozone_event& event, bool repeat);

}  // namespace ui

#endif  // UI_OZONE_PLATFORM_KANSO_KANSO_KEYS_H_
