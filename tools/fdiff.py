"""Instruction differences between the original's code and the built one's; jump targets are left out.

    fdiff.py [ORIGINAL.DLL [BUILT.DLL]]

Do not publish its output for 01f0-057e, the activation routine; masked.py lists that one without its constants."""
import difflib, re, sys
from pathlib import Path
sys.dont_write_bytecode = True
HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import nedis


def lines(dll):
    out = []
    for a, n, t, note in nedis.listing(dll, 2):
        t = re.sub(r'^(j\w+|dw|call) 0x[0-9a-f]+$', r'\1', t)
        out.append((a, t + (' ; ' + re.sub(r'S2:.*', 'S2', note) if note else '')))
    return out


p = HERE.parent
a = lines(sys.argv[1] if len(sys.argv) > 1 else p / 'ref' / 'GWWSW.DLL')
b = lines(sys.argv[2] if len(sys.argv) > 2 else p / 'out' / 'GWWSW.DLL')
print(len(a), len(b), 'instructions')
for op, i, j, k, l in difflib.SequenceMatcher(None, [x[1] for x in a], [x[1] for x in b], autojunk=False).get_opcodes():
    if op == 'equal': continue
    at = a[min(i, len(a) - 1)][0]
    print(f'--- {op} {at:04x} / {b[min(k, len(b) - 1)][0]:04x}')
    for x in a[i:j]: print(f'  - {x[0]:04x} {x[1]}')
    for x in b[k:l]: print(f'  + {x[0]:04x} {x[1]}')
