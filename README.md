# The Islands of Dawn (Forbidden Lands Pt 3) (`CPTDAWN.DLL`)

Unified MajorBBS / Worldgroup source repository (DOS + NT + support utilities).

## Status Summary

| Field | Value |
|---|---|
| **Module / Game** | The Islands of Dawn (Forbidden Lands Pt 3) |
| **DLL / Binary ID(s)** | `CPTDAWN.DLL` |
| **Version(s)** | 1.0 |
| **DOS Platform** | Yes (BC++ 3.1 NE16) |
| **NT Platform** | Yes (BC++ 5.0 PE32, Worldgroup 3.x NT port) |
| **DOS Byte-Exact** | Whole-DLL Exact (`byte-exact-1.0` tag) |
| **NT Byte-Exact** | New Port (Worldgroup 3.x NT) |
| **Humanization** | Full |
| **Source Unification** | Unified (`dos/SRC/` + `nt/` with `#ifdef GCWINNT`) |
| **Support Utilities** | None |

## Build & Verification

```bash
python3 build.py                 # build & verify all targets (DOS, NT, utils)
python3 build.py --target dos    # DOS only (or BUILD_TARGET=dos)
python3 build.py --target nt     # NT only  (or BUILD_TARGET=nt)
python3 build.py --target utils  # support utilities only
```

Original per-target handoff and recovery notes are preserved in `dos/`, `nt/`, `utils/`, or `docs/`.

### Worldgroup 3.x NT Port (`nt/`)

- Builds a native 32-bit `CPTDAWN.DLL` (exporting `_init__dawn`) with Borland C++ 5.0 (`BCC32` + `TLINK32`) via `python3 build.py --target nt` (or `nt/BUILD.BAT` on Windows).
- Uses `#ifdef GCWINNT` guards in `dos/SRC/DAWN.H` and `dos/SRC/DAWN.C` (`#pragma pack(push, 1)` + 16-bit `BTVINT` fields in `struct advent`, `HMCVFILE` message handles) and `nt/wg3_compat.c` (Btrieve-to-DFA wrappers + compile-time `sizeof(struct advent) == 616` assertion) to preserve exact on-disk compatibility with `CPTDPLYR.DAT` (584-byte Btrieve record length, 616-byte in-memory struct) and 256-line safety (`alczer(nterms * sizeof(struct advent))`, `uacoff()`).
- See [RELEASE_NOTES.md](RELEASE_NOTES.md) for the drop-in sysop release manifest and installation instructions.

## Known Original Bugs & DOS/NT Notes

> Preserved verbatim to maintain byte-exactness (`cmp -s` exit 0) against the original binary.

- **Preserved original bugs / `(sic)` quirks:**
  - `DAWNMINE.C`: /* (sic) a test that can never be true: it leaves no code; this one or the same test in the other half lets the compiler merge the room text
  - `DAWNMINE.C`: /* (sic) a test that can never be true: it leaves no code; this one or the same test in the other half lets the compiler merge the room text
  - `DAWNMINE.C`: /* (sic) the monster was just found, so this looks unreachable */
  - `DAWNMONS.C`: /* 0012 The monster table: 603 records of 54 bytes, indexed by the monster number. Each record has the name (a far pointer into the literals
  - `DAWNROUT.C`: /* The pawnbroker's room routine: the commands "give", "sell" and "trade" in the rooms of the pawnbroker, the trader (room 22) and the dwarf
  - `DAWNROUT.C`: /* (sic) no return here */
- **Documented match-only forms, quirks & divergences (from original handoff/recovery docs):**
  - *Result:*
    - Program text.** The module's strings are kept byte for byte. Some lines compare typed names
    - Other build.** This package covers the DOS build for Major BBS 6.x only.
    - Run-time testing.** The built DLL was compared with the original byte by byte; it has not been

## Preservation & Rights Disclaimer

I claim **no ownership, copyright, or rights of any kind** over this software or this reconstructed source code. All rights remain with the original author(s) and rights holder(s).

This full decompilation is shared solely for historical preservation, education, bug fixing, and keeping decades-old software running on modern systems where the original source code is no longer publicly available. With modern LLMs, anyone can already decompile legacy binaries like this on their own—by sharing the finished reconstruction, I hope to save others from repeating the exact same compute-heavy experiments, wasting time, money, and electricity, and driving up power and GPU prices for everyone else.

- **If you are the original rights holder and lost your source code:** You are completely free to take this reconstruction and make it your own.
- **If you are the original rights holder and do not want this code hosted here:** Please contact me and I will gladly remove the reconstructed source code right away. If removed, I will replace it with a deterministic decompiler and script pipeline so that anyone who already owns an original binary can regenerate the code locally without needing an LLM—avoiding the wasted power, money, time, and hardware/energy cost of repeating the work.
