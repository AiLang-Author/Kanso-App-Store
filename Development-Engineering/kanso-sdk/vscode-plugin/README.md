# Kanso SDK for VS Code

Create, build, run, debug, check and package applications for Kanso OS.

It adds no build system and no rules of its own. It runs the scripts of the
[Kanso App Store](https://github.com/AiLang-Author/Kanso-App-Store) and
[Kanso OS](https://github.com/AiLang-Author/Kanso-Operating-System) checkouts,
and shows what they say: findings as problems you can click, and each check as
pass, warning, fail or not run.

## Start

Install the extension, open the App Store checkout as a folder, and choose the
box in the side bar. **Configure SDK** says what this computer is missing. The
guide is under *Help > Welcome > Get started with Kanso*.

| Action | What runs |
|---|---|
| New application | A folder that meets the App policy, with its line in `THIRD_PARTY.md` |
| Build application | Native: the Kanso OS build, or on Kanso the `kanso-sdk` package. Port: `kpac-port.sh` |
| Run in Kanso | Copies the package's files to the test machine over SSH and starts the program |
| Debug application | GDB here, `gdbserver` there, through SSH. No port is opened |
| Smoke test | `kanso-app-smoke.sh`, or `--version` for a command |
| Build KPAC | `kpac-port.sh`, `pack-kpac.sh`, or the `kpac-<name>` target of the Kanso OS build |
| Validate package | Every check in the package tools' README |
| Record test results | Runs the smoke test and writes `docs/test-record.txt`. Only from a test that was good |
| Sign, Publish | `kpac-sign.sh`, `kpac-publish.sh`, in a terminal, after a question |

In C++ files, completion and hover know the classes, functions and constants of
the Kanso headers, and add the `#include`. Hover and completion also show the
API text, from a Kanso page or from Haiku, and say which. *Kanso: API Reference*
searches the classes offline. Completion steps aside when clangd or Microsoft
C/C++ is active. Hover stays.

## C++ IntelliSense

Full IntelliSense comes from clangd, which is open source and runs on this
computer. It needs no Microsoft account and no API key. Two parts are needed:

- the extension `llvm-vs-code-extensions.vscode-clangd`, from Open VSX. Kanso
  offers to install it when an application is opened
- the program `clangd`. The Kanso SDK builds it with
  `patches/sdk-clangd.patch`

Kanso points it at the build's `compile_commands.json` and at the one Kanso
compiler. Before the first build it makes such a list from the source files, in
its own storage, so rename and *Find All References* work across the
application at once. It asks once, writes nothing into the application folder,
and does not change a clangd setting you already set.

Completion from this extension steps aside while clangd is active. Hover stays,
so the API text still shows. `kanso.beapi` set to off turns both off. Without
clangd, completion and hover for the Kanso API still work.

## Resource files

`.rdef` files get colours, completion for `app_version`, `app_flags` and
`file_types`, a hover preview of a vector icon, and problems from `kanso-rc`.
When that compiler is not on this computer, the problem says "Not run".

## Snippets and hints

Snippets (`kanso-window` and the others in `docs/hints.md`) insert the usual pieces. Warnings on the open file point at a
message nobody handles, a `MessageReceived` that drops the base class, a fixed
colour, a control placed in pixels inside a layout, and a window call from
another thread. `kanso.hints` turns them off, and `// kanso-hint: off` skips
one line.

## The test machine

It is a QEMU guest from `run-qemu.sh`, or a PC, that takes your SSH key for
root. `kpac install` accepts only packages signed with the Kanso key, so test
builds are copied into the running system as `scripts/kanso-dev.sh` does. Use a
machine that is for testing. Anything that is not Kanso is refused. This does
not test the installer.

## Agents

The same operations are there for agents as an MCP server. VS Code finds it by
itself. For another program, use *Kanso: Copy Agent Server Configuration*.

`kanso_setup` `kanso_apps` `kanso_api` `kanso_diagnostics` `kanso_build`
`kanso_package` `kanso_validate` `kanso_deploy` `kanso_test`

There is no tool to sign or publish. The server is not told where the key is.
Building runs the application's own build script, so an agent that can edit
files and build can run programs as you. The key's passphrase is what protects
signing.

## Without an editor

`bin/kanso.js` is the same on the command line. `kanso validate Games/luanti
--json` prints one object, and the exit code is 0, 1 for a problem, or 2 when it
could not run.

## Develop

Plain JavaScript, no packages to install. `lib/` does the work and knows nothing
of VS Code, `src/` is the interface.

```sh
node --test test/*.test.js
node scripts/make-api-index.js /path/to/Kanso-Operating-System   # after the headers change
npx @vscode/vsce package
```

Working on it with an agent? `AGENTS.md` says where the tasks are.
