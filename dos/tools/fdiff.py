"""Compare the code of out/RIFCHAT.DLL with the released DLL, function by function.

    python3 tools/fdiff.py [-v]     names the functions that differ; -v prints the instructions

Our addresses come from the link map, the released ones from the "Original address" lines of SRC/.
Immediate values in the activation check are never printed.
"""
import difflib, re, sys
from pathlib import Path
HERE = Path(__file__).resolve().parents[1]
sys.path[:0] = [str(HERE), str(HERE / 'tools')]
from nedis import listing
PRIVATE = {'codidx', 'chkreg'}


def source_functions():
    text = (HERE / 'SRC/RIFCHAT.C').read_text('latin1')
    return [(m[2], int(m[1], 16)) for m in re.finditer(
        r'Original address: 0002:([0-9A-F]{4})\.\n \*/\n[\w *]+?\n(\w+)\(', text)]


def main():
    verbose = '-v' in sys.argv
    ref = {a: (n, t, x) for a, n, t, x in listing(HERE / 'ref/RIFCHAT.DLL', 2)}
    our = {a: (n, t, x) for a, n, t, x in listing(HERE / 'out/RIFCHAT.DLL', 2)}
    pubs = {}
    for m in re.finditer(r'^ 0002:([0-9A-F]{4})\s+(?:idle\s+)?_(\w+)\s*$', (HERE / 'out/RIFCHAT.MAP').read_text('latin1'), re.M):
        pubs[m[2].lower()] = int(m[1], 16)
    rows = source_functions(); bad = 0
    ends = [a for _, a in rows[1:]] + [max(ref) + 1]
    ours = [pubs[n.lower()] for n, _ in rows]
    oends = ours[1:] + [max(our) + 1]
    where = {a: n for n, a in rows}; owhere = {a: n for (n, _), a in zip(rows, ours)}

    def text(code, lo, hi, names):
        out = []
        for a in sorted(k for k in code if lo <= k < hi):
            n, t, x = code[a]
            def label(m):
                v = int(m[2], 16)
                return m[1] + (names.get(v) or (f'+{v - lo:x}' if lo <= v < hi else m[2]))
            t = re.sub(r'^((?:j\w+|call|loop|dw) )0x([0-9a-f]+)$', label, t)
            x = re.sub(r'S2:([0-9A-F]+)', lambda m: names.get(int(m[1], 16), m[0]), x)
            out.append((a, t, x))
        return out

    for (name, lo), hi, olo, ohi in zip(rows, ends, ours, oends):
        r, o = text(ref, lo, hi, where), text(our, olo, ohi, owhere)
        strip = lambda rows: [re.sub(r'^(j\w+) \+.*', r'\1', t) + x for _, t, x in rows]
        exact = [(t, x) for _, t, x in r] == [(t, x) for _, t, x in o]
        if exact: continue
        bad += 1
        print(f'{name}: {hi - lo} bytes released, {ohi - olo} ours')
        if verbose:
            for tag, i, j, k, l in difflib.SequenceMatcher(None, strip(r), strip(o), autojunk=False).get_opcodes():
                if tag == 'equal': continue
                for mark, side, p, q in (('-', r, i, j), ('+', o, k, l)):
                    for a, t, x in side[p:q]:
                        if name in PRIVATE: t = re.sub(r'0x[0-9a-f]+', 'K', t)
                        print(f'   {mark} {a:04x} {t}   {x}')
                print('   --')
    print(f'{len(rows) - bad} of {len(rows)} functions the same')
    return bad != 0


if __name__ == '__main__': sys.exit(main())
