#!/usr/bin/env python3
"""Prints the STICKY_APP_ICON line for a Lucide-style SVG: the shelf's 32 by 32 icon as 256 hex
digits, 0 = ink. Runs on a Mac, see scripts/lucide.py.

    ../ha-on-cn/.venv/bin/python scripts/app-icon.py apps/gym/icon.svg
"""

import sys

from lucide import bitmap


def main():
    if len(sys.argv) != 2:
        sys.exit('usage: app-icon.py <file.svg>')
    digits = ''.join(f'{~value & 0xFF:02X}' for value in bitmap(sys.argv[1], 32))
    print(f'STICKY_APP_ICON("{digits}");')


if __name__ == '__main__':
    main()
