"""Read the released RIFCHAT files from the archive, and make the header of message numbers.

CHAT.Z inside the archive is an InstallShield 3 file; is3x.py of research/nt-gsbl unpacks it.
"""
import os
import hashlib, io, re, subprocess, sys, tempfile, zipfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
REF = HERE / 'ref'
IS3X = Path(os.environ.get('RETRO_WORKSPACE', '.')) / 'research/nt-gsbl/tools/is3/is3x.py'
ARCHIVE = Path.home().joinpath('Claude/ibw/bbs/software/MAJORBBS-WORLDGROUP/2 Modules/'
               'Chat & Teleconference/Global Chatter/Global Chatter - RIFCHAT 2.90 NT.zip')
ARCHIVE_SHA = '0aad590be6bfda593290aabe8bcbe67f1292557e6abc0af1def8537db3f26d01'
DLL_SHA = 'a8c3c78ae771a9493428f18e07ff24b90390e739a0dc64e892b7662e545f8734'
FILES = 'rifchat.DLL', 'RIFCHAT.MSG', 'RIFCHAT.MDF', 'RIFCHAT.RLN', 'RIFCHAT.DOC', 'RIFCHAT.VIR'


def released(names=FILES):
    """Files of the CHAT.Z inside the archive, which is only read."""
    raw = ARCHIVE.read_bytes()
    if hashlib.sha256(raw).hexdigest() != ARCHIVE_SHA: sys.exit(f'{ARCHIVE.name} has another hash')
    out = {}
    with tempfile.TemporaryDirectory(prefix='rifchat-') as d, zipfile.ZipFile(io.BytesIO(raw)) as z:
        d = Path(d); (d / 'CHAT.Z').write_bytes(z.read('CHAT.Z'))
        for n in names:
            subprocess.run([sys.executable, '-I', str(IS3X), str(d / 'CHAT.Z'), n, str(d / n)],
                           check=True, stdout=subprocess.DEVNULL)
            out[n] = (d / n).read_bytes()
    if hashlib.sha256(out['rifchat.DLL']).hexdigest() != DLL_SHA: sys.exit('rifchat.DLL has another hash')
    return out


def extract():
    REF.mkdir()
    for name, data in released().items(): (REF / name).write_bytes(data)


def names(msg):
    """The options and messages of a .MSG file, in order: every NAME {text}; ~} is a brace in the text."""
    text, out, pos = msg.decode('latin1'), [], 0
    while (start := text.find('{', pos)) >= 0:
        end = text.index('}', start)
        while text[end - 1] == '~': end = text.index('}', end + 1)
        name = re.search(r'(?m)^([A-Z][A-Z0-9]*)[ \t]*$', text[pos:start])
        if name and name[1] != 'LANGUAGE': out.append(name[1])
        pos = end + 1
    return out


def message_header(msg):
    rows = [f'#define {n:<10} {i}' for i, n in enumerate(names(msg))]
    return '\r\n'.join(['/* RIFCHATM.H - message numbers; written by prepare.py from RIFCHAT.MSG */'] + rows + ['']).encode()
