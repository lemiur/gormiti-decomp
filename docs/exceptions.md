# Exceptions record

Functions whose status is not plain `matched`, and the review rulings that let a function count. Every entry
names the function, the rule and the deviation. The rule checker (`build/tools/check_rules.exe`) takes its allow
list from this file, and `build/tools/ledger.exe exceptions-check` checks it against `symbols.txt`, the source,
`configure.py` and the checker. The numbers are in [progress.md](progress.md).

## MATCH-PENDING

| unit | function | rule | deviation |
|---|---|---|---|

## RULE-EXCEPTION

| location | rule | deviation |
|---|---|---|
| `src/libs/Spirit/Graphics/tool/dict/rtdict.c` (`RtDictFindNamedEntry`) | R30 | `entry` is declared at function scope before `getNameCB`; the Debug build's DWARF declares the entry (`ptrDictEntry`) in the loop body after `getNameCB`, and the Final DWARF records it nowhere. Declared there it gets the target's register numbering; a pure declaration move (user's ruling, 2026-11-15, "Locals against the DWARF"). Counted. |
| `src/libs/FMOD/src/fmod_stringw.cpp` (`FMOD_strncpyW`) | R35 | `while ( count-- && ( *dest++ = *src++ ) )`: the C string-copy idiom, with the assignment in the loop condition; the bytes test the copied character there. Ported unchanged from SHSM. Counted. |

## ORIGINAL-ASM

Functions written in assembly in the original (an `asm` function in a C source, or an assembly source unit such as
MetroTRK's `__exception.s`). Listed apart and left out of both counts and totals.

| unit | function | evidence |
|---|---|---|

### Header-level asm inlines (ORIGINAL-ASM)

Header-level `asm` inlines of the original: listed once, by header path and name; counted neither as matched nor as
open, and their callers are not R18 findings.

| header | helper | evidence |
|---|---|---|

## Listed inline-asm helpers (R18 original-helper exception; counted)

| unit | function | helper | evidence |
|---|---|---|---|

## Review rulings (counted)

| function | rule | ruling |
|---|---|---|
| `make_crc_table` | R17 | zlib 1.2.3 `crc32.c`: `static volatile int first` is upstream's guard against concurrent table builds, in the `DYNAMIC_CRC_TABLE` branch this build does not compile (the function is not in the binary; `crc_table` comes from `crc32.h`); evidence note at the declaration. As SHSM ruled for the same text. |

## Permuter uses

None.

## Open items that do not block a match

- **Unit names from the `rule` tier (55 units):** the SDK, runtime and Mobiclip objects named by rule rather than by
  evidence (`docs/setup.md`, "Unit names"): `revolution/<lib>/<stem>.c`, `Runtime.PPCEABI.H/GCN_mem_alloc.c` and
  `libMobiclip/<stem>.cpp`. Directory and extension of the SDK ones are unconfirmed.
- **`game/Objects/FrontEnd/FMA_Borders/`:** the DWARF path is `FMA Borders/`; dtk split lines cannot hold a space.
