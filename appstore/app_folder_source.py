"""Source reading for app-folder-check.py: comments, functions, messages.

Nothing here decides whether an app passes. These functions turn C++ text
into lists the rules can judge. They are pattern matching, not a compiler.
"""

import bisect
import functools
import re

CPP_SUFFIXES = (".c", ".cc", ".cpp", ".cxx", ".h", ".hh", ".hpp")

# A function whose name starts with one of these says it does work.
ACTION_WORDS = (
    "Open", "Save", "Load", "Play", "Record", "Print", "Export", "Import",
    "Connect", "Send", "Sync", "Apply", "Install", "Delete", "Write",
    "Download", "Upload", "Copy", "Paste", "Remove", "Undo", "Redo",
    "Encode", "Decode", "Convert", "Restore", "Backup",
)
ACTION_RE = re.compile(
    r"^_?(?:Do|do_)?(?:%s)(?![a-z])" % "|".join(
        "[%s%s]%s" % (word[0], word[0].lower(), word[1:])
        for word in ACTION_WORDS))
TRIVIAL_BODY_RE = re.compile(
    r"^(?:return\s*\(?\s*(?:B_OK|0|true|B_ERROR|B_NOT_SUPPORTED)\s*\)?\s*;)?$")
# name(arguments) const override {
FUNCTION_RE = re.compile(
    r"([A-Za-z_~][\w:~]*)\s*\(([^(){};]*(?:\([^(){};]*\)[^(){};]*)*)\)"
    r"\s*(?:const\b\s*)?(?:noexcept\b\s*)?(?:override\b\s*)?(?:final\b\s*)?\{")
NOT_FUNCTIONS = {"if", "for", "while", "switch", "catch", "return", "sizeof"}

CONTROL_RE = re.compile(r"\b(?:BMenuItem|BButton|BCheckBox)\b[^;{}()]*\(")
SEND_RE = re.compile(r"(?:\.|->)\s*SendMessage\s*\(")
MESSAGE_CODE_RE = re.compile(
    r"\bBMessage\s*\(\s*([A-Za-z_][\w:]*|'(?:\\.|[^'\\]){1,8}')\s*\)")
DIRECT_CODE_RE = re.compile(
    r"\s*((?:[A-Za-z_]\w*::)*(?:k[A-Z]\w*|[A-Z][A-Z0-9_]{2,})"
    r"|'(?:\\.|[^'\\]){1,8}')\s*[,)]")
CASE_RE = re.compile(
    r"\bcase\s*(?:\(\s*\w+\s*\)\s*)?\(?\s*([A-Za-z_][\w:]*|'(?:\\.|[^'\\]){1,8}')\s*\)?\s*:(?!:)")
COMPARE_RE = re.compile(
    r"\bwhat\s*[=!]=\s*([A-Za-z_][\w:]*|'(?:\\.|[^'\\]){1,8}')")

GUARD_RE = re.compile(r"\b__(?:KANSO|HAIKU)__\b")


@functools.lru_cache(maxsize=8)
def line_starts(text):
    """Offset of the first character of each line."""
    return [0] + [match.end() for match in re.finditer("\n", text)]


def line_of(text, offset):
    """1-based line number of a character offset."""
    return bisect.bisect_right(line_starts(text), offset)


@functools.lru_cache(maxsize=8)
def blank_comments(text, keep_strings=True):
    """Replace comments, and optionally string contents, with spaces.

    Offsets and line numbers stay the same, so a match in the result points
    at the same place in the original. Character constants are kept:
    message codes are written that way.
    """
    pattern = re.compile(
        r"//[^\n]*|/\*.*?\*/|\"(?:\\.|[^\"\\\n])*\"|'(?:\\.|[^'\\\n])*'",
        re.S)

    def spaces(match):
        found = match.group(0)
        if found.startswith("'"):
            return found
        if found.startswith('"') and keep_strings:
            return found
        return re.sub(r"[^\n]", " ", found)

    return pattern.sub(spaces, text)


def balanced_end(text, start, opener, closer):
    """Offset just past the closer matching text[start], or -1."""
    depth = 0
    for match in re.compile(
            "[%s]" % re.escape(opener + closer)).finditer(text, start):
        depth += 1 if match.group(0) == opener else -1
        if depth == 0:
            return match.end()
    return -1


