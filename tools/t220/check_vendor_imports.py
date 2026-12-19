#!/usr/bin/env python3
"""Check a (CRC-patched) vmlinux against every kernel symbol the stock
T220XXSAEYE4 vendor modules import.  vendor_module_imports.json was read
from the __versions sections of /vendor/lib/modules/*.ko in the AP image,
minus the 42 symbols the modules export to each other.

  check_vendor_imports.py <vmlinux> <vendor_module_imports.json>
"""
import json, os, struct, sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 't227u'))
from apply_vendor_crc_overrides import table

vm, js = sys.argv[1], sys.argv[2]
data = open(vm, 'rb').read()
crcs = {}
for name, off in table(vm, data):
    crcs.setdefault(name, struct.unpack_from('<I', data, off)[0])
want = json.load(open(js))
missing = [n for n in want if n not in crcs]
bad = [n for n in want if n in crcs and crcs[n] != int(want[n], 16)]
for n in missing:
    print('  MISSING', n)
for n in bad:
    print(f'  CRC {n}: kernel {crcs[n]:#010x}, module wants {want[n]}')
print(f'{len(want)} imports: {len(missing)} missing, {len(bad)} CRC mismatches')
sys.exit(1 if missing or bad else 0)
