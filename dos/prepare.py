"""Read the released RIFCHAT files from the archive, and make the header of message numbers."""
import hashlib, io, re, sys, zipfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
REF = HERE / 'ref'
ARCHIVE = Path.home().joinpath('Claude/ibw/bbs/software/MAJORBBS-WORLDGROUP/2 Modules/'
               'Chat & Teleconference/Global Chatter/Global Chatter - RIFCHAT 2.90 DOS.zip')
ARCHIVE_SHA = '22066b17c1792cdb8957a7037d21ab53c291033f6623f0fe8639cb0a5120bbd8'
DLL_SHA = '82455b2f2418d934477fc9d4f29bfc253884462a212b0887d79d97f6f603bb49'


def released():
    """The files of the CHAT.ZIP inside the archive, which is only read."""
    raw = ARCHIVE.read_bytes()
    if hashlib.sha256(raw).hexdigest() != ARCHIVE_SHA: sys.exit(f'{ARCHIVE.name} has another hash')
    with zipfile.ZipFile(io.BytesIO(raw)) as outer, zipfile.ZipFile(io.BytesIO(outer.read('CHAT.ZIP'))) as z:
        files = {n: z.read(n) for n in z.namelist()}
    if hashlib.sha256(files['RIFCHAT.DLL']).hexdigest() != DLL_SHA: sys.exit('RIFCHAT.DLL has another hash')
    return files


def extract():
    REF.mkdir()
    for name, data in released().items(): (REF / Path(name).name).write_bytes(data)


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
