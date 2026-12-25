#!/usr/bin/env python3
"""Generate a QSettings-backed stand-in for KDE kconfig_compiler output."""

import argparse
import os
import re
import xml.etree.ElementTree as ET


def strip_ns(text):
    text = re.sub(r'\sxmlns(:\w+)?="[^"]*"', "", text)
    text = re.sub(r'\s\w+:\w+="[^"]*"', "", text)
    return text


def parse_kcfgc(path):
    opts = {}
    with open(path, encoding="utf-8") as handle:
        for raw in handle:
            line = raw.split("#", 1)[0].strip()
            if not line or "=" not in line:
                continue
            key, value = line.split("=", 1)
            opts[key.strip()] = value.strip()
    return opts


def unquote_list(value):
    if not value:
        return []
    parts = []
    for piece in value.split(","):
        piece = piece.strip().replace("\\", "").strip('"').strip("'")
        if piece:
            parts.append(piece)
    return parts


def getter_name(name):
    if len(name) >= 2 and name[1].isupper():
        return name
    return name[0].lower() + name[1:]


def setter_name(name):
    return "set" + name[0].upper() + name[1:]


def cxx_string(text):
    escaped = (
        text.replace("\\", "\\\\")
        .replace('"', '\\"')
        .replace("\n", "\\n")
    )
    return '"' + escaped + '"'


def is_cxx_expr(text):
    if not text:
        return False
    if "::" in text:
        return True
    return re.match(r"^[A-Za-z_][\w:]*\s*\(", text) is not None


def local(tag):
    return tag.rsplit("}", 1)[-1]


def qualified_type(entry_type, enum_name, use_enum, class_name):
    if entry_type == "Enum" and use_enum:
        return class_name + "::" + enum_name
    return cpp_type(entry_type, enum_name, use_enum)


def cpp_type(entry_type, enum_name, use_enum):
    if entry_type == "Bool":
        return "bool"
    if entry_type == "Int":
        return "int"
    if entry_type == "UInt":
        return "uint"
    if entry_type == "LongLong":
        return "qint64"
    if entry_type == "Double":
        return "double"
    if entry_type in ("String", "Path", "Url"):
        return "QString"
    if entry_type == "StringList":
        return "QStringList"
    if entry_type == "Color":
        return "QColor"
    if entry_type == "Font":
        return "QFont"
    if entry_type == "DateTime":
        return "QDateTime"
    if entry_type == "Enum":
        return enum_name if use_enum else "int"
    raise SystemExit("unsupported kcfg type " + entry_type)


def default_expr(entry_type, text, enum_name, choices, use_enum):
    text = (text or "").strip()
    cxx = is_cxx_expr(text)
    if entry_type == "Bool":
        return "true" if text.lower() == "true" else "false"
    if entry_type in ("Int", "UInt", "LongLong"):
        return text if text else "0"
    if entry_type == "Double":
        return text if text else "0.0"
    if entry_type in ("String", "Path", "Url"):
        if cxx:
            return text
        return "QString::fromUtf8(" + cxx_string(text) + ")" if text else "QString()"
    if entry_type == "StringList":
        if not text:
            return "QStringList()"
        items = [p.strip() for p in text.split(",") if p.strip()]
        inner = ", ".join("QString::fromUtf8(" + cxx_string(i) + ")" for i in items)
        return "QStringList{" + inner + "}"
    if entry_type == "Color":
        if not text:
            return "QColor()"
        if cxx:
            return text
        parts = [p.strip() for p in text.split(",")]
        if len(parts) >= 3 and all(p.lstrip("-").isdigit() for p in parts[:4] if p):
            alpha = parts[3] if len(parts) > 3 else "255"
            return "QColor(%s, %s, %s, %s)" % (parts[0], parts[1], parts[2], alpha)
        return "QColor(QString::fromUtf8(" + cxx_string(text) + "))"
    if entry_type == "Font":
        if not text:
            return "QFont()"
        if cxx:
            return text
        return "QFont(QString::fromUtf8(" + cxx_string(text) + "))"
    if entry_type == "DateTime":
        if cxx:
            return text
        if not text:
            return "QDateTime()"
        return 'QDateTime::fromString(QString::fromUtf8(' + cxx_string(text) + '), Qt::ISODate)'
    if entry_type == "Enum":
        if text in choices:
            if use_enum:
                return text
            return str(choices.index(text))
        return ("static_cast<" + enum_name + ">(0)") if use_enum else "0"
    return "0"


