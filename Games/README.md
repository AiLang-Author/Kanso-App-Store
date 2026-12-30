# Games — Quality, Asset Setup & Controller Policy

**Quality, usability, and controller support are publication gates, not feature requests.**

Kanso is not merely redistributing existing open-source games. Every game published in the Kanso App Store must meet a minimum consumer usability and engineering standard. We do not accept crashy, half-working, or frustrating ports with broken rendering, mystery-meat UI, or terminal-only setup.

If you need assistance meeting any requirement below, contact the project before submitting.

## 1. General Quality, Code & Packaging Standards

Every game entering the App Store must satisfy all of the following:

- **Actually works end-to-end:** The game must launch cleanly, run reliably without crashes, and render properly without visual corruption or broken audio/input.
- **No mystery-meat UI:** Controls, menus, and settings must be clear, labeled, and discoverable without guessing hidden shortcuts or reading source code (see [AGENT/UI_STANDARDS.md](../AGENT/UI_STANDARDS.md)).
- **Code quality:** Follow Kanso's engineering and hygiene rules ([AGENT/ENGINEERING_STANDARD.md](../AGENT/ENGINEERING_STANDARD.md), [AGENT/CODE_HYGIENE.md](../AGENT/CODE_HYGIENE.md)). Avoid hacky workarounds or silently disabled features.
- **Packaging compliance:** Follow [APP_POLICY.md](../APP_POLICY.md) and [App-Store-Scripts-Tools-Packager/README.md](../App-Store-Scripts-Tools-Packager/README.md)—self-contained folder structure, valid install paths, honest `README.md`, and verified `docs/test-record.txt`.

## 2. Game Assets & Point-and-Click Data Setup

Games and engine reimplementations that depend on external retail or user-supplied data (such as Doom, OpenCE, Halo, and similar ports) must never require users to open a terminal, hunt for hidden directories, or manually copy files around:

- **Easy-to-locate assets:** Packaged assets and expected data locations must be straightforward, consistent with the app's packaging layout, and clearly documented.
- **Point-and-click GUI setup:** Provide a graphical, point-and-click setup/import tool when user-supplied game data is required.
- **Disc, ISO & archive self-extraction:** Users must be able to insert an original disc into a drive or pick an ISO, archive, or folder (for example from their home directory via a native file picker) and have the application validate and extract the data automatically into its own packaged app data folder.

## 3. Controller Support Gate

Together with Bluetooth controller support and Kanso's planned Android interaction surface, full controller support is required for every game entering the App Store:

1. **Complete menu navigation:** Every menu, dialog, and settings screen must be accessible using a controller.
2. **Sensible default mappings:** Recognized controllers must work immediately without manual configuration.
3. **Graphical configuration:** Provide in-app GUI controls for button remapping, axis assignment, sensitivity, dead zones, and restoring defaults.
4. **Hotplug and reconnection:** Disconnecting and reconnecting a controller must work cleanly without requiring a game restart.
5. **Persistent configuration:** Controller mappings and settings must survive application restarts and system updates.
6. **Consistent navigation:** Confirm, cancel, back, and pause behavior must be predictable across all screens.
7. **Complete gameplay:** No mandatory keyboard or mouse interaction during ordinary gameplay.
8. **Documented testing:** Controller usability must be verified and recorded in the app's `docs/test-record.txt`.

### Games Designed Around Mouse or Keyboard

For genres and titles whose mechanics depend heavily on mouse precision or extensive keyboard input (such as RTS, strategy, or complex simulation games), a port must provide an appropriate controller interaction design—not merely map an analog stick to a mouse cursor and declare victory.

## 4. SDK & Build Notes

- **Reference SDK component:** The Kanso SDK plans to provide a reference controller configuration component with reusable GUI controls, mapping interfaces, and established interaction conventions so contributors do not have to solve these problems independently in every port.
- **SDL3 controller support:** For SDL3-based ports, [App-Store-Scripts-Tools-Packager/kanso-sdl.sh](../App-Store-Scripts-Tools-Packager/kanso-sdl.sh) supports `KANSO_SDL_JOYSTICK=ON` to enable `BJoystick` controller input.

See also [APP_POLICY.md](../APP_POLICY.md) and [AGENT/UI_STANDARDS.md](../AGENT/UI_STANDARDS.md).
