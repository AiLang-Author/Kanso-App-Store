"""Make BinaryData, the files inside the plug-in, as JUCE's own tool does.

usage: bindata.py OUT_FOLDER FILE...
"""
import io
import os
import re
import sys


def write(path, text):
    """Only what changed, so that make has less to do."""
    if os.path.exists(path):
        with open(path, encoding='utf-8') as file:
            if file.read() == text:
                return
    with open(path, 'w', encoding='utf-8') as file:
        file.write(text)


def main():
    out, files = sys.argv[1], sys.argv[2:]
    names = {}
    for path in files:
        base = os.path.basename(path)
        name = re.sub(r'[^A-Za-z0-9_]', '', re.sub(r'[ .]', '_', base))
        if name[0].isdigit():
            name = '_' + name
        # "A B" and "A_B" come to the same, and JUCE numbers them.
        unique, number = name, 2
        while unique in names:
            unique, number = name + str(number), number + 1
        names[unique] = (os.path.abspath(path), base)
    with io.StringIO() as h:
        h.write('// Made by tools/bindata.py.\n#pragma once\n\nnamespace BinaryData\n{\n')
        for name, (path, _) in names.items():
            h.write(f'extern const char {name}[];\n'
                    f'constexpr int {name}Size = {os.path.getsize(path)};\n')
        h.write(f'constexpr int namedResourceListSize = {len(names)};\n'
                'extern const char* namedResourceList[];\n'
                'extern const char* originalFilenames[];\n'
                'const char* getNamedResource (const char* name, int& size);\n'
                'const char* getNamedResourceOriginalFilename (const char* name);\n}\n')
        write(os.path.join(out, 'BinaryData.h'), h.getvalue())
    with io.StringIO() as c:
        c.write('// Made by tools/bindata.py.\n#include "BinaryData.h"\n#include <cstring>\n\n')
        for name, (path, _) in names.items():
            symbol = f'_ZN10BinaryData{len(name)}{name}E'
            c.write(f'asm (".section .rodata\\n.balign 16\\n.global {symbol}\\n'
                    f'.hidden {symbol}\\n{symbol}:\\n.incbin \\"{path}\\"\\n.byte 0\\n'
                    f'.previous\\n");\n')
        c.write('\nnamespace BinaryData\n{\nconst char* namedResourceList[] = {\n')
        c.writelines(f'\t"{name}",\n' for name in names)
        c.write('};\nconst char* originalFilenames[] = {\n')
        c.writelines('\t"%s",\n' % base for _, base in names.values())
        c.write('};\n\nconst char*\ngetNamedResource (const char* name, int& size)\n{\n')
        for name in names:
            c.write(f'\tif (std::strcmp (name, "{name}") == 0) {{\n'
                    f'\t\tsize = {name}Size;\n\t\treturn {name};\n\t}}\n')
        c.write('\tsize = 0;\n\treturn nullptr;\n}\n\nconst char*\n'
                'getNamedResourceOriginalFilename (const char* name)\n{\n'
                '\tfor (int i = 0; i < namedResourceListSize; i++)\n'
                '\t\tif (std::strcmp (name, namedResourceList[i]) == 0)\n'
                '\t\t\treturn originalFilenames[i];\n\treturn nullptr;\n}\n}\n')
        write(os.path.join(out, 'BinaryData.cpp'), c.getvalue())


main()
