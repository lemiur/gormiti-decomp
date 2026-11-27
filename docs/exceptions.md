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
| `revolution/base/PPCArch` | `PPCMfmsr`, `PPCMtmsr`, `PPCMfhid0`, `PPCMthid0`, `PPCMfl2cr`, `PPCMtl2cr`, `PPCMtdec`, `PPCSync`, `PPCHalt`, `PPCMtmmcr0`, `PPCMtmmcr1`, `PPCMtpmc1`, `PPCMtpmc2`, `PPCMtpmc3`, `PPCMtpmc4`, `PPCMffpscr`, `PPCMtfpscr`, `PPCMfhid2`, `PPCMthid2`, `PPCMtwpar`, `PPCSetFpNonIEEEMode` (21 functions, 236 bytes) | MSR/SPR/FPSCR accessors that C cannot express (`mfmsr`, `mtspr`, `mffs`/`mtfsf` through a hand-built frame, `mtfsb1`, `sc`, the `PPCHalt` spin loop); `asm` functions with `nofralloc` in the RVL SDK `PPCArch.c`. `PPCMthid4` is not here: it is C (listed helper below). |
| `revolution/ai/ai` | `__AICallbackStackSwitch` | runs the AI DMA callback on `__CallbackStack`: saves r1 into `__OldStack`, loads r1 from `__CallbackStack` (minus 8), calls the callback through `mtlr`/`blrl` and restores r1, inside `fralloc`/`frfree`. C cannot switch the stack pointer. `static asm` in zeldaret/tp `ai.c` (the same body, `fralloc` form) and in doldecomp/ogws `AI/ai.c` (`mr r31` form); the retail body is tp's. |

### Header-level asm inlines (ORIGINAL-ASM)

Header-level `asm` inlines of the original: listed once, by header path and name; counted neither as matched nor as
open, and their callers are not R18 findings.

