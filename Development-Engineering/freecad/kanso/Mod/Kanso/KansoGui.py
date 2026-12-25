# Kanso helpers for FreeCAD 1.1 on the guest.
# First launch turns the sketch grid on and selects Part Design for the next start.
# The Kanso toolbar stays visible across workbench changes.
#
# This is a real module. FreeCAD execs every InitGui.py in one shared
# namespace, and names defined there are gone by the time a timer runs.

import FreeCAD as App

try:
    from PySide import QtCore, QtGui, QtWidgets
except Exception as exc:
    QtCore = None
    QtGui = None
    QtWidgets = None
    App.Console.PrintWarning("Kanso: PySide missing (%s)\n" % exc)

_state = {"installed": False, "observer": None}


def _param(path):
    return App.ParamGet(path)


def apply_defaults():
    """Apply the guest defaults once. A later manual change is left alone."""
    kanso = _param("User parameter:BaseApp/Preferences/Mod/Kanso")
    if kanso.GetBool("DefaultsApplied", False):
        return
    sketcher = _param("User parameter:BaseApp/Preferences/Mod/Sketcher/General")
    sketcher.SetBool("ShowGrid", True)
    sketcher.SetBool("GridAuto", True)
    general = _param("User parameter:BaseApp/Preferences/General")
    general.SetString("AutoloadModule", "PartDesignWorkbench")
    kanso.SetBool("DefaultsApplied", True)
    App.Console.PrintMessage(
        "Kanso: first-launch defaults applied "
        "(sketch grid on, next start is Part Design)\n"
    )


def fit_active(*_args):
    import FreeCADGui as Gui

    doc = Gui.ActiveDocument
    if doc is None:
        return
    view = doc.ActiveView
    if view is not None and hasattr(view, "fitAll"):
        view.fitAll()


def leave_sketch(*_args):
    import FreeCADGui as Gui

    try:
        Gui.runCommand("Sketcher_LeaveSketch")
    except Exception as exc:
        App.Console.PrintWarning("Kanso: leave sketch command failed: %s\n" % exc)
    try:
        gdoc = Gui.ActiveDocument
        if gdoc is not None:
            gdoc.resetEdit()
    except Exception:
        pass
    try:
        if App.ActiveDocument is not None:
            App.ActiveDocument.recompute()
    except Exception:
        pass
    if QtCore is not None:
        QtCore.QTimer.singleShot(100, fit_active)


def _sketch_and_body(doc):
    import FreeCADGui as Gui

    sketch = None
    for obj in Gui.Selection.getSelection():
        if getattr(obj, "TypeId", "") == "Sketcher::SketchObject":
            sketch = obj
            break
    if sketch is None:
        try:
            edit = Gui.ActiveDocument.getInEdit()
            obj = None if edit is None else edit.Object
            if obj is not None and obj.TypeId == "Sketcher::SketchObject":
                sketch = obj
        except Exception:
            sketch = None
    if sketch is None:
        sketches = [o for o in doc.Objects if o.TypeId == "Sketcher::SketchObject"]
        if sketches:
            sketch = sketches[-1]
    if sketch is None:
        return None, None

    body = None
    bodies = []
    for obj in doc.Objects:
        if getattr(obj, "TypeId", "") != "PartDesign::Body":
            continue
        bodies.append(obj)
        try:
            if sketch in list(obj.Group):
                body = obj
        except Exception:
            pass
    if body is None and len(bodies) == 1:
        body = bodies[0]
    return sketch, body


