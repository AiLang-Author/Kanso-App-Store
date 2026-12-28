#include "ui/ozone/platform/kanso/kanso_keys.h"

#include <optional>
#include <string_view>

#include "base/strings/string_util.h"
#include "base/strings/utf_string_conversion_utils.h"
#include "ui/events/base_event_utils.h"
#include "ui/events/keycodes/dom/dom_code.h"
#include "ui/events/keycodes/dom/dom_key.h"
#include "ui/events/keycodes/keyboard_code_conversion.h"

namespace ui {

namespace {

// InterfaceDefs.h modifier bits.
constexpr int32_t kShiftKey = 0x01;
constexpr int32_t kCommandKey = 0x02;
constexpr int32_t kControlKey = 0x04;
constexpr int32_t kCapsLock = 0x08;
constexpr int32_t kNumLock = 0x20;
constexpr int32_t kOptionKey = 0x40;

struct KeyRow {
  int32_t native;
  DomCode code;
};

// The key numbers of the Be Book, the same table as the Iceweasel widget.
constexpr KeyRow kKeyRows[] = {
    {0x01, DomCode::ESCAPE},
    {0x02, DomCode::F1},
    {0x03, DomCode::F2},
    {0x04, DomCode::F3},
    {0x05, DomCode::F4},
    {0x06, DomCode::F5},
    {0x07, DomCode::F6},
    {0x08, DomCode::F7},
    {0x09, DomCode::F8},
    {0x0a, DomCode::F9},
    {0x0b, DomCode::F10},
    {0x0c, DomCode::F11},
    {0x0d, DomCode::F12},
    {0x0e, DomCode::PRINT_SCREEN},
    {0x0f, DomCode::SCROLL_LOCK},
    {0x10, DomCode::PAUSE},
    {0x11, DomCode::BACKQUOTE},
    {0x12, DomCode::DIGIT1},
    {0x13, DomCode::DIGIT2},
    {0x14, DomCode::DIGIT3},
    {0x15, DomCode::DIGIT4},
    {0x16, DomCode::DIGIT5},
    {0x17, DomCode::DIGIT6},
    {0x18, DomCode::DIGIT7},
    {0x19, DomCode::DIGIT8},
    {0x1a, DomCode::DIGIT9},
    {0x1b, DomCode::DIGIT0},
    {0x1c, DomCode::MINUS},
    {0x1d, DomCode::EQUAL},
    {0x1e, DomCode::BACKSPACE},
    {0x1f, DomCode::INSERT},
    {0x20, DomCode::HOME},
    {0x21, DomCode::PAGE_UP},
    {0x22, DomCode::NUM_LOCK},
    {0x23, DomCode::NUMPAD_DIVIDE},
    {0x24, DomCode::NUMPAD_MULTIPLY},
    {0x25, DomCode::NUMPAD_SUBTRACT},
    {0x26, DomCode::TAB},
    {0x27, DomCode::US_Q},
    {0x28, DomCode::US_W},
    {0x29, DomCode::US_E},
    {0x2a, DomCode::US_R},
    {0x2b, DomCode::US_T},
    {0x2c, DomCode::US_Y},
    {0x2d, DomCode::US_U},
    {0x2e, DomCode::US_I},
    {0x2f, DomCode::US_O},
    {0x30, DomCode::US_P},
    {0x31, DomCode::BRACKET_LEFT},
    {0x32, DomCode::BRACKET_RIGHT},
    {0x33, DomCode::BACKSLASH},
    {0x34, DomCode::DEL},
    {0x35, DomCode::END},
    {0x36, DomCode::PAGE_DOWN},
    {0x37, DomCode::NUMPAD7},
    {0x38, DomCode::NUMPAD8},
    {0x39, DomCode::NUMPAD9},
    {0x3a, DomCode::NUMPAD_ADD},
    {0x3b, DomCode::CAPS_LOCK},
    {0x3c, DomCode::US_A},
    {0x3d, DomCode::US_S},
    {0x3e, DomCode::US_D},
    {0x3f, DomCode::US_F},
    {0x40, DomCode::US_G},
    {0x41, DomCode::US_H},
    {0x42, DomCode::US_J},
    {0x43, DomCode::US_K},
    {0x44, DomCode::US_L},
    {0x45, DomCode::SEMICOLON},
    {0x46, DomCode::QUOTE},
    {0x47, DomCode::ENTER},
    {0x48, DomCode::NUMPAD4},
    {0x49, DomCode::NUMPAD5},
    {0x4a, DomCode::NUMPAD6},
    {0x4b, DomCode::SHIFT_LEFT},
    {0x4c, DomCode::US_Z},
    {0x4d, DomCode::US_X},
    {0x4e, DomCode::US_C},
    {0x4f, DomCode::US_V},
    {0x50, DomCode::US_B},
    {0x51, DomCode::US_N},
    {0x52, DomCode::US_M},
    {0x53, DomCode::COMMA},
    {0x54, DomCode::PERIOD},
    {0x55, DomCode::SLASH},
    {0x56, DomCode::SHIFT_RIGHT},
    {0x57, DomCode::ARROW_UP},
    {0x58, DomCode::NUMPAD1},
    {0x59, DomCode::NUMPAD2},
    {0x5a, DomCode::NUMPAD3},
    {0x5b, DomCode::NUMPAD_ENTER},
    {0x5c, DomCode::CONTROL_LEFT},
    {0x5d, DomCode::ALT_LEFT},
    {0x5e, DomCode::SPACE},
    {0x5f, DomCode::ALT_RIGHT},
    {0x60, DomCode::CONTROL_RIGHT},
    {0x61, DomCode::ARROW_LEFT},
    {0x62, DomCode::ARROW_DOWN},
    {0x63, DomCode::ARROW_RIGHT},
    {0x64, DomCode::NUMPAD0},
    {0x65, DomCode::NUMPAD_DECIMAL},
    {0x66, DomCode::META_LEFT},
    {0x67, DomCode::META_RIGHT},
    {0x68, DomCode::CONTEXT_MENU},
};

DomCode CodeForNativeKey(int32_t native) {
  for (const KeyRow& row : kKeyRows) {
    if (row.native == native) {
      return row.code;
    }
  }
  return DomCode::NONE;
}

struct NumpadRow {
  DomCode code;
  KeyboardCode digit;
  DomKey::Base key;
  KeyboardCode key_code;
};

// The number pad keys that Num Lock changes: the key code with a digit, and
// the key without one.
constexpr NumpadRow kNumpadRows[] = {
    {DomCode::NUMPAD0, VKEY_NUMPAD0, DomKey::INSERT, VKEY_INSERT},
    {DomCode::NUMPAD1, VKEY_NUMPAD1, DomKey::END, VKEY_END},
    {DomCode::NUMPAD2, VKEY_NUMPAD2, DomKey::ARROW_DOWN, VKEY_DOWN},
    {DomCode::NUMPAD3, VKEY_NUMPAD3, DomKey::PAGE_DOWN, VKEY_NEXT},
    {DomCode::NUMPAD4, VKEY_NUMPAD4, DomKey::ARROW_LEFT, VKEY_LEFT},
    {DomCode::NUMPAD5, VKEY_NUMPAD5, DomKey::CLEAR, VKEY_CLEAR},
    {DomCode::NUMPAD6, VKEY_NUMPAD6, DomKey::ARROW_RIGHT, VKEY_RIGHT},
    {DomCode::NUMPAD7, VKEY_NUMPAD7, DomKey::HOME, VKEY_HOME},
    {DomCode::NUMPAD8, VKEY_NUMPAD8, DomKey::ARROW_UP, VKEY_UP},
    {DomCode::NUMPAD9, VKEY_NUMPAD9, DomKey::PAGE_UP, VKEY_PRIOR},
    {DomCode::NUMPAD_DECIMAL, VKEY_DECIMAL, DomKey::DEL, VKEY_DELETE},
};

const NumpadRow* NumpadRowForCode(DomCode code) {
  for (const NumpadRow& row : kNumpadRows) {
    if (row.code == code) {
      return &row;
    }
  }
  return nullptr;
}

std::optional<base_icu::UChar32> FirstCharacter(
    const kanso_ozone_event& event) {
  if (event.text_len <= 0 || event.text_len > KANSO_OZONE_TEXT_MAX) {
    return std::nullopt;
  }
  std::string_view text(event.text, static_cast<size_t>(event.text_len));
  size_t index = 0;
  base_icu::UChar32 character = 0;
  if (!base::ReadUnicodeCharacter(text, &index, &character)) {
    return std::nullopt;
  }
  if (character < 0x20 || character == 0x7f) {
    return std::nullopt;
  }
  return character;
}

}  // namespace

int KansoModifiersToEventFlags(int32_t modifiers) {
  int flags = EF_NONE;
  if (modifiers & kShiftKey) {
    flags |= EF_SHIFT_DOWN;
  }
  if (modifiers & kCommandKey) {
    flags |= EF_CONTROL_DOWN;
  }
  if (modifiers & kControlKey) {
    flags |= EF_ALT_DOWN;
  }
  if (modifiers & kOptionKey) {
    flags |= EF_ALTGR_DOWN;
  }
  if (modifiers & kCapsLock) {
    flags |= EF_CAPS_LOCK_ON;
  }
  if (modifiers & kNumLock) {
    flags |= EF_NUM_LOCK_ON;
  }
  return flags;
}

int KansoButtonsToEventFlags(int32_t buttons) {
  int flags = EF_NONE;
  if (buttons & 0x01) {
    flags |= EF_LEFT_MOUSE_BUTTON;
  }
  if (buttons & 0x02) {
    flags |= EF_RIGHT_MOUSE_BUTTON;
  }
  if (buttons & 0x04) {
    flags |= EF_MIDDLE_MOUSE_BUTTON;
  }
  if (buttons & 0x08) {
    flags |= EF_BACK_MOUSE_BUTTON;
  }
  if (buttons & 0x10) {
    flags |= EF_FORWARD_MOUSE_BUTTON;
  }
  return flags;
}

KeyEvent KansoKeyEvent(const kanso_ozone_event& event, bool repeat) {
  int flags = KansoModifiersToEventFlags(event.modifiers);
  if (repeat) {
    flags |= EF_IS_REPEAT;
  }
  const DomCode code = CodeForNativeKey(event.key);

  DomKey key = DomKey::UNIDENTIFIED;
  KeyboardCode key_code = VKEY_UNKNOWN;
  if (!DomCodeToUsLayoutDomKey(code, flags, &key, &key_code)) {
    key_code = DomCodeToUsLayoutNonLocatedKeyboardCode(code);
  }

  // Num Lock and Shift choose between the digit and the other key, the same
  // rule as BKeymap::GetChars().
  if (const NumpadRow* row = NumpadRowForCode(code)) {
    const bool num_lock = flags & EF_NUM_LOCK_ON;
    const bool shift = flags & EF_SHIFT_DOWN;
    if (num_lock != shift) {
      key_code = row->digit;
    } else {
      key = DomKey(row->key);
      key_code = row->key_code;
    }
  }

  // Named keys keep the name. A printing key takes the character of the
  // user's keymap. With Command held the bytes are a control code, and the
  // unmodified character is in raw_char.
  if (key == DomKey::UNIDENTIFIED || key.IsCharacter()) {
    std::optional<base_icu::UChar32> character = FirstCharacter(event);
    if (!character && event.raw_char >= 0x20 && event.raw_char < 0x7f) {
      character = event.raw_char;
    }
    if (character) {
      key = DomKey::FromCharacter(*character);
    }
    // Shortcuts follow the letter on the keymap, not the key position.
    if (event.raw_char > 0 && event.raw_char < 0x7f) {
      const char letter = static_cast<char>(event.raw_char);
      if (base::IsAsciiAlpha(letter)) {
        key_code = static_cast<KeyboardCode>(base::ToUpperASCII(letter));
      }
    }
  }

  return KeyEvent(event.type == KANSO_OZONE_EVENT_KEY_DOWN
                      ? EventType::kKeyPressed
                      : EventType::kKeyReleased,
                  key_code, code, flags, key, EventTimeForNow());
}

}  // namespace ui
