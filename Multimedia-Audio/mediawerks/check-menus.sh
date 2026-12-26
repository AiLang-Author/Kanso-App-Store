#!/bin/sh
# Every menu item must do something: fails when an action given to add_action()
# has no handler in HandleMenuAction(). Run by the Makefile.
cd "$(dirname "$0")" || exit 1
python3 - <<'P'
import re, sys
src = open("MainWindow.cpp").read()
bad = []
prefixes = re.findall(r'strncmp\(action, "([^"]+)"', src)
for label, action, command in re.findall(
        r'add_action\(\s*\w+,\s*"([^"]*)",\s*"([^"]*)",\s*(\w+)', src):
    if command != "kMsgMenuAction":
        continue
    if 'strcmp(action, "%s")' % action not in src and not any(
            action.startswith(p) for p in prefixes):
        bad.append("%s (%s)" % (label, action))
if bad:
    sys.exit("Menu items without a handler:\n  " + "\n  ".join(bad))
P
