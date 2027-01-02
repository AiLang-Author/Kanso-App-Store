# C++ IntelliSense

## Why clangd, and why no key

No key turns on Microsoft's C++ extension outside Microsoft's editors: its licence does not allow
it, and it checks. clangd is open source and runs on this computer, without an account. Its
extension is in Open VSX, where VS Code on Kanso gets extensions already.

## The parts

| Part | Where it comes from | State |
|---|---|---|
| Extension `llvm-vs-code-extensions.vscode-clangd` | Open VSX. Kanso offers it once | Works |
| Program `clangd` | `kanso-clang` in the SDK, https://github.com/AiLang-Author/Kanso-App-Store/pull/1 | Configures. Not compiled. In no package yet |
| Settings and the list of files | This extension | Works |

## The list of files

clangd needs a `compile_commands.json`. Without one it knows only the open file. Before the first
build `lib/compile-list.js` makes one from the sources:

- It is in the extension's storage, never in the application. A real build's list always wins.
- It has the applications that were opened, up to 40, so clangd does not restart when another is opened.
- An application's own header folders are found from its `#include` lines. For `"quotes"` they are
  `-iquote`. For `<angles>` they are `-idirafter`, so they come after the system's folders and
  cannot hide a system header. With `-I`, one application lost `pthread` types that way.

It cannot know what a `CMakeLists.txt` defines, or generated headers. After a build those are right.

## Measured, 2026-12-31

clangd 22.1.1, the flat Kanso headers, three files from each of 123 store applications:

| | Files without errors | Applications without errors |
|---|---|---|
| Kanso headers only | 236 of 318 | 75 |
| With the list | 276 of 318 | 92 |

No file got worse. Making the list for all 123 took 0.6 s, the slowest 0.2 s. Most of what is left
needs headers that are not in the store: VST, Qt, GLib.

In code-server 4.151.0, with a stand-in for the clangd extension that starts the real clangd: the
question came once, clangd restarted by itself, and the errors in one file went from 21 to 0. A
rename changed 7 places in 3 files.

Lane V3 clicked the real extension, 0.6.0, with clangd 21.1.8: the offer, completion, go to
definition, and a rename over two files, before and after a build.

**Not tested:** anything on Kanso itself, and installing from Open VSX. V3's editor used Microsoft's
gallery.
