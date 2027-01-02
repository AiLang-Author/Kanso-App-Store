# VS Code

The VS Code editor in its own window, with the Kanso SDK plugin included.

- Upstream: https://github.com/coder/code-server, version 4.151.0
- Licence: MIT, files `licenses/*`
- Store category: Development-Engineering; Deskbar section: Development
- Status: works with gaps

VS Code runs as code-server on this computer only, and is shown by the
Chromium package inside the `vscode` App Jail. The desktop version is an
Electron app and would need its own Chromium build.

## Build

```sh
export VSCODE_WORK=/path/to/work        # about 15 GB
./build.sh
KANSO_SDK_PLUGIN=/path/to/Kanso-SDK-VSCode ./pack-kpac.sh
```

`build.sh` downloads what `SOURCES` names, checks it, and builds Node, the
native modules and ripgrep with the Kanso GCC 13.2. `pack-kpac.sh` puts them in
place of the compiled files of the code-server release, packs the plugin with
`pack-vsix.py`, and makes an unsigned package. Node takes some hours.

## Dependencies

- `kanso_base` 2026.4.2 or newer, for the `vscode` App Jail
- `chromium` 162 or newer, for the window

## Test

Start *VS Code* from the Development section of the Deskbar menu. The first
start asks for a password in a Terminal window, then the editor opens the
Projects folder. The side bar has the Kanso SDK. Check editing, saving, the
search, a Terminal panel, and installing an extension.

## What does not work

- Copilot and Microsoft's sign-in broker are left out: they exist only as
  compiled files. Signing in to Microsoft uses the browser page instead.
- A proxy that needs Kerberos.
- The command sandbox of VS Code's own AI agent, which needs user namespaces.
- Extensions come from Open VSX, not from the Microsoft store.

## Notes

- Only an argon2 hash of the password is stored, in
  `~/.config/code-server/config.yaml`, mode 600.
  `/usr/lib/kanso/vs-code/vscode.sh --set-password`, in a terminal, changes it.
- The server listens on 127.0.0.1 only, port 8390 for user 1000, one port up
  for each next user. It keeps running after the window closes.
- It opens `/data/users/<name>/Projects`, or `~/Projects`, which it makes if
  it is missing. Search, file watching and Git stay in the opened folder.
- Each version of the plugin is installed once per user, at the first start.
  A plugin the user removed stays removed, and a newer one is not replaced.
- The plugin's source is the repository AiLang-Author/Kanso-SDK-VSCode; the
  commit is in `pack-kpac.sh`.
- Telemetry (--disable-telemetry), code-server's update check
  (--disable-update-check, updates come from the App Store) and its own start
  page (--disable-getting-started-override) are off. AI features are off on a
  new account, and can be switched on in the settings.
- ripgrep is 14.1.1, because the buildroot Rust (1.74) cannot build 15.
- The icon is our own drawing, `kanso/icon.py`. Microsoft's logo is a
  trademark and does not belong in the store.
- `patches/` lets the SQLite module unpack its source without an npm package.
