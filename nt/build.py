"""Build rifchat.DLL (Rifster's Global Teleconference 2.90 for Worldgroup NT) from src/.

    python3 -I build.py            clean rebuild and comparison with the released DLL
    python3 -I build.py quick      the same, but keep the Wine prefix
    python3 -I build.py try ...    only compile, into obj/, with extra compiler options

Borland C++ 5.0 (BCC32, TLINK32) under Wine, in a private prefix of this folder.  Both run under
libfaketime: the compiler for __DATE__, TLINK32 for the date it writes in the PE header.
"""
import datetime
import hashlib
import os
import re
import shutil
import subprocess
import sys
import time
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import prepare  # noqa: E402

ROOT = Path(__file__).resolve().parent
SRC, OBJ, OUT = ROOT.parent / 'src', ROOT / 'obj', ROOT / 'out'
INC = ROOT / 'vendor/inc'              # Worldgroup 3.12 headers, as Galacticomm issued them
PREFIX = ROOT / '.wine'
DEDOS = Path(os.environ.get('RETRO_WORKSPACE', '.'))
BC = DEDOS / 'research/nt-gsbl/toolchain/BC5'
SDK = DEDOS / 'research/elwynor-rebuilds/ezeglobs/build/nt-sdk'
FAKETIME = DEDOS / 'research/elwynor-rebuilds/ezedmpst/classic/EZEDMPST/libfaketime.so.1'
TOOLS = {   # Borland C++ 5.0, files of 8 August 1996
    'BIN/BCC32.EXE': '34a8deaee43b94d2c2ef7919f59fb1161d64b8d9d36309f0f9bf9135b9c97370',
    'BIN/TLINK32.EXE': '03d8266d0440887f3e5051d41f0a0153813cf73a308ae196e7b98ec035bf5a42',
    'LIB/C0D32.OBJ': '3626425f2b6d1b1aade696f555d6657e91bac6e3437992b748e29920e6f057d5',
    'LIB/CW32MTI.LIB': '11b4d505c65a933bb19cf6596462419be61cf96f8db04c925c15d05f1cadf972',
    'LIB/IMPORT32.LIB': '56cae9cce5fb49f6ba2b4fb24e0a2f9f14614118d715c5e09dd5410e33c09546',
}
LIBS = {    # import libraries of the server and its communications library
    'wgserver.lib': '8b69ca2630fc128733bb2b12ec979cd03e66fcb0b0c728e059708e546dd4de6a',
    'galgsbl.lib': 'f66af0311b9b16c13344af49ef0e33b987a597082d7912ccc25f504bd5816996',
}
REF = ROOT / 'ref/rifchat.DLL'
LINKED = datetime.datetime(1997, 12, 5, 19, 54, 40)     # the time in the PE header of the reference

FLAGS = '-c -w- -3 -a4 -WM -D_RTLDLL -DGCWINNT -d -K -k-'.split()


def win(path):
    return 'Z:' + str(path).replace('/', '\\')


def environment():
    return dict(os.environ, DISPLAY='', WINEDEBUG='-all', WINEPREFIX=str(PREFIX),
                WINEDLLOVERRIDES='winemenubuilder.exe=d', TZ='UTC')


def december():
    return dict(environment(), LD_PRELOAD=str(FAKETIME), FAKETIME=LINKED.strftime('%Y-%m-%d %H:%M:%S'),
                FAKETIME_DONT_FAKE_MONOTONIC='1')


def run(command, log, env):
    with log.open('wb') as out:     # a file: Wine's services would keep a pipe open for good
        done = subprocess.run([str(c) for c in command], cwd=ROOT, env=env, stdin=subprocess.DEVNULL,
                              stdout=out, stderr=subprocess.STDOUT, timeout=300)
    text = log.read_bytes().decode('latin1')
    if done.returncode or re.search(r'^\s*(Error|Fatal)', text, re.M):
        raise SystemExit(f'{log.name}: exit {done.returncode}\n{text[-3000:]}')


