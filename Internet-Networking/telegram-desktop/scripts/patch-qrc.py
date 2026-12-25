#!/usr/bin/env python3
"""Drop the MicroTeX bundled.qrc comment.

Qt6CoreMacros _qt6_parse_qrc_file scans with <file[^<]+ and does not
skip XML comments. The comment contains <file>.ttf, so cmake records a
dependency whose name is the rest of the comment.
"""
import os
from pathlib import Path

p = Path(os.environ["KANSO_PORT_WORK"] + "/telegram/src/tdesktop-7.1.3-full/Telegram/ThirdParty/MicroTeX/res/bundled.qrc")
t = p.read_text()
a = t.find("<!--")
b = t.find("-->", a) if a >= 0 else -1
if a >= 0 and b > a:
    t = t[:a] + t[b + 3 :]
    p.write_text(t)
    print("qrc comment removed")
else:
    print("qrc comment absent")
