#!/usr/bin/env python3
"""Skip QAccessible::Attribute::Orientation on Qt older than 6.11."""
import os
from pathlib import Path

path = Path(os.environ["KANSO_PORT_WORK"] + "/telegram/src/tdesktop-7.1.3-full/Telegram/lib_ui/ui/accessible/ui_accessible_widget.cpp")
text = path.read_text()
if "QT_VERSION_CHECK(6, 11, 0)" in text:
    raise SystemExit(0)
old1 = (
    "QList<QAccessible::Attribute> Widget::attributeKeys() const {\n"
    "\tauto result = QList<QAccessible::Attribute>();\n"
    "\tif (rp()->accessibilityOrientation().has_value()) {\n"
    "\t\tresult.append(QAccessible::Attribute::Orientation);\n"
    "\t}\n"
    "\treturn result;\n"
    "}"
)
new1 = (
    "QList<QAccessible::Attribute> Widget::attributeKeys() const {\n"
    "\tauto result = QList<QAccessible::Attribute>();\n"
    "#if QT_VERSION >= QT_VERSION_CHECK(6, 11, 0)\n"
    "\tif (rp()->accessibilityOrientation().has_value()) {\n"
    "\t\tresult.append(QAccessible::Attribute::Orientation);\n"
    "\t}\n"
    "#endif\n"
    "\treturn result;\n"
    "}"
)
old2 = (
    "QVariant Widget::attributeValue(QAccessible::Attribute key) const {\n"
    "\tif (key == QAccessible::Attribute::Orientation) {\n"
)
new2 = (
    "QVariant Widget::attributeValue(QAccessible::Attribute key) const {\n"
    "#if QT_VERSION >= QT_VERSION_CHECK(6, 11, 0)\n"
    "\tif (key == QAccessible::Attribute::Orientation) {\n"
)
if old1 not in text or old2 not in text:
    raise SystemExit("accessibility patch did not match")
text = text.replace(old1, new1, 1).replace(old2, new2, 1)
# Close the 6.11 guard before the final return in attributeValue.
needle = "\treturn QVariant();\n}\n\n} // namespace Ui::Accessible\n"
insert = "#else\n\t(void)key;\n#endif\n\treturn QVariant();\n}\n\n} // namespace Ui::Accessible\n"
if needle not in text:
    raise SystemExit("attributeValue tail did not match")
text = text.replace(needle, insert, 1)
path.write_text(text)
print("patched Qt 6.10 accessibility")
