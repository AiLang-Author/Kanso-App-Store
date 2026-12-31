# Contributing

Read [AGENTS.md](AGENTS.md) first.

- Put a new app in `<Category>/<app>/`, with everything it needs in that one folder. The category list is in [README.md](README.md).
- A native app has a `CMakeLists.txt` that calls `kanso_port_program()`. That macro compiles every C and C++ file below its folder, so keep separate programs in a folder of their own.
- A port has a `<app>-<version>.recipe` and a `kanso.build`. See [App-Store-Scripts-Tools-Packager/README.md](App-Store-Scripts-Tools-Packager/README.md).
- Keep the upstream license with the app, and add the app to [THIRD_PARTY.md](THIRD_PARTY.md).
- Every app in every category must meet the quality, code, packaging, and point-and-click setup gates in [APP_POLICY.md](APP_POLICY.md) and [AGENT/UI_STANDARDS.md](AGENT/UI_STANDARDS.md).
- Games must also meet the controller support gate in [Games/README.md](Games/README.md).
- An app goes in the store once it builds, passes the package checks and opens its window on Kanso.
