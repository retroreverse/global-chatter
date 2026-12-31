"""Build RIFCHAT.DLL (Rifster's Global Teleconference 2.90, DOS) from SRC/, headless.

    python3 build.py        clean rebuild and comparison; exit 0 only if the DLL is identical

obj/, out/ and ref/ are deleted first.  Borland C++ 4.52 BCC and TLINK 7.00 run under
dosbox-staging; out/RIFCHAT.DLL is exactly what TLINK wrote.
"""
import hashlib, os, re, shutil, subprocess, sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import prepare

SRC, OBJ, OUT, REF = HERE.parent / 'src', HERE / 'obj', HERE / 'out', HERE / 'ref'
KIT = Path(os.environ.get('RETRO_WORKSPACE', '.')) / 'research/wg200-patches'
MOUNTS = {
    'b': KIT / 'toolchain/BC45',        # Borland C++ 4.52: BCC, TLINK 7.00
    'p': KIT / 'toolchain/PHAR312',     # Phar Lap 286|DOS-Extender SDK 3.12
    's': KIT / 'work/base200/src',      # Worldgroup 2.00 SDK headers, MAKDLL.CFG
    'l': KIT / 'toolchain/WG20DLIB',    # Worldgroup 2.00 SDK import libraries
    'w': OBJ,
}
TOOLS = {   # SHA-256
    ('b', 'BIN/BCC.EXE'): 'd9ac724e30c19492ed71ee8edb99cbfc9ecfed934b8d13df0da4fbc89fc163a7',
    ('b', 'BIN/TLINK.EXE'): '9e6a56c81c8fd8b25dca93802f9cdb170c415b7379ba022beb666b47259eeddb',
    ('p', 'BC3/LIB/C0PHDLL.OBJ'): '6a22aed8ab9307d0263e6b9bcf8e42afc1505c6c0e9d7c04192f6e5bf95c4141',
    ('p', 'BC3/LIB/PHAPI.LIB'): '9a3858381611d55bbdcafa8e3fdb797a759badfca3e0e367dc41cfa618c0ff1c',
    ('l', 'GALIMP.LIB'): 'ca6ef38bf659f1ded02dc8be45d378a2cd426003a7dc60408b9d408dc16c0375',
    ('l', 'GSBLIMP.LIB'): 'dfaffac657aa31836d763fa40a0204298d56767037f955be2a6267eb1e705fe8',
    ('s', 'makdll.cfg'): '327bb08fcbd62cc66f96cbe5fdafe3c5b190c0431fdb0306538b2cb8f733ca3b',
}


def digest(path): return hashlib.sha256(path.read_bytes()).hexdigest()


def put(name, lines): (OBJ / name).write_text('\r\n'.join(lines) + '\r\n', newline='')


def check_inputs():
    """The tools are the expected ones; SRC/ has no assembler and no data written as raw bytes."""
    for (drive, name), sha in TOOLS.items():
        if digest(MOUNTS[drive] / name) != sha: sys.exit(f'{name} is another version')
    for p in SRC.iterdir():
        t = p.read_text('latin1')
        if re.search(r'\b(asm|_asm|__asm|__emit__)\b|#\s*pragma', t): sys.exit(f'{p.name}: assembler or pragma')
        if re.search(r'(\\x[0-9a-fA-F]{2}){2}|(0x[0-9a-fA-F]+[uUlL]*\s*,\s*){2}0x', t): sys.exit(f'{p.name}: raw bytes')


def main():
    check_inputs()
    for d in (OBJ, OUT, REF): shutil.rmtree(d, ignore_errors=True)
    OBJ.mkdir(); OUT.mkdir(); prepare.extract()
    shutil.copyfile(HERE / 'SRC/RIFCHAT.DEF', OBJ / 'RIFCHAT.DEF')
    for p in SRC.iterdir(): shutil.copyfile(p, OBJ / p.name)
    (OBJ / 'RIFCHATM.H').write_bytes(prepare.message_header((REF / 'RIFCHAT.MSG').read_bytes()))
    # The SDK's own options; only its -n directory is replaced and its -g1 limit on warnings lifted.
    cfg = (MOUNTS['s'] / 'makdll.cfg').read_text('latin1').replace('\x1a', ' ').split()
    put('COMPILE.CFG', [t for t in cfg if not t.startswith(('-n', '-I'))]
        + [r'-IW:\;S:\;B:\INCLUDE;P:\INC', '-g0'])
    put('TURBOC.CFG', []); put('TLINK.CFG', [])
    put('BUILD.LNK', [r'P:\BC3\LIB\C0PHDLL +', 'RIFCHAT', 'RIFCHAT', 'RIFCHAT /m',
                      r'P:\BC3\LIB\PHAPI L:\GALIMP L:\GSBLIMP /Twd /s /n', 'RIFCHAT'])
    put('RUN.BAT', ['@echo off', r'set PATH=B:\BIN', 'BCC @COMPILE.CFG RIFCHAT.C > RIFCHAT.LOG',
                    'TLINK @BUILD.LNK > LINK.LOG', 'if errorlevel 1 goto end', 'echo ok > LINK.OK', ':end'])

    env = dict(os.environ, SDL_VIDEODRIVER='dummy', SDL_AUDIODRIVER='dummy')
    args = ['timeout', '900', 'dosbox-staging', '--noprimaryconf', '--nolocalconf']
    for s in ('output=surface', 'nosound=true', 'cpu_cycles=max', 'memsize=32'): args += ['-set', s]
    for d, p in MOUNTS.items(): args += ['-c', f'mount {d} {p}' + (' -ro' if d != 'w' else '')]
    args += ['-c', 'w:', '-c', 'call RUN.BAT', '-c', 'exit']
    with (OBJ / 'dosbox.log').open('w') as f:
        rc = subprocess.run(args, env=env, stdout=f, stderr=subprocess.STDOUT).returncode
    for n in ('RIFCHAT', 'LINK'):
        log = OBJ / (n + '.LOG')
        text = log.read_text('cp437').splitlines() if log.exists() else ['Error: not run']
        bad = [l for l in text if l.startswith(('Error', 'Fatal', 'Undefined'))]
        print(f'{n}: {len(bad)} errors, {sum(l.startswith("Warning") for l in text)} warnings')
        if bad: print('\n'.join(text[:40])); return 1
    if rc or not (OBJ / 'LINK.OK').exists(): print(f'dosbox exit {rc}, link failed'); return 1
    for n in ('RIFCHAT.DLL', 'RIFCHAT.MAP'): shutil.move(OBJ / n, OUT / n)
    return subprocess.run([sys.executable, str(HERE / 'compare.py')]).returncode


if __name__ == '__main__': sys.exit(main())