def server(env, option):
    """wineserver of WINEPREFIX, which is this folder's: -p keeps it running, -k ends it."""
    assert env['WINEPREFIX'] == str(PREFIX)
    if option == '-k':
        subprocess.run(['wineserver', '-k'], env=env, stderr=subprocess.DEVNULL)
        subprocess.run(['wineserver', '-w'], env=env, stderr=subprocess.DEVNULL, timeout=60)
        return
    subprocess.Popen(['wineserver', option], env=env, stdin=subprocess.DEVNULL, stdout=subprocess.DEVNULL,
                     stderr=subprocess.DEVNULL, start_new_session=True)
    time.sleep(1)


def check_inputs():
    """The toolchain is the expected one; src/ has no assembler and no data written as raw bytes."""
    for name, digest in TOOLS.items():
        assert hashlib.sha256((BC / name).read_bytes()).hexdigest() == digest, name
    for name, digest in LIBS.items():
        assert hashlib.sha256((SDK / name).read_bytes()).hexdigest() == digest, name
    listed = dict(reversed(line.split()) for line in (ROOT / 'vendor/SHA256SUMS').read_text().splitlines())
    assert sorted(listed) == sorted(path.name for path in INC.iterdir()), 'vendor/inc'
    for name, digest in listed.items():
        assert hashlib.sha256((INC / name).read_bytes()).hexdigest() == digest, name
    for path in sorted(SRC.iterdir()):
        text = path.read_text('latin1')
        assert not re.search(r'\b(asm|__asm|_asm|__emit__)\b', text), f'{path.name}: assembler'
        assert not re.search(r'(\\x[0-9a-fA-F]{2}){3}', text), f'{path.name}: raw bytes in a string'
        assert not re.search(r'\b(0x[0-9a-fA-F]+[uUlL]*\s*,\s*){2}0x', text), \
            f'{path.name}: raw bytes in a table'


def compile_unit(extra=()):
    run(['wine', BC / 'BIN/BCC32.EXE', *FLAGS, *extra, '-I' + win(SRC), '-I' + win(OBJ),
         '-I' + win(INC), '-I' + win(BC / 'INCLUDE'),
         '-o' + win(OBJ / 'RIFCHAT.OBJ'), win(SRC / 'RIFCHAT.C')], OBJ / 'RIFCHAT.LOG', december())


def link():
    objects = [BC / 'LIB/C0D32.OBJ', OBJ / 'RIFCHAT.OBJ']
    # The order of the libraries decides the order of the imports.
    libraries = [BC / 'LIB/CW32MTI.LIB', BC / 'LIB/IMPORT32.LIB', SDK / 'wgserver.lib', SDK / 'galgsbl.lib']
    response = OUT / 'LINK.RSP'
    response.write_text(' '.join(['-Tpd -ap -c -m -V3.10', *map(win, objects)])
                        + f",{win(OUT / 'rifchat.DLL')},{win(OUT / 'RIFCHAT.MAP')},"
                        + ' '.join(map(win, libraries)) + '\n')
    run(['wine', BC / 'BIN/TLINK32.EXE', '@' + win(response)], OUT / 'LINK.LOG', december())


def main():
    mode = sys.argv[1] if len(sys.argv) > 1 else ''
    check_inputs()
    server(environment(), '-k')
    for folder in (OBJ, OUT) if mode else (OBJ, OUT, PREFIX, ROOT / 'ref'):
        shutil.rmtree(folder, ignore_errors=True)
        if folder.name != 'ref':
            folder.mkdir()
    if not REF.exists():
        prepare.extract()
    (OBJ / 'RIFCHATM.H').write_bytes(prepare.message_header((ROOT / 'ref/RIFCHAT.MSG').read_bytes()))
    if not (PREFIX / 'system.reg').exists():
        PREFIX.mkdir(exist_ok=True)
        run(['wineboot', '-u'], OUT / 'WINEBOOT.LOG', environment())
        server(environment(), '-k')
    server(december(), '-p')
    try:
        compile_unit(sys.argv[2:])
        if mode == 'try':
            return 0
        link()
    finally:
        server(december(), '-k')
    return subprocess.run([sys.executable, str(ROOT / 'compare.py')]).returncode


if __name__ == '__main__':
    sys.exit(main())
