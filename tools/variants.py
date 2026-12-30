"""Try other forms of a statement: compiles and links every variant in one DOSBox run, and counts differences.

    from variants import run;  run([(label, [(old, new), ...]), ...], LOW, HIGH)
LOW..HIGH is the range of the original's code segment to look at (instructions, jump targets left out)."""
import difflib, re, shutil, sys
from pathlib import Path
sys.dont_write_bytecode = True
HERE = Path(__file__).resolve().parent
sys.path[:0] = [str(HERE.parent), str(HERE)]
import dos, prepare, nedis


def norm(dll, seg=2):
    out = []
    for a, n, t, note in nedis.listing(dll, seg):
        t = re.sub(r'^(j\w+|dw|call) 0x[0-9a-f]+$', r'\1', t)
        out.append((a, t + (' ; ' + re.sub(r'S2:.*', 'S2', note) if note else '')))
    return out


def run(variants, low, high, show=False, flags=None):
    work = HERE.parent / 'obj' / 'try'
    shutil.rmtree(work, ignore_errors=True); work.mkdir(parents=True)
    for f in ('GWWSW.H', 'WUMPUS.H', 'LICENSE.H', 'GWWSW.DEF'): shutil.copyfile(prepare.OBJ / f, work / f)
    (work / 'CC.CFG').write_text('\n'.join(prepare.CFG) + '\n')
    base = (prepare.SRC / 'GWWSW.C').read_text('utf-8')
    bat = ['@echo off', r'path k:\bc31\bin']
    for i, (label, reps) in enumerate(variants):
        s = base
        for old, new in reps:
            assert s.count(old) == 1, (label, s.count(old), old)
            s = s.replace(old, new)
        (work / f'V{i}.C').write_bytes(s.replace('\n', '\r\n').encode('cp437'))
        (work / f'V{i}.LNK').write_text('\r\n'.join([prepare.START + ' +', f'V{i}', f'V{i}.DLL', f'V{i}.MAP',
                                        ' '.join(prepare.LIBS) + ' /Twd /s /n', 'GWWSW.DEF']) + '\r\n')
        bat += [rf'e:\bin\bcc +CC.CFG {flags[i] if flags else ""} V{i}.C > V{i}.LOG', f'tlink @V{i}.LNK > V{i}.LNL']
    (work / 'RUN.BAT').write_text('\r\n'.join(bat + ['exit']) + '\r\n')
    dos.run(work, 'RUN.BAT')
    a = norm(prepare.REF / prepare.DLL)
    for i, (label, _) in enumerate(variants):
        dll = work / f'V{i}.DLL'
        if not dll.exists():
            print(label, 'FAILED', [l for l in (work / f'V{i}.LOG').read_text('latin1').splitlines() if 'Error' in l][:3]); continue
        b = norm(dll); near = total = 0
        for op, p, q, k, l in difflib.SequenceMatcher(None, [x[1] for x in a], [x[1] for x in b], autojunk=False).get_opcodes():
            if op == 'equal': continue
            n = max(q - p, l - k); total += n
            if low <= a[min(p, len(a) - 1)][0] < high:
                near += n
                if show:
                    for x in a[p:q]: print(f'  - {x[0]:04x} {x[1]}')
                    for x in b[k:l]: print(f'  + {x[0]:04x} {x[1]}')
        print(f'{near:4} here {total:4} in all  {label}')
