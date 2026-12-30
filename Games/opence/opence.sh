#!/bin/sh
# The program's folder is read-only: settings, saved games and the maps are
# in the player's home. The App Store updates the game, not the game itself.
export XDG_RUNTIME_DIR="${XDG_RUNTIME_DIR:-/run/user/$(id -u)}"
export HALO_CONFIG_FILE="$HOME/.opence/config.toml"
export HALO_UPDATE_AUTO=false
mkdir -p "$HOME/.opence"
cd "$HOME/.opence" || exit 1
exec /usr/lib/kanso/opence/opence "$@"
