# OpenCE App Jail Mount Layout

Status: a design, not built. The package keeps the maps, settings and saved
games in `.opence` in the player's home.

## Jail filesystem as OpenCE sees it

```
/boot/apps/OpenCE/
├── bin/opence              # the engine binary (read-only, from kpac)
├── lib/                    # engine support files (read-only, from kpac)
│   ├── brokers.txt
│   └── masters.txt
├── data/                   # GAME DATA: read-only mount of the sqfs container
│   ├── maps/
│   │   ├── bitmaps.map
│   │   ├── sounds.map
│   │   ├── loc.map
│   │   ├── ui.map
│   │   ├── a10.map ... d40.map      (campaign)
│   │   └── bloodgulch.map ...       (multiplayer)
│   └── shaders/            # if present in the retail install
└── save/                   # WRITABLE: private overlay for this jail instance
    ├── savegames/          # saved games (z:\savegame on the Xbox path layer)
    ├── profiles/           # player profiles
    ├── screenshots/
    ├── config.toml         # OpenCE runtime config (paths.data, etc.)
    └── cache/              # shader cache, downloaded maps
```

## How the jail sets it up (jaild / app-jail mount table)

```toml
# In the jail definition for com.kanso.opence
# (read by jaild when launching the app)

[[mounts]]
# Engine package: read-only bind from the installed kpac
source = "/boot/system/packages/opence/app"
target = "/boot/apps/OpenCE/bin"
type   = "bind"
flags  = ["ro", "noexec-off"]  # noexec-off: the binary lives here

[[mounts]]
# Game data container: loop-mounted squashfs, always read-only
source = "/data/game-data/opence.sqfs"
target = "/boot/apps/OpenCE/data"
type   = "squashfs"
flags  = ["ro", "nodev", "nosuid"]

[[mounts]]
# Save directory: private writable overlay per user
source = "/data/users/${USER}/opence"
target = "/boot/apps/OpenCE/save"
type   = "bind"
flags  = ["rw", "noexec", "nosuid", "nodev"]
# quota: 256M for saves, screenshots, shader cache
quota  = "256M"
```

## OpenCE config.toml (generated on first launch)

```toml
[paths]
# d:\ in the Xbox path translation layer (xbox_files.c)
data = "/boot/apps/OpenCE/data"
# z:\, u:\, t:\ save roots
saves = "/boot/apps/OpenCE/save"
```

## First-launch flow

1. Engine starts, reads config.toml (or generates defaults)
2. Checks `data/maps/` — if empty or missing bitmaps.map:
3. Sends IPC notification: `BMessage(KANSO_GAME_DATA_NEEDED)`
   - `app_id` = "com.kanso.opence"
   - `manifest` = "/boot/apps/OpenCE/lib/game-data.toml"
4. Kanso Game Data Importer launches with the manifest pre-loaded
5. User selects CD/ISO/folder → importer validates hashes → writes sqfs
6. jaild mounts the new sqfs at the data mount point
7. Engine gets notified (file watch or IPC reply) and reloads

## Mod overlay mounts

```
/boot/apps/OpenCE/data/          # base layer: retail sqfs (read-only)
/boot/apps/OpenCE/data-mod-1/    # overlay 1: e.g. SPV3 (read-only sqfs)
/boot/apps/OpenCE/data-mod-2/    # overlay 2: custom MP maps (read-only sqfs)
```

jaild composes these with overlayfs:

```toml
[[mounts]]
# Mod overlays: stacked read-only on top of base data
# lowerdir ordering: last listed = highest priority
source = "overlay"
target = "/boot/apps/OpenCE/data-merged"
type   = "overlay"
options = "lowerdir=/boot/apps/OpenCE/data-mod-2:/boot/apps/OpenCE/data-mod-1:/boot/apps/OpenCE/data"
flags  = ["ro", "nodev", "nosuid"]
```

The engine's `config.toml` points `paths.data` at `data-merged/` when mods
are active, or directly at `data/` when no mods are installed. No file is
ever copied or mutated — a mod's `maps/bloodgulch.map` simply shadows the
base one in the overlay stack.

## Multi-user sharing

The sqfs containers live in `/data/game-data/` (system-wide, root-owned).
Every user account on the machine sees the same read-only data mount.
Per-user state is isolated:

```
/data/users/alice/opence/    → Alice's saves, config, screenshots
/data/users/bob/opence/      → Bob's saves, config, screenshots
/data/game-data/opence.sqfs  → shared retail data (mounted into both jails)
/data/game-data/opence-mods/ → shared mod sqfs files
```

## Clean uninstall

Removing OpenCE from the App Store:
1. `kpac remove opence` unmounts all data/mod sqfs from every user's jail
2. Deletes the engine kpac and sqfs containers from `/data/game-data/`
3. Optionally keeps `/data/users/*/opence/` (saves) — user's choice at removal

Zero orphaned .map files in home directories.

## Reusability for future ports

Same pattern works for any game that separates engine from data:

| Port     | App ID              | Data source          | sqfs name        |
|----------|---------------------|----------------------|------------------|
| OpenCE   | com.kanso.opence    | Halo CE retail CD    | opence.sqfs      |
| vkQuake  | com.kanso.vkquake   | Quake shareware/full | vkquake.sqfs     |
| OpenMW   | com.kanso.openmw    | Morrowind retail     | openmw.sqfs      |
| GZDoom   | com.kanso.gzdoom    | Doom WADs            | gzdoom.sqfs      |

Each ships its own `game-data.toml` with the right hashes and
extraction steps. The importer is one shared system tool.