def read_expr(entry_type, key_expr, fallback, enum_name, use_enum):
    if entry_type == "Bool":
        return "s.value(%s, %s).toBool()" % (key_expr, fallback)
    if entry_type == "Int":
        return "s.value(%s, %s).toInt()" % (key_expr, fallback)
    if entry_type == "UInt":
        return "s.value(%s, %s).toUInt()" % (key_expr, fallback)
    if entry_type == "LongLong":
        return "s.value(%s, %s).toLongLong()" % (key_expr, fallback)
    if entry_type == "Double":
        return "s.value(%s, %s).toDouble()" % (key_expr, fallback)
    if entry_type in ("String", "Path", "Url"):
        return "s.value(%s, %s).toString()" % (key_expr, fallback)
    if entry_type == "StringList":
        return "s.value(%s, %s).toStringList()" % (key_expr, fallback)
    if entry_type == "Enum" and not use_enum:
        return "s.value(%s, %s).toInt()" % (key_expr, fallback)
    if entry_type == "Enum":
        return "static_cast<%s>(s.value(%s, static_cast<int>(%s)).toInt())" % (
            enum_name, key_expr, fallback)
    if entry_type == "Color":
        return (
            "[&]() { const QVariant v = s.value(%s); "
            "if (v.isValid()) { const QColor c(v.toString()); if (c.isValid()) return c; } "
            "return %s; }()"
        ) % (key_expr, fallback)
    if entry_type == "Font":
        return (
            "[&]() { QFont font; const QVariant v = s.value(%s); "
            "if (v.isValid() && font.fromString(v.toString())) return font; "
            "return %s; }()"
        ) % (key_expr, fallback)
    if entry_type == "DateTime":
        return (
            "[&]() { const QVariant v = s.value(%s); "
            "if (v.isValid()) { const QDateTime dt = QDateTime::fromString(v.toString(), Qt::ISODate); "
            "if (dt.isValid()) return dt; } return %s; }()"
        ) % (key_expr, fallback)
    raise SystemExit("unsupported read " + entry_type)


def write_expr(entry_type, use_enum):
    if entry_type == "Bool":
        return "value"
    if entry_type in ("Int", "UInt", "LongLong", "Double", "String", "StringList", "Path", "Url"):
        return "value"
    if entry_type == "Enum" and not use_enum:
        return "value"
    if entry_type == "Enum":
        return "static_cast<int>(value)"
    if entry_type == "Color":
        return "value.name(QColor::HexArgb)"
    if entry_type == "Font":
        return "value.toString()"
    if entry_type == "DateTime":
        return "value.toString(Qt::ISODate)"
    raise SystemExit("unsupported write " + entry_type)


def collect(kcfg_path):
    text = strip_ns(open(kcfg_path, encoding="utf-8").read())
    root = ET.fromstring(text)
    kcfgfile = "kmymoney/kmymoneyrc"
    for child in root:
        if local(child.tag) == "kcfgfile":
            kcfgfile = child.attrib.get("name", kcfgfile)
    entries = []
    for group in root:
        if local(group.tag) != "group":
            continue
        group_name = group.attrib.get("name", "General")
        for entry in group:
            if local(entry.tag) != "entry":
                continue
            name = entry.attrib.get("name", "").strip()
            if not name:
                continue
            entry_type = entry.attrib.get("type", "String")
            if not entry_type:
                entry_type = "String"
            default_text = ""
            default_code = False
            choices = []
            choices_name = name
            for item in entry:
                tag = local(item.tag)
                if tag == "default":
                    default_text = (item.text or "").strip()
                    default_code = item.attrib.get("code", "").lower() == "true"
                elif tag == "choices":
                    choices_name = item.attrib.get("name", name)
                    for choice in item:
                        if local(choice.tag) == "choice":
                            choices.append(choice.attrib.get("name"))
            entries.append({
                "group": group_name,
                "name": name,
                "type": entry_type,
                "default": default_text,
                "code": default_code,
                "choices": choices,
                "enum": choices_name or name,
            })
    return kcfgfile, entries


