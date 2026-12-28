"""Make Banks.h, the banks of voices inside the plug-in, from upstream's zip file.

usage: banks.py BUILTIN_PGM_ZIP OUT_FILE
"""
import os
import sys
import zipfile

BANK = 4096
HEADER = bytes([0xf0, 0x43, 0, 9, 0x20, 0])


def main():
    banks = []
    with zipfile.ZipFile(sys.argv[1]) as source:
        for name in sorted(source.namelist()):
            data = source.read(name)
            if not name.endswith('.syx') or len(data) != BANK + 8 or data[:6] != HEADER:
                sys.exit(f'banks.py: {name} is not a bank of 32 voices')
            # "SynprezFM_01.syx"
            title = os.path.basename(name)[:-4].replace('_', ' ')
            banks.append((title, bytes(byte & 0x7f for byte in data[6:6 + BANK])))
    lines = ['// Made by tools/banks.py.', '#pragma once', '', '#include <cstdint>', '',
             f'static const int kOwnBankCount = {len(banks)};',
             'static const char* const kOwnBankNames[] = {']
    lines += [f'\t"{title}",' for title, _ in banks]
    lines += ['};', f'static const uint8_t kOwnBanks[][{BANK}] = {{']
    lines += ['{' + ','.join(map(str, data)) + '},' for _, data in banks]
    lines += ['};', '']
    text = '\n'.join(lines)
    if os.path.exists(sys.argv[2]):
        with open(sys.argv[2], encoding='utf-8') as file:
            if file.read() == text:
                return
    with open(sys.argv[2], 'w', encoding='utf-8') as file:
        file.write(text)


main()
