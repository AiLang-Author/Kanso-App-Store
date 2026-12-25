# Kanso workbench hook. FreeCAD execs every InitGui.py in one namespace,
# so the toolbar lives in KansoGui and the timer calls that module.
import os
import sys

import FreeCAD as App

_here = os.path.dirname(os.path.abspath(sys._getframe(0).f_code.co_filename))
if _here not in sys.path:
    sys.path.insert(0, _here)

try:
    import KansoGui
    from PySide import QtCore
except Exception as exc:
    App.Console.PrintWarning("Kanso: gui module failed (%s)\n" % exc)
else:
    QtCore.QTimer.singleShot(0, KansoGui.install)
    QtCore.QTimer.singleShot(800, KansoGui.install)
