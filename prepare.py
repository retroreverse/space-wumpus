"""Stage the inputs of the GWWSW.DLL (Space Wumpus 1.1, The Major BBS 6.x DOS) build in obj/ and ref/.

The sources come from SRC/.  Compiler options are those of the Major BBS 6.2 SDK's MAKDLL.CFG, link options those of
its link step.  The compiler is Borland C++ 3.0 (E:), the linker TLINK 5.1.
Every other input is a genuine vendor file that DOS reads from the build kit (K:, see dos.py).
"""
import subprocess, tempfile
from hashlib import sha256
from pathlib import Path

HERE = Path(__file__).resolve().parent
SRC, OBJ, OUT, REF = HERE / 'SRC', HERE / 'obj', HERE / 'out', HERE / 'ref'
ARCHIVE = Path.home().joinpath('Claude/ibw/bbs/software/MAJORBBS-WORLDGROUP/2 Modules/Games/Space Wumpus/'
               'Space Wumpus - GWWSW 1.1 DOS.zip')
DLL, MSGFILE = 'GWWSW.DLL', 'GWWSW.MSG'
SHA = '8ce6ab36312e60d2c4173fcd21c93e6df28869934a7089e30c853915ccf33958'
OBJECTS = ['GWWSW']
CFG = ['-2 -P-c -d -mh! -h -Tt', '-O -DTSC_C -DPHARLAP -K -c', '-O -Ob -Oe -Os -k- -Ol -Op',
       '-weas -wpin -wamb -wamp -wdef -wnod -w-pro', '-wstv -wuse -wcln -wsig -wucp -g255',
       r'-I.;K:\BBSV6\SRC;E:\INCLUDE;K:\RUN286\INC']
START = r'K:\RUN286\BC3\LIB\C0PHDLL'
LIBS = [r'K:\RUN286\BC3\LIB\PHAPI', r'K:\BBSV6\DLIB\GALIMP', r'K:\BBSV6\DLIB\GSBLIMP']


def member(name):
    """One file of the inner GWWSW.ZIP, straight from the release archive (read only).

    Both zips use PKZIP 1.x methods (shrunk, imploded), which Python cannot read; 7z can."""
    def extract(archive, wanted, to):
        subprocess.run(['7z', 'e', '-y', '-bso0', '-bsp0', f'-o{to}', str(archive), wanted], check=True)
        return Path(to) / wanted
    with tempfile.TemporaryDirectory() as d:
        return extract(extract(ARCHIVE, 'GWWSW.ZIP', d), name, d).read_bytes()


def put(name, lines):
    (OBJ / name).write_bytes(('\r\n'.join(lines) + '\r\n').encode('ascii'))


def main():
    """Fill ref/ and obj/: the original, sources in the DOS code page, the release's message file, batch files."""
    REF.mkdir(exist_ok=True)
    original = member(DLL)
    assert sha256(original).hexdigest() == SHA, 'not the DLL of 1994-10-31'
    (REF / DLL).write_bytes(original)
    (OBJ / MSGFILE).write_bytes(member(MSGFILE))         # BBSMSX makes the message numbers, GWWSW.H, of it
    for f in SRC.iterdir():
        (OBJ / f.name).write_bytes(f.read_text('utf-8').replace('\n', '\r\n').encode('cp437'))
    put('CC.CFG', CFG)
    put('BUILD.LNK', [START + ' +'] + [o + ' +' for o in OBJECTS[:-1]] + [
        OBJECTS[-1], DLL, 'GWWSW.MAP', ' '.join(LIBS) + ' /Twd /s /n', 'GWWSW.DEF'])
    put('RUN.BAT', ['@echo off', r'path k:\bc31\bin', r'k:\bbsv6\bbsmsx GWWSW > MSX.LOG'] +
        [rf'e:\bin\bcc +CC.CFG {o}.C > {o}.LOG' for o in OBJECTS] +
        ['tlink @BUILD.LNK > LINK.LOG', 'if errorlevel 1 goto done', 'echo ok > LINK.OK', ':done', 'exit'])
