#!/usr/bin/env python3
"""Annotated listing of a Borland Win32 DLL: names the import thunks, strings and functions.

    dis.py DLL OUT.txt
"""
import re
import struct
import subprocess
import sys

path, outp = sys.argv[1:3]
d = open(path, 'rb').read()
pe = struct.unpack_from('<I', d, 0x3c)[0]
nsec = struct.unpack_from('<H', d, pe + 6)[0]
base = 0x400000
secs = []
for i in range(nsec):
    o = pe + 0xf8 + 40 * i
    vs, va, rs, ro = struct.unpack_from('<4I', d, o + 8)
    secs.append((d[o:o + 8].rstrip(b'\0').decode(), va, max(vs, rs), ro, rs))


def off(rva):
    for n, va, vs, ro, rs in secs:
        if va <= rva < va + rs:
            return ro + rva - va


def cstr(rva):
    o = off(rva)
    return d[o:d.index(b'\0', o)]


iat = {}
o = off(struct.unpack_from('<I', d, pe + 0x80)[0])
while struct.unpack_from('<I', d, o + 12)[0]:
    lk, _, _, nm, ft = struct.unpack_from('<5I', d, o)
    k = 0
    while True:
        v = struct.unpack_from('<I', d, off(ft) + 4 * k)[0]
        if not v:
            break
        iat[base + ft + 4 * k] = cstr(v + 2).decode()
        k += 1
    o += 20
code = next(s for s in secs if s[0] == 'CODE')
data = next(s for s in secs if s[0] == 'DATA')


def splits():
    """Objects are aligned on 4 bytes, so a function may follow a gap of zero bytes."""
    lo, blob = base + code[1], d[code[3]:code[3] + code[4]]
    cut = [lo]
    for m in re.finditer(rb'(?:\xc3|\xc2..)(\0{1,3})(?=\x55\x8b\xec|\x53|\x56|\x57|\x51|\xff\x25)', blob, re.S):
        if (m.end() + code[1]) % 4 == 0:
            cut += [lo + m.start(1), lo + m.end()]
    return cut + [lo + len(blob)]


cut = splits()
objects = cut[2::2]
lines = []
for lo, hi in zip(cut, cut[1:]):
    if hi - lo > 3:
        lines += subprocess.run(['objdump', '-d', '-M', 'intel', '--no-show-raw-insn', '-j', 'CODE',
                                 f'--start-address={lo}', f'--stop-address={hi}', path],
                                capture_output=True, text=True).stdout.splitlines()
ins = []
for l in lines:
    m = re.match(r'\s*([0-9a-f]+):\t(.*)', l)
    if m:
        ins.append((int(m[1], 16), re.sub(r'\s+', ' ', m[2]).strip()))
thunk = {}
for a, t in ins:
    m = re.match(r'jmp DWORD PTR ds:0x([0-9a-f]+)', t)
    if m and int(m[1], 16) in iat:
        thunk[a] = iat[int(m[1], 16)]
names = {o: 1 for o in objects}
for a, t in ins:
    m = re.match(r'call 0x([0-9a-f]+)', t)
    if m:
        names[int(m[1], 16)] = 1
rel = []
o = off(struct.unpack_from('<I', d, pe + 0xa0)[0])
while struct.unpack_from('<I', d, o + 4)[0]:
    pg, sz = struct.unpack_from('<2I', d, o)
    for k in range(8, sz, 2):
        w = struct.unpack_from('<H', d, o + k)[0]
        if w >> 12:
            rel.append(pg + (w & 4095))
    o += sz
    if off(0x13000) and o >= secs[-1][3] + secs[-1][4] - 8:
        break
relset = {base + r for r in rel}
cs, ce = base + code[1], base + code[1] + code[2]
ds, de = base + data[1], base + data[1] + data[4]
for r in rel:
    v = struct.unpack_from('<I', d, off(r))[0]
    if cs <= v < ce and r >= data[1]:
        names[v] = 1
prev = None
for a, t in ins:
    if t == 'push ebp' and (prev is None or prev in ('ret', 'nop', 'leave') or prev.startswith(('jmp', 'ret'))):
        names[a] = 1
    prev = t


def show(v):
    if v in thunk:
        return thunk[v]
    if v in iat:
        return '&' + iat[v]
    if ds <= v < de:
        o = off(v - base)
        e = d.find(b'\0', o)
        s = d[o:e]
        if e > o and all(c in (9, 10, 13, 27) or 32 <= c < 127 for c in s) and len(s) > 0:
            return repr(s.decode())
    return None


with open(outp, 'w') as f:
    for a, t in ins:
        if a in thunk:
            continue
        if a in names:
            f.write(f'\n==== F_{a - base:05x}{" OBJECT" if a in objects else ""}\n')
        t = re.sub(r'(DWORD) PTR ', '', t).replace('BYTE PTR ', 'b').replace('WORD PTR ', 'w').replace('ds:0x', '0x')
        def rep(m):
            v = int(m[1], 16)
            s = show(v)
            if s:
                return f'{s}' if v in thunk or v in iat else f'{v - base:x}:{s}'
            if ds <= v < base + 0xf000:
                return f'D_{v - base:x}'
            if cs <= v < ce:
                if t.startswith('call') or v in names:
                    return f'F_{v - base:05x}'
                return f'{v - base:x}'
            return m[0]
        t = re.sub(r'0x(4[0-9a-f]{5})\b', rep, t)
        f.write(f'{a - base:x} {t}\n')
print(len([n for n in names if n not in thunk]), 'functions')
