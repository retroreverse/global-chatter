# Global Chatter 2.90 (RIFCHAT) for DOS and Worldgroup NT: byte-identical rebuilds

Status: **both complete**. `cmp -s` exits 0 for each DLL against a fresh extraction from its archive.
Nothing is committed to git. Neither DLL was run on a BBS; the claim is identity with the released files.

## Targets

| | DOS | NT |
|---|---|---|
| Archive | `Global Chatter - RIFCHAT 2.90 DOS.zip` | `Global Chatter - RIFCHAT 2.90 NT.zip` |
| Archive SHA-256 | `22066b17c1792cdb8957a7037d21ab53c291033f6623f0fe8639cb0a5120bbd8` | `0aad590be6bfda593290aabe8bcbe67f1292557e6abc0af1def8537db3f26d01` |
| Inside it | `CHAT.ZIP` | `CHAT.Z` (InstallShield 3) |
| File | `RIFCHAT.DLL`, NE, 34,965 bytes | `rifchat.DLL`, PE32, 28,672 bytes |
| SHA-256 | `82455b2f2418d934477fc9d4f29bfc253884462a212b0887d79d97f6f603bb49` | `a8c3c78ae771a9493428f18e07ff24b90390e739a0dc64e892b7662e545f8734` |
| Date | 1997-12-05 19:56, from the ZIP entry | 1997-12-05 19:54:40, from the PE header |
| Rebuilt file | `dos/out/RIFCHAT.DLL` | `nt/out/rifchat.DLL` |

The archives are only read; their hashes are checked at every build.

**Why RIFCHAT and not CHRCHAT 2.72.** `RIFCHAT.MDF` names Rifster Enterprises as developer and says
`Replaces: CHRCHAT`; the older `CHRCHAT.MDF` names Cheersoft. RIFCHAT is the vendor's own successor of the
same product, so 2.72 was not rebuilt. No released file used here contains the text "Elwynor".

## Build

    cd dos && python3 -I build.py      # needs dosbox-staging
    cd nt  && python3 -I build.py      # needs Wine; `quick` keeps .wine and ref, `try` only compiles

Each deletes `obj/`, `out/`, `ref/` (and `.wine/` on NT), extracts the archive, builds, and ends with
`compare.py`, whose exit status is that of `cmp -s`. The linker's output is not touched afterwards.
The builds stop if a tool or library has another SHA-256, or if the source has assembler or raw hex bytes.

| | DOS | NT |
|---|---|---|
| Compiler | Borland C++ 4.52 `BCC`, options of the SDK's `makdll.cfg` | Borland C++ 5.0 `BCC32 -c -w- -3 -a4 -WM -D_RTLDLL -DGCWINNT -d -K -k-` |
| Linker | TLINK 7.00 `/Twd /s /n /m` | `TLINK32 -Tpd -ap -c -m -V3.10` |
| SDK | Worldgroup 2.00, Phar Lap 286 SDK 3.12 | Worldgroup 3.12 headers (`nt/vendor/inc`) |
| Link | `C0PHDLL` (BC3), `RIFCHAT`; `PHAPI`, `GALIMP`, `GSBLIMP` | `C0D32`, `RIFCHAT`; `CW32MTI`, `IMPORT32`, `wgserver`, `galgsbl` |
| From | `research/wg200-patches` | `research/nt-gsbl/toolchain/BC5`, `research/elwynor-rebuilds/ezeglobs/build/nt-sdk` |

`research/elwynor-rebuilds` is only where the generic SDK import libraries and `libfaketime.so.1` are kept;
no Elwynor source is used. libfaketime gives TLINK32 the PE timestamp. `WINEPREFIX` is `nt/.wine`, with
`WINEDLLOVERRIDES=winemenubuilder.exe=d`; `wineserver -k` runs only with that prefix.

## Verification (2026-12-23)

Two clean rebuilds of each edition in a row: `cmp -s` exit 0 every time.

| DOS segment | Bytes | Differing | Relocations |
|---|---:|---:|---:|
| header and NE tables | 512 | 0 | |
| 1 code | 424 | 0 | 12/12 equal |
| 2 code | 20,067 | 0 | 1371/1371 equal |
| 3 data | 1,657 | 0 | 6/6 equal |
| 4 data | 149 | 0 | 0 |
| 5 data | 0 | 0 | 0 |

| NT section | Raw size | Differing |
|---|---:|---:|
| headers | 0x600 | 0 |
| CODE | 0x5000 | 0 |
| DATA | 0x600 | 0 |
| .idata | 0x800 | 0 |
| .edata | 0x200 | 0 |
| .reloc | 0xA00 | 0 |

`dos/tools/fdiff.py`: 45 of 45 functions the same. `nt/tools/diffobj.py RIFCHAT`: 0 bytes or fields differ.
Neither prints instructions of the activation check.

BCC warns that `genrdn` has no declaration, and TLINK gives one warning (DOSSEG ignored). Both are expected.

## Source

`dos/SRC/RIFCHAT.C` and `nt/src/RIFCHAT.C` hold the whole module, 45 functions each, with the original address
of every function. Strings, imports and exports come from the binaries, message names from `RIFCHAT.MSG`.
Other names and the comments are ours. `RIFCHATM.H` (message numbers) is written into `obj/` by the build.

**Private:** `LICENSE.H` holds the constants of the activation check. Do not publish or print it. Do not publish
`ref/`, `obj/` or `out/` either.

## What to know before changing anything

- NT is compiled without optimisation, so its code shows the source structure. That structure was carried back
  to DOS. Two places in `command()` and one in `findact()` had to keep another form there: the swap help and the
  in-chat "channel not set" reply (their order decides which copy of a shared tail BCC keeps), and
  `&actions[nactions-1]` instead of `actions+nactions-1`.
- `codidx()` is also written differently: DOS uses `long` arithmetic, NT `UINT` and `SHORT`.
- DOS: `opnbtv()` gets a third argument, which the SDK's prototype rejects, so the prototype is renamed around
  the include. `codchr[]` is declared again after `codidx()`; without that the segment loads differ.
- `first=nwords` in `dirmsg()` is a dead store. It emits no code on NT but changes register use.
- `if (nearby == 0) {}` in `command()` is an empty test that the original has too.
- `DEMOUID` is ten control characters (`\1`), the user-id of the demo record. It is a string constant of the
  module, not disguised code.
- The structs differ: `gcrec` is 312 bytes on DOS and 316 on NT, `chanusr` 182 and 184, `action` 15 and 20.
