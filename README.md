# The Islands of Dawn (Forbidden Lands Pt 3) (`CPTDAWN.DLL`)

Unified MajorBBS / Worldgroup source repository (DOS + NT + support utilities).

## Status Summary

| Field | Value |
|---|---|
| **Module / Game** | The Islands of Dawn (Forbidden Lands Pt 3) |
| **DLL / Binary ID(s)** | `CPTDAWN.DLL` |
| **Version(s)** | 1.0 |
| **DOS Platform** | Yes (BC++ 3.1 NE16) |
| **NT Platform** | No |
| **DOS Byte-Exact** | Whole-DLL Exact |
| **NT Byte-Exact** | N/A |
| **Humanization** | Full |
| **Source Unification** | DOS-only (byte-exact) |
| **Support Utilities** | None |

## Build & Verification

```bash
python3 build.py                 # build & verify all targets (DOS, NT, utils)
python3 build.py --target dos    # DOS only (or BUILD_TARGET=dos)
python3 build.py --target nt     # NT only  (or BUILD_TARGET=nt)
python3 build.py --target utils  # support utilities only
```

Original per-target handoff and recovery notes are preserved in `dos/`, `nt/`, `utils/`, or `docs/`.

## Known Original Bugs & DOS/NT Divergences (For Future Light-Patch Pass)

> Kept verbatim in this repository to preserve byte-exactness (`cmp -s` exit 0). Planned for cleanup in a future light-patch branch.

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

