# VS Code

VS Code as code-server (MIT, https://github.com/coder/code-server), shown in
its own Chromium window. The desktop version of VS Code is an Electron app and
would need its own Chromium build.

## Install

Everything goes in one folder, `/var/tmp/codesrv` in the test VM:

1. Unpack `code-server-4.151.0-linux-amd64.tar.gz` from the v4.151.0 release.
   SHA-256 `91df6a8166151ff511b353a9e6b55eb07ac510c72f22d1ec2b6283e97a3bdd1a`.
2. Copy `vscode.sh` (mode 755), `login.json` and `settings.json`.
3. `gcc -O2 -Wall -o VSCode VSCode.c`, on Kanso.
4. `python3 icon.py vs.hvif`, then set the attributes on `VSCode`:
   - `user.kanso.BEOS:ICON`: `NCIV` followed by the bytes of `vs.hvif`
   - `user.kanso.BEOS:APP_SIG`: `SMIMapplication/x-vnd.Kanso-VSCodeLauncher`
   - `user.kanso.BEOS:TYPE`: `SMIMapplication/x-vnd.be-elfexecutable`
   - `user.kanso.BEOS:APP_FLAGS`: `FPPA`, then the bytes 13 0 0 0
5. Link `VSCode` on the desktop.

It needs the Chromium from `../chromium`, in `/var/tmp/chromium` or the folder
that `KANSO_CHROMIUM` names.

## How it works

- The first start asks for a password in a Terminal window. Only an argon2
  hash is stored, in `~/.config/code-server/config.yaml`, mode 600.
  `vscode.sh --set-password`, in a terminal, changes it.
- The server listens on 127.0.0.1 only, port 8390 for user 1000, one port up
  for each next user. It keeps running after the window closes.
- Telemetry, the update check and Copilot are off on a new account.
- Extensions come from Open VSX, not from the Microsoft store.

## Test

2026-12-28, R4.1 in QEMU: the desktop icon, the password setup, sign-in, a
refused wrong password, editing, saving, and the terminal opening. The
extension list loads.

Not tested: installing an extension, debugging, a second user, a real PC.

## Before it can be packaged

- The paths under `/var/tmp` are for the test VM only.
- code-server brings its own `node` and native modules, not built by the Kanso
  GCC, so `kpac-sign.sh` is expected to refuse them.
