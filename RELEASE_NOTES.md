# Release Notes — The Islands of Dawn v1.0 — Worldgroup 3.x NT Port (`CPTDAWN.DLL`)

## What's Fixed / New in This Release

- **New Worldgroup 3.x NT Port:** Added a native 32-bit Worldgroup 3.x NT build of `CPTDAWN.DLL` (352,256 bytes, exporting `_init__dawn`) using Borland C++ 5.0 (`BCC32` + `TLINK32`) along with `nt/build.py`, `nt/BUILD.BAT`, `nt/CPTDAWN.DEF`, and `nt/wg3_compat.c`.
- **Freshly Compiled Message Catalogs:** Built `CPTDTXT.MCV` (170,489 bytes) from `CPTDTXT.MSG` and `CPTDRMS.MCV` (146,145 bytes) from `CPTDRMS.MSG` using `WGSMSX.EXE` (verified 0 message-ID diffs across all 1,574 text symbols and 651 room symbols).
- **Unified Single-Source Tree:** Minimal `#ifdef GCWINNT` guards in `dos/SRC/DAWN.H` and `dos/SRC/DAWN.C` keep the original MajorBBS 6.x DOS `CPTDAWN.DLL` (494,746 bytes) 100% source-compatible and byte-exact.

## DOS vs NT Behavioral & Compatibility Choices

- **256-Line Safety:** The module dynamically allocates per-channel `advarr` (`alczer(nterms * sizeof(struct advent))`) from `nterms`, uses `uacoff()` for account lookups, and never indexes fixed `user[]`/`usracc[]` arrays directly.
- **Btrieve / DFA Compatibility:** `nt/wg3_compat.c` maps legacy DOS Btrieve calls (`opnbtv`, `setbtv`, `rstbtv`, `insbtv`, `updbtv`, `delbtv`, `clsbtv`, `qrybtv`, `getbtv`, `obtbtv`, `absbtv`, `gabbtv`) to Worldgroup 3.x DFA APIs (`dfaOpen`, `dfaSetBlk`, `dfaRstBlk`, `dfaInsert`, `dfaUpdate`, `dfaDelete`, `dfaClose`, `dfaQuery`, `dfaGetLock`, `dfaAcqLock`, `dfaAbs`, `dfaGetAbs`), including NULL-safe `clsbtv()` and scratch-buffer handling when `NULL` is passed as a destination buffer.
- **Exact On-Disk Record Layout:** `struct advent` in `dos/SRC/DAWN.H` uses `#pragma pack(push, 1)` with 16-bit `BTVINT` (`short`) fields on NT, verified at compile time in `nt/wg3_compat.c` (`sizeof(struct advent) == 616`), preserving exact binary compatibility with `CPTDPLYR.DAT` (584-byte on-disk Btrieve record length, 616-byte in-memory record size) without database conversion.
- **Message Handle Compatibility:** `vmb` and `vlmb` use `HMCVFILE` under `#ifdef GCWINNT` while keeping `FILE *` for the DOS build.
- **Activation Checks Preserved:** The original activation-code routine (`check_activation_code` in `dos/SRC/DAWN.C`) and `CPTDCODE` option are preserved verbatim from v1.0.

## Built-vs-Copied Asset Manifest (`forbidden-lands-3-islands-of-dawn-nt-port-nt.zip`)

### Built from Source
| File | Size (bytes) | Origin |
|---|---:|---|
| `CPTDAWN.DLL` | 352,256 | Freshly compiled from `dos/SRC/*.C` (12 source files) + `nt/wg3_compat.c` (Borland C++ 5.0 `BCC32` + `TLINK32`) |
| `CPTDTXT.MCV` | 170,489 | Freshly compiled from `CPTDTXT.MSG` via `WGSMSX.EXE` |
| `CPTDRMS.MCV` | 146,145 | Freshly compiled from `CPTDRMS.MSG` via `WGSMSX.EXE` |

### Copied Unaltered from Original v1.0 Distribution
| File | Size (bytes) | Purpose |
|---|---:|---|
| `CPTDAWN.MDF` | 307 | Worldgroup / MajorBBS module definition file |
| `CPTDTXT.MSG` | 185,732 | Game text & configuration catalog source |
| `CPTDRMS.MSG` | 157,832 | Room description catalog source |
| `CPTDAWN.RMS` | 83,659 | Room exits, short descriptions, and spawn table data |
| `CPTDPLYR.DAT` | 5,120 | Virgin Btrieve player database (0 records, 584-byte records) |
| `CPTDAWN.DOC` | 20,223 | Original online user manual |

### Documentation
| File | Purpose |
|---|---|
| `RELEASE_NOTES.md` | This changelog, compatibility notes, manifest, and install guide |

## Sysop Installation

1. Back up any existing `CPTDAWN.*`, `CPTDTXT.*`, `CPTDRMS.*`, and `CPTDPLYR.DAT` files in your Worldgroup 3.x NT server directory.
2. Unzip `forbidden-lands-3-islands-of-dawn-nt-port-nt.zip` into your Worldgroup 3.x NT server directory (skip overwriting `CPTDPLYR.DAT` if you are upgrading an existing installation with saved characters).
3. Run Worldgroup Configuration (`WGSETUP` / `CNF`) to verify module options (`CPTDCODE`), add The Islands of Dawn (`CPTDAWN`) to your menu tree, and restart the BBS.
4. To reproduce the original unmodified MajorBBS 6.x DOS binary, check out the frozen `byte-exact-1.0` tag in this Git repository.