def do_pad(*_args):
    import FreeCADGui as Gui

    doc = App.ActiveDocument
    if doc is None:
        App.Console.PrintWarning("Kanso: no document to pad\n")
        return
    leave_sketch()
    sketch, body = _sketch_and_body(doc)
    if sketch is None:
        App.Console.PrintWarning("Kanso: no sketch to pad\n")
        return
    try:
        Gui.activateWorkbench("PartDesignWorkbench")
    except Exception as exc:
        App.Console.PrintWarning("Kanso: Part Design workbench: %s\n" % exc)
    if body is None:
        body = doc.addObject("PartDesign::Body", "Body")
        doc.recompute()
    try:
        group = list(body.Group)
    except Exception:
        group = []
    if sketch not in group:
        try:
            body.addObject(sketch)
        except Exception as exc:
            App.Console.PrintWarning(
                "Kanso: could not move the sketch into the body: %s\n" % exc
            )
    try:
        Gui.ActiveDocument.setActiveObject("pdbody", body)
    except Exception as exc:
        App.Console.PrintWarning("Kanso: active body: %s\n" % exc)
    Gui.Selection.clearSelection()
    Gui.Selection.addSelection(sketch)
    before = set(obj.Name for obj in doc.Objects)
    try:
        Gui.runCommand("PartDesign_Pad")
    except Exception as exc:
        App.Console.PrintWarning("Kanso: Pad command failed: %s\n" % exc)
    created = [
        obj
        for obj in doc.Objects
        if obj.Name not in before and getattr(obj, "TypeId", "") == "PartDesign::Pad"
    ]
    if created:
        App.Console.PrintMessage("Kanso: Pad ready\n")
        return
    try:
        try:
            pad = body.newObject("PartDesign::Pad", "Pad")
        except AttributeError:
            pad = doc.addObject("PartDesign::Pad", "Pad")
            body.addObject(pad)
        pad.Profile = sketch
        pad.Length = 10.0
        doc.recompute()
        App.Console.PrintMessage("Kanso: created a 10 mm Pad\n")
    except Exception as exc:
        App.Console.PrintError("Kanso: could not create a Pad: %s\n" % exc)


class _PadObserver:
    def slotCreatedObject(self, obj):
        try:
            if QtCore is not None and getattr(obj, "TypeId", "") == "PartDesign::Pad":
                QtCore.QTimer.singleShot(150, fit_active)
        except Exception:
            pass


def _text_only():
    try:
        return QtCore.Qt.ToolButtonTextOnly
    except AttributeError:
        return QtCore.Qt.ToolButtonStyle.ToolButtonTextOnly


def ensure_toolbar():
    import FreeCADGui as Gui

    if QtWidgets is None:
        return
    mw = Gui.getMainWindow()
    if mw is None:
        return
    tb = mw.findChild(QtWidgets.QToolBar, "Kanso")
    if tb is None:
        tb = QtWidgets.QToolBar("Kanso", mw)
        tb.setObjectName("Kanso")
        tb.setToolButtonStyle(_text_only())
        for label, slot in (
            ("Leave sketch", leave_sketch),
            ("Pad", do_pad),
            ("Fit", fit_active),
        ):
            # Qt 6 moved QAction from QtWidgets to QtGui.
            action_type = getattr(QtGui, "QAction", None) or QtWidgets.QAction
            action = action_type(label, tb)
            action.triggered.connect(slot)
            tb.addAction(action)
        mw.addToolBar(tb)
        App.Console.PrintMessage("Kanso: toolbar ready (Leave sketch, Pad, Fit)\n")
    tb.setVisible(True)
    tb.show()


def _on_workbench(_name):
    if QtCore is None:
        return
    QtCore.QTimer.singleShot(0, ensure_toolbar)
    QtCore.QTimer.singleShot(300, ensure_toolbar)


def install():
    global _state
    if QtCore is None or QtWidgets is None:
        App.Console.PrintWarning("Kanso: toolbar skipped, PySide is missing\n")
        return
    try:
        installed = _state["installed"]
    except NameError:
        _state = {"installed": False, "observer": None}
        installed = False
    if installed:
        ensure_toolbar()
        return
    try:
        apply_defaults()
    except Exception as exc:
        App.Console.PrintWarning("Kanso: defaults skipped: %s\n" % exc)
    observer = _PadObserver()
    try:
        App.addDocumentObserver(observer)
        _state["observer"] = observer
    except Exception as exc:
        App.Console.PrintWarning("Kanso: observer skipped: %s\n" % exc)
    try:
        import FreeCADGui as Gui

        mw = Gui.getMainWindow()
        if mw is not None:
            mw.workbenchActivated.connect(_on_workbench)
    except Exception as exc:
        App.Console.PrintWarning("Kanso: workbench hook skipped: %s\n" % exc)
    _state["installed"] = True
    ensure_toolbar()
