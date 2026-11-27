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
| `src/libs/Spirit/Graphics/plugin/skin2/gcn/skinstream.c` (`_rpSkinGeometryNativeWrite`) | R30 | `maxWeights` is declared before `numVertices` and `size`; Gormiti's DWARF lists it last. Declared first, the target's register numbering of `maxWeights` and `numVertices` follows; a pure declaration move (user's ruling, 2026-11-15, "Locals against the DWARF"). Counted. |

## ORIGINAL-ASM

Functions written in assembly in the original (an `asm` function in a C source, or an assembly source unit such as
MetroTRK's `__exception.s`). Listed apart and left out of both counts and totals.

| unit | function | evidence |
|---|---|---|
| `libs/Spirit/Graphics/plugin/skin2/gcn/skinmatrixblend` | `_rpSkinMatrixBlendUpdateASM` (1 function, 508 bytes) | RpSkin2's matrix palette blend, `dstMat[b] = matA[b] * matB[b] * matC` over the used-bone list: a hand-written frame (`stwu -0x98` and 18 `stfd` for f14-f31, no `mflr`, no calls), `matC` held in f0-f7, then `psq_l`/`ps_muls0`/`ps_madds0`/`ps_madds1` scheduled by hand around an `mtctr`/`bdnz` loop of 64-byte matrices; the Gormiti DWARF line table (`skinmatrixblend.c`, RpSkin2.a `skinmatrixblend.obj`) has one source line per instruction (127 lines for 127 instructions) and the same name and 0x1FC size. Written as an `asm` function with `nofralloc` in `skinmatrixblend.c`, Gormiti's C compile unit; ported from SHSM `src/rwsdk/plugin/skin2/skinmatrixblend.c` (user's ruling, 2026-11-15). |
| `libs/Spirit/Graphics/plugin/skin2/gcn/skingcnasm` | `_rwDlSkinUpdate2WeightsP`, `_rwDlSkinUpdate2WeightsPN`, `_rwDlSkinUpdate3WeightsP`, `_rwDlSkinUpdate3WeightsPN`, `_rwDlSkinUpdate4WeightsP`, `_rwDlSkinUpdate4WeightsPN` (6 functions, 2820 bytes) | RpSkin2's GameCube vertex skinning loops, one per count of weights per vertex (2, 3, 4) and per arrays skinned (positions "P", positions and normals "PN"): `dst = sum(w[i] * (M[bone[i]] * src))` over the vertices of a `SkinAsmData` job, matrices from the palette at 64 bytes apiece. Each has a hand-written frame (a bare `stwu`, then `stw r27..r31` and/or `stfd f24..f31` upward from offset 8, no `mflr`, no calls), `psq_lux`/`psq_stux` walks through GQR6/GQR7, `psq_l`/`ps_madds*` bodies software-pipelined by hand around an `mtctr`/`bdnz` loop; the Gormiti DWARF line table (`skingcnasm.c`, RpSkin2.a `skingcnasm.obj`) has one source line per instruction (70, 117, 92, 149, 108 and 169 lines for the same counts of instructions) and the same names and sizes. Written as `asm` functions with `nofralloc` in `skingcnasm.c`, Gormiti's C compile unit; ported from SHSM `src/rwsdk/plugin/skin2/skingcnasm.c` (user's ruling, 2026-11-15). |
| `libs/Spirit/Graphics/src/RwCore/plcore/bavector` | `RwV3dTransformPoint`, `RwV3dTransformPoints`, `RwV3dTransformVector` (3 functions, 240 bytes) | the Wii driver's paired-single point and vector transforms: `psq_l` row pairs with `ps_madds0`/`ps_madds1` (`ps_muls0` for the vector), the array form a `psq_lu`/`psq_stu` loop counted in ctr with no zero test; no C body compiles to them. The array transform is `RwV3dTransformPoints` (tgsm/pbg defines it at this place, before `_rwVectorClose`, and its bacamera.c calls it at the same site); the other two names are unknown (game code calls them directly; the module's own C transforms go through the vector globals). bavector is parked (ORIGINAL-ASM when it links).; ported from SHSM `src/rwsdk/src/plcore/bavector.c`. |

### Header-level asm inlines (ORIGINAL-ASM)

Header-level `asm` inlines of the original: listed once, by header path and name; counted neither as matched nor as
open, and their callers are not R18 findings.

| header | helper | evidence |
|---|---|---|
| `include/revolution/os/OSFastCast.h` | `OSInitFastCast`, `__OSu16tof32`, `__OSf32tou8`, `__OSf32tou16`, `__OSf32tos16` | the SDK header `OSFastCast.h` (ogws, xbret/xenoblade; copied from SHSM `include/revolution/os/OSFastCast.h`): GQR set-up and quantised `psq_l`/`psq_st` casts; included by RenderWare's `vtxfmt.c`. |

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