@functools.lru_cache(maxsize=8)
def functions(text):
    """Every function definition as (name, line, body start, body end).

    text must have its comments blanked.
    """
    found = []
    for match in FUNCTION_RE.finditer(text):
        owner, _, name = match.group(1).rpartition("::")
        if name in NOT_FUNCTIONS or name == owner.split("::")[-1]:
            continue
        # "Settings::Settings() : fSaveName(name) {" ends in a member.
        before = text[max(0, match.start() - 200):match.start()].rstrip()
        if before.endswith(",") or re.search(r"(?<!:):$", before) \
                and not re.search(r"\b(?:public|protected|private)\s*:$", before):
            continue
        body = match.end() - 1
        end = balanced_end(text, body, "{", "}")
        if end < 0:
            continue
        found.append((name, line_of(text, match.start()), body, end))
    return found


def do_nothing_functions(text):
    """(name, line) of functions named after work that do none."""
    clean = blank_comments(text, keep_strings=False)
    found = []
    for name, line, start, end in functions(clean):
        if not ACTION_RE.match(name):
            continue
        body = " ".join(clean[start + 1:end - 1].split())
        if TRIVIAL_BODY_RE.match(body):
            found.append((name, line))
    return found


def enclosing_function(text, line):
    """Name of the function holding a line, or an empty string."""
    clean = blank_comments(text, keep_strings=False)
    for name, first, _, end in functions(clean):
        if first <= line <= line_of(clean, end):
            return name
    return ""


def last_name(code):
    """Constant name without its class or namespace."""
    return code if code.startswith("'") else code.split("::")[-1]


CONSTANT_RE = re.compile(
    r"(?:#\s*define\s+(\w+)\s+|\b(\w+)\s*=\s*)"
    r"\(?\s*('(?:\\.|[^'\\]){1,8}'|B_[A-Z_]+\b)")
NAMED_CONSTANT_RE = re.compile(
    r"#\s*define\s+(\w+)|\bconst\w*\s+[\w:]+\s+(\w+)\s*=")


def constant_values(text):
    """Message constants set to characters or a system code, by name."""
    return {first or second: value
        for first, second, value in CONSTANT_RE.findall(blank_comments(text))}


def constant_names(text):
    """Names a #define or a const gives, whatever their value."""
    return {first or second for first, second
        in NAMED_CONSTANT_RE.findall(blank_comments(text))}


def looks_constant(code):
    """False for a variable, as in BMessage(msg), which copies a message."""
    return code.startswith("'") or bool(re.match(r"k[A-Z]|[A-Z]", code))


def used_messages(text):
    """(code, line) for each message a control or a messenger sends."""
    clean = blank_comments(text)
    found = []
    for pattern, direct in ((CONTROL_RE, False), (SEND_RE, True)):
        for match in pattern.finditer(clean):
            opening = match.end() - 1
            end = balanced_end(clean, opening, "(", ")")
            if end < 0:
                continue
            arguments = clean[opening + 1:end]
            code = MESSAGE_CODE_RE.search(arguments)
            if code is None and direct:
                code = DIRECT_CODE_RE.match(arguments)
            if code is None:
                continue
            found.append((last_name(code.group(1)),
                line_of(clean, opening + 1 + code.start(1))))
    return found


def handled_messages(text):
    """Message codes named in a case, or compared with a message's what."""
    clean = blank_comments(text)
    codes = CASE_RE.findall(clean) + COMPARE_RE.findall(clean)
    return {last_name(code) for code in codes}


def disabled_blocks(text):
    """Lines holding #if 0."""
    return [number for number, line in enumerate(text.splitlines(), 1)
        if re.match(r"\s*#\s*if\s+0\b", line)]


def two_path_guards(text):
    """Lines of Kanso or Haiku platform guards that keep an #else path."""
    found = []
    stack = []
    for number, line in enumerate(text.splitlines(), 1):
        directive = re.match(r"\s*#\s*(ifdef|ifndef|if|elif|else|endif)\b(.*)",
            line)
        if not directive:
            continue
        kind, rest = directive.groups()
        if kind in ("if", "ifdef", "ifndef"):
            stack.append([number, bool(GUARD_RE.search(rest)), False])
        elif not stack:
            continue
        elif kind == "endif":
            first, guarded, has_else = stack.pop()
            if guarded and has_else:
                found.append(first)
        else:
            stack[-1][2] = True
            if GUARD_RE.search(rest):
                stack[-1][1] = True
    return sorted(found)
