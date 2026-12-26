# AssistantGTK

GTK / AppDesk front end for **Assistant** — the same agent, tools,
providers, and `~/.config/kanso/assistant` keys as the [TUI](https://github.com/AiLang-Author/Assistant).
Pixels come from an AILang desk (`assistant_desk.x`) plus a thin GTK blit host.

Copyright (c) 2026 Sean Collins, 2 Paws Machine and Engineering. MIT.

![AssistantGTK](docs/screenshot.png)

## Requirements

- Linux desktop (X11)
- `cc`, `pkg-config`, GTK 3 + cairo (`libgtk-3-dev libcairo2-dev`)
- [`ailang.x`](https://github.com/AiLang-Author/Ailang-Self-Hosting-) on `PATH`

Debian / Ubuntu:

```bash
sudo apt install build-essential pkg-config libgtk-3-dev libcairo2-dev
```

Set `AILANG_ROOT` to your AILang tree if it is not `~/Ailang-Self-Hosting-`.

## Install

```bash
git clone https://github.com/AiLang-Author/AssistantGTK.git
cd AssistantGTK
chmod +x install.sh
./install.sh
```

That builds the agent, GTK host, and desk; registers **Assistant** in the
Applications menu; links `~/.local/bin/assistant` and `~/.local/bin/lastlog`;
and runs `setup.sh` for API keys.

```bash
./install.sh --skip-keys --skip-postgres --skip-olympus
./install.sh --no-build          # menu entry only
./scripts/install_desktop.sh --uninstall
```

## Run

```bash
assistant
# or
./scripts/launch_assistant.sh
```

Does **not** touch leftover `assistant-agent --mcp` processes.

## Helper agents in the desktop Assistant

`assistant-host` has an Agent tool. The Assistant can hand a longer job, such
as research or reading several files, to a helper with its own conversation. A
helper can search the web and read and find files under the home folder, with
the same limits as the Assistant: not `.ssh`, not the Assistant's settings and
keys. It cannot change files, start programs or start another helper. One chat
turn runs at most 3 helpers of 6 model calls each, within the chat's time.

The workspace chat has the same helpers, and WebSearch, Read and Find. Unlike
the desk Assistant it cannot save files or start programs. Other programs that
use the local API get no tools.

This is separate from the `assistant-agent` program below, which is a terminal
agent with more tools. Both follow the same setting. `assistant-host` reads the
`upstream` form of `agents.conf`; a `provider` line works in `assistant-agent`
only.

## Which model the helper agents use

By default a helper agent runs on the same provider, model and key as the
Assistant. To choose another one, for example OpenRouter, use "Agents use" in
Assistant settings, or write `~/.config/kanso/assistant/agents.conf` (mode 600):

```
upstream https://openrouter.ai/api/v1
model anthropic/claude-sonnet-5.5
api_key_file /users/<name>/.config/kanso/assistant/openrouter_key
```

Delete the file to go back to the default. Without the file, the environment
variable `ASSISTANT_WORKER=provider[:model]` is used if it is set. The model
cannot choose. When the key or model is missing, the agent reports that and
does not run on another provider.

## Build

```bash
./build.sh                          # agent + tools
./build.sh --no-tools               # main binary only (fast iteration)
./build.sh --self-update            # rebuild, swap binaries, restart the app
./build.sh --self-update --dry-run  # print the stop/restart plan only
```

Compiles land in `/tmp` first and are copied to the project root only after
every build succeeds. `--self-update` stops the running desk/shell and its
`--host`/`--agent` children, swaps the binaries, and relaunches; long-lived
`--mcp` servers are left alone.

## Verify

```bash
./verify.sh                 # fast-compile both Assistant trees
./verify.sh --grep SYMBOL   # grep both trees for SYMBOL
./verify.sh SYMBOL          # grep both trees, then fast-compile both
./verify.sh --full          # full build (tools + main) of both trees
```

`verify.sh` checks this tree and the canonical AILang source tree (resolved
from `ailang.x` / `~/Assistant`); compiles use `--no-copy`, so nothing is
installed.

## Logs

```bash
lastlog           # path + tail the newest session log
lastlog -p        # path only
lastlog -f        # follow the newest log
lastlog -n 200    # last 200 lines
```

`lastlog` (linked into `~/.local/bin` by the installer) prints the newest of
`~/.config/kanso/assistant/logs/session_*.txt` (headless/TUI) or `~/.config/kanso/assistant/chat*.ndjson`
(live GTK chat).

## Config

| Path | Purpose |
|---|---|
| `~/.config/kanso/assistant/keys.env` | API keys (from `setup.sh`) |
| `~/.config/kanso/assistant/system_prompt.txt` | editable system prompt |
| `~/.config/kanso/assistant/assistant.json` | `max_tokens` and friends |
| `~/.config/kanso/assistant/providers/` | extra provider JSON |

Rebuild in place after source edits:

```bash
make
assistant
```

## Layout

| Path | Role |
|---|---|
| `Assistant.ailang` / `.x` | agent (`--host`, `--agent`, `--mcp`) |
| `shell/assistant_desk.ailang` | AppDesk MDI, chat, wrap, copy |
| `shell/assistant_shell_gtk.c` | native window, clipboard, blit |
| `cc_tools/` | tool workers |
| `config/system_prompt.txt` | shipped default prompt |
| `fonts/` | IBM Plex Mono VIF |
| `verify.sh` | one-shot grep + build across both trees |
| `scripts/lastlog.sh` | print/follow the newest session log |

The TUI lives in a separate repo. This tree’s `UI.ailang` is a headless stub
so the agent still compiles.