| header | helper | evidence |
|---|---|---|
| `include/revolution/os/OSFastCast.h` | `OSInitFastCast`, `__OSu16tof32`, `__OSf32tou8`, `__OSf32tou16`, `__OSf32tos16` | the SDK header `OSFastCast.h` (doldecomp/ogws, xbret/xenoblade; imported with SHSM's SDK header tree, `include/revolution/os/OSFastCast.h`): GQR set-up and quantised `psq_l`/`psq_st` casts; a GQR and a quantised load or store have no C spelling. Included by RenderWare's `vtxfmt.c`; the other callers (THP, HBM math and layout units) are not reconstructed yet. |

## Listed inline-asm helpers (R18 original-helper exception; counted)

| unit | function | helper | evidence |
|---|---|---|---|
| `revolution/base/PPCArch` | `PPCMthid4` | two `asm { mtspr SPR_HID4, newhid4 }` statements | The RVL SDK `PPCArch.c` writes `PPCMthid4` as a C function (the H4A test, the `OSReport` errata message and the bit set are C) with the HID4 write as an `asm` statement in each branch; C cannot name HID4. Counted as C (user's ruling, 2026-11-16, special-purpose register moves). Source marker `// ASM-HELPER` at the function. |

## Review rulings (counted)

| function | rule | ruling |
|---|---|---|
| `__DSP_boot_task` (dsp_task) | R17 | `volatile u32 mail` is assigned once from `DSPReadMailFromDSP()` after the wait loop and read only inside a release-disabled assertion; zeldaret/tp's text. Accepted by AGENTS.md's `volatile` ruling (b) (user's ruling, 2026-11-15); the declaration carries the `// volatile:` comment. |
| `ProbeBarnacle` (EXIUart) | `err = FALSE;` before `err \|= !EXIImm(...)`; `EXIImm(chan, revision, sizeof(revision), EXI_READ, NULL)` | authentic: zeldaret/tp's text (ogws's `err = !EXIImm(...)` gives the same bytes; only dropping the reset while keeping `\|=` changes them). `sizeof` of a pointer (4) is tp's text too; ogws writes `sizeof(u32)`, the same value on this target. Readability open item. |
| `EXIDma`, `EXIImmEx` | `if ((u32)exi->tcCallback)`; `((u8*)buf) += xLen;` | tp's text; the plain test and `buf = (u8*)buf + xLen` (ogws) are byte-identical. `((u8*)buf) += xLen` is a CodeWarrior cast-as-lvalue extension. Readability open item. |
| `EXIImm`, `EXIDma`, `__EXIProbe`, `EXIInit`, `EXISync` | tp's text, with `REG(chan, idx)` for `__EXIRegs[chan * 5 + idx]` | authentic; the macro names the five-word channel stride. |
| `SIInterruptHandler`, `SIGetType` | function-scope `static u32 cmdTypeAndStatus` (two objects) | authentic: retail has both `@LOCAL@SIInterruptHandler...@cmdTypeAndStatus` and `@LOCAL@SIGetType...@cmdTypeAndStatus` in `.sbss`. `SIGetType`'s two `BUSY` branches are tp's text verbatim. |
| `__SITransfer` | `SIComCSR` bitfield union written field by field | authentic SDK register form; the reserved fields carry `// pad:` notes. |
| `SITransfer`, `AlarmHandler` | tp's text; `chan = alarm - Alarm` | authentic. |
| `make_crc_table` | R17 | zlib 1.2.3 `crc32.c`: `static volatile int first` is upstream's guard against concurrent table builds, in the `DYNAMIC_CRC_TABLE` branch this build does not compile (the function is not in the binary; `crc_table` comes from `crc32.h`); evidence note at the declaration. As SHSM ruled for the same text. |

## EXIBios `-schedule off` (ruling)

`revolution/exi/EXIBios.c` is built with `extra_cflags=["-schedule off"]`; `EXIUart`, `EXICommon` and the SI units
use the plain SDK profile. Accepted as an original per-file build setting, not a lever: with scheduling on, 18 of
the 19 EXIBios functions break in SHSM's build of the same code (47.7% to 77.5%; only `EXIImmEx` stays 100%),
including the one-statement `UnlockedHandler` (`EXIGetID(chan, 0, &id)`): retail keeps `stw r0, 0x14(r1)` before
`li r4, 0`, and no source spelling moves a prologue store against a parameter move in a one-call body.
doldecomp/ogws builds the same file the same way (`Object(Matching, "revolution/EXI/EXIBios.c",
extra_cflags=["-schedule off"])`), the only per-file flag among its EXI/SI units.

## Permuter uses

None.

## Open items that do not block a match

- **Unit names from the `rule` tier (55 units):** the SDK, runtime and Mobiclip objects named by rule rather than by
  evidence (`docs/setup.md`, "Unit names"): `revolution/<lib>/<stem>.c`, `Runtime.PPCEABI.H/GCN_mem_alloc.c` and
  `libMobiclip/<stem>.cpp`. Directory and extension of the SDK ones are unconfirmed.
- **`game/Objects/FrontEnd/FMA_Borders/`:** the DWARF path is `FMA Borders/`; dtk split lines cannot hold a space.

- **Dead-stripped functions kept in source (SDK C units, marked `// no copy in retail`):** `ai`:
  `AISetDSPSampleRate`, `AIGetDMAEnableFlag`, `AIReset`. `dsp`: `DSPAssertInt`. `dsp_task`: `__DSP_add_task`. `EXIBios`:
  `EXIClearInterrupts`, `EXIProbeReset`, `EXIProbe`. `SIBios`: `SIBusy`, `SIIsChanBusy`, `SIEnablePollingInterrupt`,
  `SIRegisterPollingHandler`, `SIUnregisterPollingHandler`, `SISync`, `SIGetStatus`, `SISetCommand`, `SIGetCommand`,
  `SITransferCommands`, `SIEnablePolling`, `SIDisablePolling`, `SIGetResponse`, `SIGetTypeAsync`, `SIDecodeType`,
  `SIProbe`, `SIGetTypeString`. `TPL`: `TPLGetGXTexObjFromPalette`, `TPLGetGXTexObjFromPaletteCI`. `usb`: the
  `_usb_enable_log`/`_usb_disable_log`, device-list, sync and async message, string and descriptor, root-hub and
  insertion-notify wrappers marked in `usb.c`. They are the reference's bodies (zeldaret/tp, PrimeDecomp/sdk, and
  Petari for `usb`); their uses of statics place those statics in `.bss`/`.sbss`, and the strings the link dropped with
  them are in retail `.data` in source order. They have no address and are not counted.
- **Inlined functions kept in source:** EXIBios `CompleteTransfer` and `__EXIAttach`, SIBios `SIClearTCInterrupt`,
  `SITransferNext`, `SIGetResponseRaw`, `CallTypeAndStatusCallback`; ARC's `ARCGetCurrentDir`, `ARCConvertEntrynumToPath`
  and `myStrncpy` (inlined into `ARCOpen` and `entryToPath`).
- **Not in the references, rebuilt from the bytes:** `ARCOpen` (the DVDOpen shape: the missing-file warning and the
  inlined `ARCGetCurrentDir` are retail evidence).
- **SDK build banners:** the `__AIVersion`, `__DSPVersion`, `__EXIVersion` and `__SIVersion` strings carry this
  game's Dec 2009 banners (`Dec 11 2009`; `15:55:41` AI, `15:55:55` DSP, `15:55:59` EXI, `15:58:43` SI); the
  `BUILD_DATE` and `BUILD_TIME` macros in `dsp.c`, `EXIBios.c` and `SIBios.c` carry them as literals.
- **`__EXIFreq` owner (resolved):** retail places the constant (value 4, `EXI_FREQ_16M`) in `EXICommon`'s `.sdata2`;
  `EXICommon.c` defines it and `revolution/euart.h` declares it once.
- **Invented names (R7), accepted:** the `AI_REG_*`/`AI_CONTROL_*` macros in `ai.c`, the `DSP_REG_*`, `DSP_CSR_*` and
  `DSP_AI_DMA_*` macros in `dsp.h` (tp uses bare indices, ogws its own names), `ExiProbeStartTime[2]` (low memory
  0x800030C0, the card-probe start times of EXI channels 0 and 1; no string or public header names it), and
  `revolution/hardware.h` (holds `__DSPRegs`, `__DIRegs`, `__ACRRegs`). `PPCMthid0` and `PPCSync` are named from
  behaviour and the `PPCArch.c` order. The EXI/SI names `EXIImmEx`, `ProbeBarnacle`, `CompleteTransfer`, `__SITransfer`,
  `AlarmHandler`, `SIRefreshSamplingRate` and the SDK's misspellings `EXIIntrruptHandler`/`TCIntrruptHandler`/
  `EXTIntrruptHandler` follow zeldaret/tp and the dtk names.
- **EXI/SI readability, [checked] or [free] (byte-neutral):** unnamed EXI/SI register bits and device constants (R11:
  EXI CPR bits 0x800/0x1000/0x2000/0x405/0x7F5, the device IDs 0x07010000, 0x04020100, 0x04020300, 0x04220000 and
  0x800000xx, the SI status and type masks in `GetTypeCallback` and `CompleteTransfer`). Function header comments
  (R33 [free]) are only the address on the closing brace in these units.
