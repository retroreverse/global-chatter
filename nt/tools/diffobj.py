"""Compare one compiled module with its place in ref/rifchat.DLL.

    python3 -I tools/diffobj.py MODULE [OBJDIR]

Every byte outside relocated fields must agree; a relocated field must hold the address that
follows from the module's own segment bases, or, for an external, one address per symbol.
"""
import difflib
import re
import struct
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tools'))
from omf import OMF             # noqa: E402

BASE = 0x400000
SLACK = 0      # extra reference bytes shown
REF = (ROOT / 'ref/rifchat.DLL').read_bytes()
MODULES = {     # module: code start, code end, data start, data end, bss start
    'RIFCHAT': (0x115c, 0x5904, 0x60c8, 0x63d4, 0x6548),
}


SHARED = {}
PRIVATE = 'codidx', 'chkreg'         # the activation check: its instructions are never printed


def ref(rva, size):
    off = rva - 0x1000 + 0x600 if rva < 0x6000 else rva - 0x6000 + 0x5600
    return REF[off:off + size]


def relocated():
    pe = struct.unpack_from('<I', REF, 0x3c)[0]
    nsec, opt = struct.unpack_from('<H', REF, pe + 6)[0], struct.unpack_from('<H', REF, pe + 20)[0]
    for i in range(nsec):
        s = pe + 24 + opt + 40 * i
        if REF[s:s + 6] == b'.reloc':
            vsize, _, size, raw = struct.unpack_from('<4I', REF, s + 8)
    out, p, end = set(), raw, raw + size
    while p + 8 <= end:
        page, n = struct.unpack_from('<2I', REF, p)
        if n < 8:
            break
        for (e,) in struct.iter_unpack('<H', REF[p + 8:p + n]):
            if e >> 12 == 3:
                out.add(page + (e & 0xfff))
        p += n
    return out


def listing(data, fields):
    """Disassembly with the relocated fields zeroed and branch targets left out."""
    data = bytearray(data)
    for f in fields:
        data[f:f + 4] = bytes(4)
    with tempfile.NamedTemporaryFile(suffix='.bin') as t:
        t.write(data)
        t.flush()
        text = subprocess.run(['objdump', '-D', '-b', 'binary', '-m', 'i386', '-M', 'intel', '-z',
                               '--no-show-raw-insn', t.name], capture_output=True, text=True).stdout
    rows = []
    for m in re.finditer(r'(?m)^\s*([0-9a-f]+):\t(.*?)\s*$', text):
        ins = re.sub(r'\s+', ' ', m[2])
        short = re.sub(r'^(j\w+|call) 0x[0-9a-f]+$', r'\1', ins)
        rows.append((int(m[1], 16), short, ins))
    return rows


def main():
    name = sys.argv[1]
    objdir = Path(sys.argv[2]) if len(sys.argv) > 2 and sys.argv[2][0] != '-' else ROOT / 'obj'
    quiet = '-q' in sys.argv
    obj = OMF(objdir / f'{name}.OBJ')
    code, codeend, data, dataend, bss = MODULES[name]
    rel = relocated()
    bases, sizes = {}, {}
    at = {'CODE': code, 'DATA': data, 'BSS': bss}
    segs = {}
    for i, s in enumerate(obj.segs[1:], 1):
        if s['size'] == 0:
            bases[i] = at.get(s['class'], 0)
            continue
        cls = s['class']
        if cls in ('INITDATA', 'EXITDATA'):     # tables of start-up routines: checked by the link
            bases[i] = 0
            continue
        if s['name'] in SHARED and name != SHARED[s['name']][0]:
            bases[i] = SHARED[s['name']][1]     # the linker kept another module's copy
            segs[i] = s
            continue
        pos = at[cls] if s.get('virtual') else (at[cls] + 3) & ~3
        bases[i] = pos
        at[cls] = pos + s['size']
        segs[i] = s
        print(f"{s['name']:<34} {cls:<5} {pos:x}..{pos + s['size']:x}")
    print(f'reference code ends {codeend:x}, data ends {dataend:x}')
    ext, bad = {}, 0
    for i, s in segs.items():
        if s['class'] == 'BSS':
            continue
        want = ref(bases[i], s['size'])
        fix = {f.off: f for f in obj.fix if f.seg == i}
        masked = {o + k for o in fix for k in range(4)}
        diff = [k for k in range(min(s['size'], len(want))) if k not in masked and s['data'][k] != want[k]]
        for off, f in sorted(fix.items()):
            here = int.from_bytes(s['data'][off:off + 4], 'little') + f.disp
            got = int.from_bytes(want[off:off + 4], 'little')
            got = (got + bases[i] + off + 4) & 0xffffffff if f.relative else got - BASE
            if f.target_method == 0:
                if (bases[f.target] + here) & 0xffffffff != got:
                    diff.append(off)
            else:
                sym = obj.ext[f.target]
                ext.setdefault(sym, {}).setdefault((got - here) & 0xffffffff, []).append(off)
        bad += len(diff)
        print(f"{s['name']}: {len(diff)} bytes or fields differ"
              + (f", first at {bases[i] + min(diff):x}" if diff else ''))
        if s['class'] == 'DATA' and diff and not quiet:
            a, b = bytes(s['data']), ref(data, dataend - data)
            for k in sorted(diff)[:3]:
                print(f'  ours {a[max(0, k - 24):k + 40]!r}\n  ref  {want[max(0, k - 24):k + 40]!r}')
    for sym, where in ext.items():
        if len(where) > 1 and "-m" in sys.argv:
            print('  symbol', sym, {hex(k): [hex(x + code) for x in v[:4]] for k, v in where.items()})
    if '-s' in sys.argv:
        for sym, where in sorted(ext.items(), key=lambda x: min(x[1])):
            print('  ', sym, *map(hex, where))
    if quiet or not bad:
        return
    # function by function text comparison of the first code segment
    i = next(k for k, s in segs.items() if s['class'] == 'CODE')
    ours = listing(segs[i]['data'], [f.off for f in obj.fix if f.seg == i])
    theirs = listing(ref(code, segs[i]['size'] + SLACK), [r - code for r in rel if code <= r < codeend - 3])
    # relative calls to externals have no .reloc entry: they are shown without a target anyway
    a, b = [x[1] for x in ours], [x[1] for x in theirs]
    names = {off + bases[i] - code: n for n, (g, off) in obj.pubs.items() if g == i}
    sm = difflib.SequenceMatcher(None, a, b, autojunk=False)
    limit = 400
    for tag, i1, i2, j1, j2 in sm.get_opcodes():
        if tag == 'equal':
            continue
        fn = max((o for o in names if i1 < len(ours) and o <= ours[i1][0]), default=None)
        print(f'--- {names.get(fn)}')
        if str(names.get(fn)).lstrip('_') in PRIVATE:
            print('      (differs; not printed)')
            continue
        for k in range(max(0, j1 - 2), j1):
            print(f'      {theirs[k][0] + code:5x}  {b[k]}')
        for k in range(i1, i2):
            print(f'  ours {ours[k][0] + code:5x}  {a[k]}')
        for k in range(j1, j2):
            print(f'  REF  {theirs[k][0] + code:5x}  {b[k]}')
        limit -= 1
        if limit == 0:
            print('...')
            break


if __name__ == '__main__':
    main()