def generate(kcfgc_path, out_dir):
    opts = parse_kcfgc(kcfgc_path)
    class_name = opts.get("ClassName")
    if not class_name:
        raise SystemExit("kcfgc has no ClassName: " + kcfgc_path)
    src_dir = os.path.dirname(os.path.abspath(kcfgc_path))
    kcfg_name = opts.get("File", "").strip().strip('"')
    kcfg_path = kcfg_name if os.path.isabs(kcfg_name) else os.path.join(src_dir, kcfg_name)
    kcfgfile, entries = collect(kcfg_path)
    base = os.path.splitext(os.path.basename(kcfgc_path))[0]
    singleton = opts.get("Singleton", "false").lower() == "true"
    mutators = opts.get("Mutators", "false").lower() == "true"
    use_enum = opts.get("UseEnumTypes", "false").lower() == "true"
    default_getters = opts.get("DefaultValueGetters", "false").lower() == "true"
    custom = opts.get("CustomAdditions", "false").lower() == "true"
    visibility = opts.get("Visibility", "").strip()
    includes = unquote_list(opts.get("IncludeFiles", ""))
    source_includes = unquote_list(opts.get("SourceIncludeFiles", ""))
    static = "static " if singleton else ""
    const = "" if singleton else " const"

    header = []
    header.append("#pragma once")
    header.append("/* Generated by qt-k kcfggen.py. QSettings stand-in for kconfig_compiler. */")
    for inc in includes:
        header.append('#include "%s"' % inc)
    header.append("#include <kf6qt.h>")
    vis = (visibility + " ") if visibility else ""
    header.append("class %s%s : public KCoreConfigSkeleton {" % (vis, class_name))
    header.append("public:")
    if singleton:
        header.append("    static %s* self();" % class_name)
    header.append("    void save() override;")
    header.append("    void load() override;")
    header.append("    bool useDefaults(bool use);")
    seen_enums = set()
    for entry in entries:
        if entry["type"] == "Enum" and entry["enum"] not in seen_enums:
            seen_enums.add(entry["enum"])
            names = ", ".join(entry["choices"]) if entry["choices"] else "Value0"
            header.append("    enum %s { %s };" % (entry["enum"], names))
    for entry in entries:
        gname = getter_name(entry["name"])
        ctype = cpp_type(entry["type"], entry["enum"], use_enum)
        header.append("    %s%s %s()%s;" % (static, ctype, gname, const))
        if mutators:
            header.append("    %svoid %s(%s value);" % (static, setter_name(entry["name"]), ctype))
        if default_getters:
            header.append("    %s%s default%sValue()%s;" % (static, ctype, entry["name"][0].upper() + entry["name"][1:], const))
    if custom:
        header.append('#include "%s_addons.h"' % class_name.lower())
    header.append("private:")
    header.append("    explicit %s();" % class_name)
    header.append("};")
    header.append("")

    impl = []
    impl.append('#include "%s.h"' % base)
    impl.append("#include <QDir>")
    impl.append("#include <QFileInfo>")
    impl.append("")
    impl.append("static bool %s_useDefaults = false;" % base)
    impl.append("static QString %s_kcfgPath()" % base)
    impl.append("{")
    impl.append("    const QString leaf = QString::fromUtf8(%s);" % cxx_string(kcfgfile))
    impl.append("    const QString baseDir = QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation);")
    impl.append("    const QString path = baseDir + QLatin1Char('/') + leaf;")
    impl.append("    QDir().mkpath(QFileInfo(path).path());")
    impl.append("    return path;")
    impl.append("}")
    impl.append("")
    if singleton:
        impl.append("%s* %s::self()" % (class_name, class_name))
        impl.append("{")
        impl.append("    static %s instance;" % class_name)
        impl.append("    return &instance;")
        impl.append("}")
        impl.append("")
    impl.append("%s::%s() : KCoreConfigSkeleton(nullptr) {}" % (class_name, class_name))
    impl.append("void %s::save()" % class_name)
    impl.append("{")
    impl.append("    QSettings s(%s_kcfgPath(), QSettings::IniFormat);" % base)
    impl.append("    s.sync();")
    impl.append("}")
    impl.append("void %s::load() {}" % class_name)
    impl.append("bool %s::useDefaults(bool use)" % class_name)
    impl.append("{")
    impl.append("    const bool previous = %s_useDefaults;" % base)
    impl.append("    %s_useDefaults = use;" % base)
    impl.append("    return previous;")
    impl.append("}")
    impl.append("")
    for entry in entries:
        gname = getter_name(entry["name"])
        ctype = cpp_type(entry["type"], entry["enum"], use_enum)
        fallback = entry["default"] if entry["code"] else default_expr(
            entry["type"], entry["default"], entry["enum"], entry["choices"], use_enum)
        key = entry["group"] + "/" + entry["name"]
        key_expr = "QString::fromUtf8(" + cxx_string(key) + ")"
        reader = read_expr(entry["type"], key_expr, fallback, entry["enum"], use_enum)
        qual = class_name + "::"
        qtype = qualified_type(entry["type"], entry["enum"], use_enum, class_name)
        impl.append("%s %s%s()%s" % (qtype, qual, gname, const))
        impl.append("{")
        impl.append("    if (%s_useDefaults) return %s;" % (base, fallback))
        impl.append("    QSettings s(%s_kcfgPath(), QSettings::IniFormat);" % base)
        impl.append("    return %s;" % reader)
        impl.append("}")
        impl.append("")
        if mutators:
            stored = write_expr(entry["type"], use_enum)
            impl.append("void %s%s(%s value)" % (qual, setter_name(entry["name"]), qtype))
            impl.append("{")
            impl.append("    QSettings s(%s_kcfgPath(), QSettings::IniFormat);" % base)
            impl.append("    s.setValue(%s, %s);" % (key_expr, stored))
            impl.append("    s.sync();")
            impl.append("}")
            impl.append("")
        if default_getters:
            impl.append("%s %sdefault%sValue()%s" % (qtype, qual, entry["name"][0].upper() + entry["name"][1:], const))
            impl.append("{")
            impl.append("    return %s;" % fallback)
            impl.append("}")
            impl.append("")
    for inc in source_includes:
        impl.append('#include "%s"' % inc)

    os.makedirs(out_dir, exist_ok=True)
    with open(os.path.join(out_dir, base + ".h"), "w", encoding="utf-8") as handle:
        handle.write("\n".join(header) + "\n")
    with open(os.path.join(out_dir, base + ".cpp"), "w", encoding="utf-8") as handle:
        handle.write("\n".join(impl) + "\n")


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--kcfgc", required=True)
    parser.add_argument("--out", required=True)
    args = parser.parse_args()
    generate(args.kcfgc, args.out)


if __name__ == "__main__":
    main()
