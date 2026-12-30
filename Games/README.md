# Games — Controller Support & Porting Policy

**Controller support is a publication gate, not a feature request.**

Kanso is not merely redistributing existing open-source games; every game published in the Kanso App Store must meet a minimum consumer usability standard. Together with Bluetooth controller support and Kanso's planned Android interaction surface, full controller support is required for every game entering the App Store.

If you need assistance implementing controller support for a port, contact the project before submitting.

## Acceptance Criteria

Every game entering the App Store must satisfy all of the following:

1. **Complete menu navigation:** Every menu, dialog, and settings screen must be accessible using a controller.
2. **Sensible default mappings:** Recognized controllers must work immediately without manual configuration.
3. **Graphical configuration:** Provide in-app GUI controls for button remapping, axis assignment, sensitivity, dead zones, and restoring defaults.
4. **Hotplug and reconnection:** Disconnecting and reconnecting a controller must work cleanly without requiring a game restart.
5. **Persistent configuration:** Controller mappings and settings must survive application restarts and system updates.
6. **Consistent navigation:** Confirm, cancel, back, and pause behavior must be predictable across all screens.
7. **Complete gameplay:** No mandatory keyboard or mouse interaction during ordinary gameplay.
8. **Documented testing:** Controller usability must be verified and recorded in the app's `docs/test-record.txt`.

## Games Designed Around Mouse or Keyboard

For genres and titles whose mechanics depend heavily on mouse precision or extensive keyboard input (such as RTS, strategy, or complex simulation games), a port must provide an appropriate controller interaction design—not merely map an analog stick to a mouse cursor and declare victory.

## SDK & Build Notes

- **Reference SDK component:** The Kanso SDK plans to provide a reference controller configuration component with reusable GUI controls, mapping interfaces, and established interaction conventions so contributors do not have to solve these problems independently in every port.
- **SDL3 controller support:** For SDL3-based ports, [App-Store-Scripts-Tools-Packager/kanso-sdl.sh](../App-Store-Scripts-Tools-Packager/kanso-sdl.sh) supports `KANSO_SDL_JOYSTICK=ON` to enable `BJoystick` controller input.

See also [APP_POLICY.md](../APP_POLICY.md) and [AGENT/UI_STANDARDS.md](../AGENT/UI_STANDARDS.md).
