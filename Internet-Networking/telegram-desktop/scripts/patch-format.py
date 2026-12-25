#!/usr/bin/env python3
import os
from pathlib import Path

root = Path(os.environ["KANSO_PORT_WORK"] + "/telegram/src/tdesktop-7.1.3-full/Telegram/lib_webview")
(root / "format").write_text(
    "#pragma once\n"
    "#include \"" + os.environ["KANSO_PORT_WORK"] + "/telegram/prefix/include/fmt/format.h\"\n"
    "namespace std {\n"
    "using fmt::format;\n"
    "using fmt::vformat;\n"
    "using fmt::make_format_args;\n"
    "}\n"
)
print("format shim written")

http = root / "webview/platform/linux/webview_linux_http_server.cpp"
text = http.read_text()
anchor = "#include <QtNetwork/QNetworkReply>\n"
if "#include <format>" not in text:
    if anchor not in text:
        raise SystemExit("include anchor missing")
    text = text.replace(anchor, anchor + "#include <format>\n", 1)
    http.write_text(text)
    print("http include added")
else:
    print("http include present")

gtk = root / "webview/platform/linux/webview_linux_webkitgtk.cpp"
gt = gtk.read_text()
old_sock = (
    "\tconst auto socketPath = std::vformat(\n"
    "\t\tstd::string_view(SocketPath),\n"
    "\t\tstd::make_format_args(\n"
    "\t\t\tstatic_cast<const std::string>(\n"
    "\t\t\t\t_serviceProcess.get_identifier())));\n"
)
new_sock = (
    "\tconst auto serviceId = static_cast<const std::string>(\n"
    "\t\t_serviceProcess.get_identifier());\n"
    "\tconst auto socketPath = std::vformat(\n"
    "\t\tstd::string_view(SocketPath),\n"
    "\t\tstd::make_format_args(serviceId));\n"
)
old_pid = (
    "\tauto connection = Gio::DBusConnection::new_for_address_sync(\n"
    "\t\tSocketPathToDBusAddress(\n"
    "\t\t\tstd::vformat(\n"
    "\t\t\t\tstd::string_view(SocketPath),\n"
    "\t\t\t\tstd::make_format_args(\n"
    "\t\t\t\t\tstatic_cast<const std::string>(\n"
    "\t\t\t\t\t\tstd::to_string(getpid()))))),\n"
    "\t\tGio::DBusConnectionFlags::AUTHENTICATION_CLIENT_);\n"
)
new_pid = (
    "\tconst auto pidText = std::to_string(getpid());\n"
    "\tauto connection = Gio::DBusConnection::new_for_address_sync(\n"
    "\t\tSocketPathToDBusAddress(\n"
    "\t\t\tstd::vformat(\n"
    "\t\t\t\tstd::string_view(SocketPath),\n"
    "\t\t\t\tstd::make_format_args(pidText))),\n"
    "\t\tGio::DBusConnectionFlags::AUTHENTICATION_CLIENT_);\n"
)
if old_sock in gt:
    gt = gt.replace(old_sock, new_sock, 1)
    print("socket path args named")
elif "make_format_args(serviceId)" in gt:
    print("socket path args present")
else:
    raise SystemExit("socket path anchor missing")
if old_pid in gt:
    gt = gt.replace(old_pid, new_pid, 1)
    print("pid args named")
elif "make_format_args(pidText)" in gt:
    print("pid args present")
else:
    raise SystemExit("pid anchor missing")
gtk.write_text(gt)

cmake = root / "CMakeLists.txt"
ct = cmake.read_text()
old = (
    "target_link_libraries(lib_webview\n"
    "PUBLIC\n"
    "    desktop-app::lib_ui\n"
    "    desktop-app::lib_base\n"
    ")"
)
new = old[:-2] + "    fmt\n)"
if "    fmt\n)" not in ct:
    if old not in ct:
        raise SystemExit("cmake anchor missing")
    cmake.write_text(ct.replace(old, new, 1))
    print("cmake fmt added")
else:
    print("cmake fmt present")
