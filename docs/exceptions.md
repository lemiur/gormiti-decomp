# Exceptions record

Functions whose status is not plain `matched`, and the review rulings that let a function count. Every entry
names the function, the rule and the deviation. The rule checker (`build/tools/check_rules.exe`) takes its allow
list from this file, and `build/tools/ledger.exe exceptions-check` checks it against `symbols.txt`, the source,
`configure.py` and the checker. The numbers are in [progress.md](progress.md).

## MATCH-PENDING

| unit | function | rule | deviation |
|---|---|---|---|
| `revolution/os/OSPlayRecord` | `PlayRecordAlarmCallback`, `PlayRecordCallback`, `__OSStartPlayRecord`, `__OSStopPlayRecord` (4 functions, 1792 bytes; unit parked) | R17 (steering) | SHSM's ruling carried over: `RecordCheckSum` is public and parameterless (`u32 RecordCheckSum(void)`) where zeldaret/tp and doldecomp/ogws keep it `static u32 RecordCheckSum(OSPlayRecord* record)`; the public form is what places `PlayRecord` first in `.bss`. The Final map lists two dead-stripped functions before `PlayRecordAlarmCallback` (`__OSCreatePlayRecord`, `__OSReadPlayRecord`, no reference text) that may be the real first users of `PlayRecord`; unproven. Byte-exact as ported. |
| `revolution/os/OS` | `__OSPSInit` (84 bytes; unit Matching, linked) | R18 | C with an `asm { }` block, zeldaret/tp `OS.c`'s text: `li r3, 0` and the eight `mtspr GQRn, r3`. The `li` puts the block outside the special-purpose-register ruling (only `mfspr`/`mtspr` statements are exempt), so it is an R18 finding under the rules as written. Byte-exact; kept as the best-known state. Treating an original asm block inside a C function as `ORIGINAL-ASM` would need a user ruling. |
| `revolution/os/OSStateFlags` | `__OSWriteStateFlags` (unit parked) | R17 (steering) | SHSM's ruling carried over: `#pragma global_optimizer off` around the function, inferred from the bytes only (retail keeps the final file-close test as a compare and branch). `__OSReadStateFlags` is exact without it. The Final map lists a dead-stripped `__OSCreateStateFlags` (no reference text) before it. |
| `revolution/mtx/mtx` | `PSMTXIdentity`, `PSMTXTrans`, `PSMTXScale` (3 functions, 136 bytes; unit parked) | R18 | zeldaret/tp `mtx.c`'s text: C functions whose bodies are `asm { }` blocks on `register` parameters and locals (paired-single stores of the constants 0.0f and 1.0f). `PSMTXRotTrig` (176 bytes, exact) has the same shape (an `frsp` block and the axis switch in assembly); the checker reports its R18 on its one caller, `PSMTXRotRad` (see "MTX, SP, WENC, NdevExi2A and MIX rulings"). Byte-exact; kept as the best-known state, like `__OSPSInit`. Treating these SDK paired-single functions as `ORIGINAL-ASM` (the RVL SDK's own form of them) would need a user ruling. The same R18 shape is in the dead-stripped `PSMTXConcatArray`, `PSMTXTranspose`, `__PSMTXRotAxisRadInternal`, `PSMTXQuat`, `PSMTXReflect` (mtx) and `PSMTX44Identity` (mtx44, the only [match] finding of that unit). |
| `revolution/hbm/nw4hbm/lyt/lyt_arcResourceAccessor` | `FindNameResource__37@unnamed@lyt_arcResourceAccessor_cpp@FP9ARCHandlePCc` (unit Matching, linked) | R17 (lever) | `#pragma dont_inline on` / `reset` around the function, with no note and no reference text (SHSM's matched file has no pragma); the pragma decides whether `GetResourceSub` inlines it. Byte-exact; kept as the best-known state. |
| `revolution/hbm/HBMGUIManager` | `setAllBoundingBoxComponentTriggerTarget__Q310homebutton3gui11PaneManagerFb` (unit Matching, linked) | R17 (lever) | The `RULE-EXCEPTION` at the code excuses an unproven compiler-state pragma by citing SHSM's "HBM rulings (sdk-hbm-15)", a ruling this project has not carried over. Counts only if the user carries that ruling over. Byte-exact. |
| `revolution/wenc/wenc` | `WENCGetEncodeData` (unit Matching, linked) | R1 | Reads the encoder state through `WENCInfoInternal`, a unit-local layout view (name invented) reached by casting the opaque `WENCInfo` (`u8 data[32]`, as the DWARF of `WiiPad_FX.cpp` gives it). No evidence shows an SDK-internal struct; needs a ruling, or the state modelled in the one shared type. Byte-exact. |
| `libs/Spirit/Graphics/tool/anim/rtanim` | `RtAnimGetInterpolatorInfo`, `RtAnimRegisterInterpolationScheme` (unit Matching, linked) | R1 | `rtanim.h` gives `RtAnimInterpolatorInfo` two layouts: `rtanim.c` defines `RWSDK_RTANIM_TOOL_C` to drop the last member (`field_0x30`, the DWARF's `keyFrameDataLockCB`), so the table stride is 0x30 there and 0x34 elsewhere. Retail's stride is 0x30 (`mulli r0,r5,0x30`) while the Final DWARF has one 0x34 layout; the mismatch is likely real (prebuilt library against a newer header) but a per-unit view of a shared type needs a ruling. Byte-exact. |
| `libs/Spirit/Graphics/plugin/world/pipe/p2/gcn/gcpipe` | `_rxGCDefaultRenderCallback` (unit Matching, linked) | R17 (steering) | A bare scoped block holding `RwObject *obj` and `RpWorldSector *sector`, locals the Final DWARF does not list, with no note (locals ruling); likely original is `RwObjectGetType(object)` and direct casts. Byte-exact; untested whether the block moves bytes. |

## RULE-EXCEPTION

| location | rule | deviation |
|---|---|---|
| `src/libs/Spirit/Graphics/tool/dict/rtdict.c` (`RtDictFindNamedEntry`) | R30 | `entry` is declared at function scope before `getNameCB`; the Debug build's DWARF declares the entry (`ptrDictEntry`) in the loop body after `getNameCB`, and the Final DWARF records it nowhere. Declared there it gets the target's register numbering; a pure declaration move (user's ruling, 2026-11-15, "Locals against the DWARF"). Counted. |
| `src/libs/FMOD/src/fmod_stringw.cpp` (`FMOD_strncpyW`) | R35 | `while ( count-- && ( *dest++ = *src++ ) )`: the C string-copy idiom, with the assignment in the loop condition; the bytes test the copied character there. Ported unchanged from SHSM. Counted. |
| `src/libs/Spirit/Graphics/plugin/skin2/gcn/skinstream.c` (`_rpSkinGeometryNativeWrite`) | R30 | `maxWeights` is declared before `numVertices` and `size`; Gormiti's DWARF lists it last. Declared first, the target's register numbering of `maxWeights` and `numVertices` follows; a pure declaration move (user's ruling, 2026-11-15, "Locals against the DWARF"). Counted. |
| `include/TRK/trk_glue.h` (`OSReport`) | R6/R25 | Old-style unprototyped declaration (`void OSReport();`) so the portable MetroTRK units compile calls at both 1 and 2 arguments without `crclr` (matching SHSM's ruling and zeldaret/tp's `usr_put.c`). |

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
| `revolution/os/OSAlarm` | `DecrementerExceptionHandler` (80 bytes) | first-level exception stub: saves registers into the context and branches to the C callback; an `asm` function with `nofralloc` in the RVL SDK `OSAlarm.c`. |
| `revolution/os/OSTime` | `OSGetTime`, `OSGetTick` (2 functions, 32 bytes) | the `mftbu`/`mftb` retry loop and a single `mftb`; `asm` functions in the RVL SDK `OSTime.c`. |
| `revolution/os/__ppc_eabi_init` | `__init_hardware`, `__flush_cache`, `__init_user` (3 functions, 120 bytes) | `asm` functions in the SDK `__ppc_eabi_init.c` (the public ogws reconstruction has the same bodies). `__init_hardware` and `__flush_cache` sit in `.init`, run before the stack is usable and use `nofralloc`; `__init_user` is `fralloc`/`bl __init_cpp`/`frfree`, which keeps the frame and the `bl` that a C body turns into a tail branch. |
| `revolution/os/OSCache` | `DCEnable`, `DCInvalidateRange`, `DCFlushRange`, `DCStoreRange`, `DCFlushRangeNoSync`, `DCZeroRange`, `ICInvalidateRange`, `ICFlashInvalidate`, `ICEnable`, `LCDisable` (10 functions, 376 bytes) | the asm bodies __LCEnable, LCStoreBlocks and LCQueueWait have no copy in this link. Cache-block loops (`dcbi`/`dcbf`/`dcbst`/`dcbz`/`icbi` over `ctr`, `blelr` on an empty range), HID0/HID2 bit sets, DBAT3 and `dcbz_l` for the locked cache, `DMA_U`/`DMA_L` writes; `asm` functions with `nofralloc` in the RVL SDK `OSCache.c`. |
| `revolution/os/OSContext` | `__OSLoadFPUContext`, `__OSSaveFPUContext`, `OSSaveFPUContext`, `OSSetCurrentContext`, `OSSaveContext`, `OSLoadContext`, `OSGetStackPointer`, `OSSwitchFiber`, `OSSwitchFiberEx`, `OSInitContext`, `OSSwitchFPUContext` (11 functions, 1456 bytes) | register save/restore (`stmw`/`lmw`, FPRs, PS1 halves, GQRs), `rfi` exits, stack switches through `blrl`, a tail branch to `OSClearContext`; `asm` functions with `nofralloc` in the RVL SDK `OSContext.c`. |
| `revolution/os/OSInterrupt` | `OSDisableInterrupts`, `OSEnableInterrupts`, `OSRestoreInterrupts`, `ExternalInterruptHandler` (4 functions, 156 bytes) | `mfmsr`/`mtmsr` on MSR[EE], which C cannot express; `OSDisableInterrupts` also carries the `entry __RAS_OSDisableInterrupts_begin`/`_end` labels that `OSLoadContext` compares SRR0 against. `ExternalInterruptHandler` is a first-level exception stub like `DecrementerExceptionHandler` (stores r0-r2, `stmw r6` and GQR1-GQR7, tail-branches to `__OSDispatchInterrupt`). `asm` functions with `nofralloc` in the RVL SDK `OSInterrupt.c`. |
| `revolution/os/OSMemory` | `ConfigMEM1_24MB`, `ConfigMEM2_52MB`, `ConfigMEM2_56MB`, `ConfigMEM2_64MB`, `ConfigMEM2_112MB`, `ConfigMEM2_128MB`, `RealMode` (7 functions, 1124 bytes) | IBAT/DBAT writes (`mtspr` to the BAT SPRs, `isync`) run in real mode and left through `mtsrr0`/`mtsrr1`/`rfi`; `RealMode` enters real mode through `rfi`. `asm` functions with `nofralloc` in the RVL SDK `OSMemory.c`. |
| `revolution/os/OSSync` | `SystemCallVector` (32 bytes) | exception-vector body that `__OSInitSystemCall` copies to 0x0C00 from between its `entry __OSSystemCallVectorStart`/`End` labels: HID0[ABE] toggle, `isync`/`sync`, `rfi`; an `asm` function with `nofralloc` in the RVL SDK `OSSync.c`. |
| `revolution/os/OS` | `__OSFPRInit`, `__OSDBIntegrator`, `__OSDBJump`, `OSExceptionVector`, `OSDefaultExceptionHandler` (5 functions, 580 bytes) | `mtmsr`/`mfspr HID2` and the FPR and paired-single clears, the debugger integrator and jump stubs, the first-level exception vector and default handler that run with no C frame; `asm` functions in the public RVL SDK `OS.c` (source marker at each). `__OSPSInit` is listed under MATCH-PENDING. |
| `revolution/os/OSExec` (unit parked) | `Run` (60 bytes) | `ICFlashInvalidate`, `sync`/`isync`, then `mtctr`/`bctr` to the entry point; an `asm` function in the public RVL SDK `OSExec.c`. |
| `revolution/os/__start` | `__start`, `__init_registers`, `__my_flush_cache` (3 functions, 572 bytes, in .init) | the entry point runs before there is a stack or small-data registers: `__init_registers` clears the GPRs and loads r1/r2/r13 from `_stack_addr`, `_SDA2_BASE_`, `_SDA_BASE_`; `__start` builds the first frame by hand and keeps argc/argv in r14/r15 (xbret/xenoblade's and zeldaret/tp's `asm` text, with this SDK's call order). `__my_flush_cache` (no public reference; rebuilt from the bytes) is a `nofralloc` leaf: a `dcbf` loop over `ctr` and an HID0[ICFI] pulse through `mfspr`/`mtspr`. |
| `revolution/mtx/mtx` (unit parked) | `PSMTXCopy`, `PSMTXConcat`, `PSMTXInverse`, `PSMTXTransApply` (4 functions, 580 bytes) | paired-single matrix copy, product, inverse and translate (`psq_l`/`psq_st`, `ps_madds0`/`ps_madds1`, `PSMTXConcat`'s hand-made frame saving f14, f15, f31 and reading `Unit01`); `asm` functions in zeldaret/tp `mtx.c` (the RVL SDK `mtx.c`). Source marker at each. The dead-stripped `PSMTXInvXpose` and `PSMTXScaleApply` are `asm` functions too (no copy in this link). |
| `revolution/mtx/mtxvec` | `PSMTXMultVec` (84 bytes) | the paired-single matrix-vector product; an `asm` function in zeldaret/tp `mtxvec.c`. The dead-stripped `PSMTXMultVecArray`, `PSMTXMultVecSR`, `PSMTXMultVecArraySR` (and mtx44's `PSMTX44Copy`, `PSMTX44Concat`, `PSMTX44Transpose`) are `asm` functions with no copy in this link. |
| `Runtime.PPCEABI.H/ptmf` | `__ptmf_scall`, `__ptmf_scall4` (2 functions, 80 bytes) | Pointer-to-member-function call thunks: adjust `this`, load direct target or vtable slot from the PTMF record in r12, and branch through `ctr`; `asm` functions with `nofralloc` in zeldaret/tp `ptmf.c` (ported from SHSM). |
| `Runtime.PPCEABI.H/runtime` | `__cvt_fp2unsigned`, `__save_fpr`, `__restore_fpr`, `__save_gpr`, `__restore_gpr`, `__div2u`, `__div2i`, `__mod2u`, `__mod2i`, `__shl2i`, `__cvt_sll_dbl`, `__cvt_sll_flt`, `__cvt_ull_flt`, `__cvt_dbl_usll`, `__cvt_dbl_ull` (15 functions, 2364 bytes) | Compiler runtime prolog/epilog register save/restore helpers and 64-bit integer/float conversion and division primitives; `asm` functions with `nofralloc` in zeldaret/tp and SHSM `runtime.c`. |
| `MetroTRK/__exception` | `pad_00_80004000_init` (1 function, 7988 bytes, in .init) | MetroTRK's exception vector table (`gTRKInterruptVectorTable`..`gTRKInterruptVectorTableEnd`), an assembly file in the original (`__exception.s`) assembled here with binutils `as`. Each 0x100-byte slot branches to `__TRKreset` (0x100) or enters `TRK_InterruptHandler` via `rfi` with the vector number in r3. Assembly source unit is ORIGINAL-ASM throughout (user's ruling, 2026-11-14). |
| `MetroTRK/targsupp` | `TRKAccessFile`, `TRKOpenFile`, `TRKCloseFile`, `TRKPositionFile` (4 functions, 32 bytes) | `twi 31, r0, 0; blr` debugger trap stubs (`twui` in assembly references); `asm` functions with `nofralloc` in `targsupp.c` (ported from SHSM). `TRKOpenFile` and `TRKPositionFile` are listed under `force_active` in `config/GORMITI/config.yml`. |
| `MetroTRK/flush_cache` | `TRK_flush_cache` (1 function, 56 bytes) | Cache-line flush loop (`dcbst`/`dcbf`/`sync`/`icbi`); an `asm` function with `nofralloc` in zeldaret/tp and SHSM `flush_cache.c`. |
| `MetroTRK/dolphin_trk` | `InitMetroTRK`, `InitMetroTRK_BBA` (2 functions, 300 bytes) | Debugger entry points saving GPRs via `stmw r0`, clearing IABR/DABR, switching to `_db_stack_addr`, and jumping to `TRK_main`; `asm` functions with `nofralloc` in tp, xenoblade, and SHSM `dolphin_trk.c`. |
| `MetroTRK/dolphin_trk_glue` | `TRKLoadContext` (1 function, 136 bytes) | Restores an `OSContext`'s registers and branches to `TRK_InterruptHandler` with the vector in r3; an `asm` function with `nofralloc` in tp, xenoblade, and SHSM `dolphin_trk_glue.c`. |
| `MetroTRK/mpc_7xx_603e` | `TRKSaveExtended1Block`, `TRKRestoreExtended1Block` (2 functions, 808 bytes) | Bulk SPR/SR/BAT/GQR reads and writes into/from `gTRKCPUState` (`mfsr`/`mtsr`, `mfibat`/`mfdbat`, `stmw`/`lmw`); `asm` functions with `nofralloc` in tp and SHSM `mpc_7xx_603e.c`. |

### Header-level asm inlines (ORIGINAL-ASM)

Header-level `asm` inlines of the original: listed once, by header path and name; counted neither as matched nor as
open, and their callers are not R18 findings.

| header | helper | evidence |
|---|---|---|
| `include/revolution/os/OSFastCast.h` | `OSInitFastCast`, `__OSu16tof32`, `__OSf32tou8`, `__OSf32tou16`, `__OSf32tos16` | the SDK header `OSFastCast.h` (doldecomp/ogws, xbret/xenoblade; imported with SHSM's SDK header tree, `include/revolution/os/OSFastCast.h`): GQR set-up and quantised `psq_l`/`psq_st` casts; a GQR and a quantised load or store have no C spelling. Included by RenderWare's `vtxfmt.c`; the other callers (THP, HBM math and layout units) are not reconstructed yet. |
| `include/libs/bullet/src/LinearMath/btScalar.h` | `btSqrt` | Climax's Wii square root in Bullet's `btScalar.h` (in place of upstream's `sqrtf`): a `frsqrte` estimate, one Newton-Raphson step in single and one in double precision, then `y * (1/sqrt(y))`. The Final ELF keeps an out-of-line weak copy (`btSqrt(float)`, 0x48 bytes, in `game/System/Physics/BulletPhysics.cpp`), declared at `btScalar.h:234` with the DWARF locals `in_x`, `x`, `c_half`, `c_three`, `E`, `w0`, `w1`, `result` and one line per instruction; the Debug build has the same sequence; every Bullet unit inlines it. |
| `include/revolution/hbm/nw4hbm/math/arithmetic.h` | `FSelect` | sdk_2009's nw4hbm `arithmetic.h` helper (one `asm { fsel }`); called through `Rect::Normalize` from both `CalcRect` instances (`ut_TagProcessorBase`). |

## Listed inline-asm helpers (R18 original-helper exception; counted)

| unit | function | helper | evidence |
|---|---|---|---|
| `revolution/base/PPCArch` | `PPCMthid4` | two `asm { mtspr SPR_HID4, newhid4 }` statements | The RVL SDK `PPCArch.c` writes `PPCMthid4` as a C function (the H4A test, the `OSReport` errata message and the bit set are C) with the HID4 write as an `asm` statement in each branch; C cannot name HID4. Counted as C (user's ruling, 2026-11-16, special-purpose register moves). Source marker `// ASM-HELPER` at the function. |
| `revolution/gx/GXTransform` | `__GXSetProjection` | `static void WriteProjPS(const register f32 proj[6], register volatile void* dest)` | zeldaret/tp `GXTransform.c` has the helper with the same name, parameters and six paired-single moves (`psq_l` x3 from the matrix, `psq_st` x3 to the write-gather port); ogws has it too (`inline`, swapped parameters). C cannot name paired-single moves. The `asm` blocks are plain `asm` and the unit carries `#pragma optimizewithasm off` (SHSM ruling "GX rulings (lane 5)"). Counted. |
| `revolution/gx/GXTransform` | `GXSetProjectionv`, `GXGetViewportv` | `static void Copy6Floats(const register f32 src[6], register volatile f32* dest)` | tp's and ogws's helper: three paired-single copies. Same notes as `WriteProjPS`. |
| `revolution/gx/GXTransform` | `GXGetProjectionv` | `static void LoadProjPS(register f32* dest)` | PROVISIONAL. Only ogws has it, marked there "Fake inline": tp's `GXGetProjectionv` copies the six floats in C. Retail's release `GXGetProjectionv` does the copy with three `psq_l`/`psq_st` pairs off `__GXData`, which C does not compile to, so the paired-single code is the SDK's; the helper's name and shape are ogws's guess (open item below). |
| `revolution/gx/GXTransform` | `GXLoadPosMtxImm`, `GXLoadTexMtxImm` | `static void WriteMTXPS4x3(const register f32 mtx[3][4], register volatile f32* dest)` | tp's and ogws's helper (six `psq_l`, six `psq_st` to the port); two call sites. |
| `revolution/gx/GXTransform` | `GXLoadNrmMtxImm` | `static void WriteMTXPS3x3from3x4(const register f32 mtx[3][4], register volatile f32* dest)` | tp's helper (ogws lacks it): the 3x3 part of a 3x4 matrix as `psq_l`/`lfs` then `psq_st`/`stfs`. tp has no `const` on `mtx` and casts at the call; the `const` here is byte-neutral. |
| `revolution/gx/GXTransform` | `GXLoadNrmMtxImm3x3` | `static void WriteMTXPS3x3(const register f32 mtx[3][3], register volatile f32* dest)` | tp's and ogws's helper. |
| `revolution/gx/GXTransform` | `GXLoadTexMtxImm` | `static void WriteMTXPS4x2(const register f32 mtx[2][4], register volatile f32* dest)` | tp's and ogws's helper. |
| `revolution/gx/GXLight` | `GXLoadLightObjImm` | `static inline void PushLight(const register GXLightObj* lt_obj, register volatile void* dest)` | tp's text (`static inline`, register locals, three zero words, the colour, six paired singles) written as plain `asm`. ogws's equivalent `WriteLightObj` hard-codes r6 and is marked a fake match there; this version names every register. |
| `revolution/gx/GXInit` | `IsWriteGatherBufferEmpty` | `asm BOOL IsWriteGatherBufferEmpty(void)` | tp's whole `asm` function verbatim (`sync`, `mfspr r3, WPAR`, `andi.`); WPAR has no C spelling. Dead-stripped in retail: no address, counted nowhere (it would be ORIGINAL-ASM if a copy existed). Source marker `// ASM-HELPER` at the function. |
| `Runtime.PPCEABI.H/__init_cpp_exceptions` | `__init_cpp_exceptions` | `static inline char* GetR2(void)` | Reads the small-data base register `r2` via `asm { mr toc, r2 }`; C cannot name `r2`. Called only in `__init_cpp_exceptions`; ported from SHSM. Counted. |
| `revolution/hbm/nw4hbm/ut/ut_TagProcessorBase` | `CalcRect` (char and wchar_t instances) | `inline f32 FSelect(register f32 cond, register f32 ifPos, register f32 ifNeg)` (`include/revolution/hbm/nw4hbm/math/arithmetic.h`), through `Rect::Normalize` | sdk_2009's `nw4hbm/math/arithmetic.h` helper verbatim (one `asm { fsel }` on `register` floats). `Wii/1.0` has no single-precision `fsel` intrinsic (`__fsels` is undefined) and `__fsel` returns double (adds `frsp`). Source marker `// ASM-HELPER` at the function. |
| `libs/Spirit/Graphics/plugin/world/pipe/p2/gcn/gcmorph` | `_rxGCInstanceMorphUpdate` | `static void _rwDlV3dInterpPosGQRSetup(RpGameCubeVtxFmt* fmt, unsigned int* outSize)` and `static void _rwDlV3dInterpNormGQRSetup(RpGameCubeVtxFmt* fmt, unsigned int* outSize, int* outSkip)`, each one `asm { mtspr GQR6, gqr }` | Both helpers are functions of their own in the Gormiti Debug build (map: `RpWorld.a gcmorph.obj`; DWARF: their parameters, the `gqr` local and the conversion tables), inlined once each into `_rxGCInstanceMorphUpdate` in the Final build. The tables and the format logic are C; GQR6 has no C spelling (user's ruling, 2026-11-16, special-purpose register moves). Source marker `// ASM-HELPER` at each helper. |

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
| `btSubsimplexConvexCast::calcTimeOfImpact` | R17 | Bullet 2.74 `src/BulletCollision/NarrowPhaseCollision/btSubSimplexConvexCast.cpp`, verbatim: `bool hasResult` is set twice and never read (the Debug build's DWARF lists the local; the optimiser drops it in Final). Surviving lineage source (coordinator's ruling for lane 7). |
| `btGjkPairDetector::getClosestPoints` | R17 | Bullet 2.74 `src/BulletCollision/NarrowPhaseCollision/btGjkPairDetector.cpp`, verbatim: the empty `else { }` after `m_lastUsedMethod = 3`. Surviving lineage source. |
| `btConvexPlaneCollisionAlgorithm::processCollision` | R17 | Bullet 2.74 `src/BulletCollision/CollisionDispatch/btConvexPlaneCollisionAlgorithm.cpp`, verbatim: the never-read locals `hasCollision` and `planeConstant` (both in the Debug build's DWARF). Surviving lineage source. |
| `btDefaultCollisionConfiguration::btDefaultCollisionConfiguration` | R17 | Bullet 2.74 `src/BulletCollision/CollisionDispatch/btDefaultCollisionConfiguration.cpp`, verbatim: `int sl = sizeof(btConvexSeparatingDistanceUtil);`, never read (in the Debug build's DWARF). Surviving lineage source. |
| `dBoxBox2` | R17 | Bullet 2.74 `src/BulletCollision/CollisionDispatch/btBoxBoxDetector.cpp` (ODE's box-box test), verbatim: the column offsets `R1+0`, `R2+0`, written in parallel with `+1` and `+2`. Surviving lineage source. |
| `btQuantizedBvh::buildTree` | R17 | Bullet 2.74 `src/BulletCollision/BroadphaseCollision/btQuantizedBvh.cpp`, verbatim: an empty `else` block. Surviving lineage source. |
| `btQuantizedBvh::walkStacklessQuantizedTreeAgainstRay` | R2 | Bullet 2.74 `btQuantizedBvh.cpp`, verbatim: `extern btIDebugDraw* debugDrawerPtr;` inside the `#ifdef VISUALLY_ANALYZE_BVH` block, which this build does not compile. Surviving lineage source. |
| `btQuantizedBvh::walkStacklessQuantizedTree` | R2 | Bullet 2.74 `btQuantizedBvh.cpp`, verbatim: the same `extern btIDebugDraw* debugDrawerPtr;` inside `#ifdef VISUALLY_ANALYZE_BVH`, not compiled. Surviving lineage source. |
| `sortMaxDown` | R17 | Bullet 2.74 `src/BulletCollision/BroadphaseCollision/btAxisSweep3.h`, verbatim: `pHandlePrev->m_minEdges[axis]++;;` in `btAxisSweep3Internal::sortMaxDown` (a doubled semicolon). Surviving lineage source. |
| `btDbvtAabbMm::Classify` | R17 | Bullet trunk d4c36334 `src/BulletCollision/BroadphaseCollision/btDbvt.h`, verbatim: the `case (1+0+0):` style labels that spell out the sign bits. Surviving lineage source. |
| `Select` | R17, R18 | Bullet trunk d4c36334 `btDbvt.h`, verbatim: the `DBVT_IMPL_SSE` branch of `Select` (its `floats`/`ints` union locals and its `__asm` block). That branch is compiled only under `BT_USE_SSE && _WIN32`, and btScalar.h defines `BT_USE_SSE` only for MSVC and Apple i386, so no assembly reaches this build: the Wii build takes the generic C branch. Surviving lineage source. |
| `bt_plane_clip_polygon` | R17 | Bullet 2.74 `src/BulletCollision/Gimpact/btClipPolygon.h`, verbatim: the doubled `;;` after the `firstdist` initialiser. Surviving lineage source. |
| `bt_plane_clip_triangle` | R17 | Bullet 2.74 `src/BulletCollision/Gimpact/btClipPolygon.h`, verbatim: the doubled `;;` after the `firstdist` initialiser. Surviving lineage source. |
| `btAABB::collide_ray` | R17 | Bullet 2.74 `src/BulletCollision/Gimpact/btBoxCollision.h`, verbatim: the doubled `;;` after `get_center_extend(center,extents)`. Surviving lineage source. |
| `btSequentialImpulseConstraintSolver::solveGroupCacheFriendlySetup` | R17 | Bullet 2.74 `src/BulletDynamics/ConstraintSolver/btSequentialImpulseConstraintSolver.cpp`, verbatim: `colObj0`/`colObj1` assigned and never read (both in the Debug build's DWARF). Surviving lineage source. |
| `btConstraintSolver::prepareSolve` | R17 | Bullet 2.74 `src/BulletDynamics/ConstraintSolver/btConstraintSolver.h`, verbatim: the default body `{;}`. Surviving lineage source. |
| `btConstraintSolver::allSolved` | R17 | Bullet 2.74 `src/BulletDynamics/ConstraintSolver/btConstraintSolver.h`, verbatim: the default body `{;}`. Surviving lineage source. |
| `gContactBreakingThreshold` (file scope, `libs/bullet/src/BulletCollision/CollisionDispatch/btConvexConvexAlgorithm`) | R2 | Bullet 2.74 `src/BulletCollision/CollisionDispatch/btConvexConvexAlgorithm.cpp`, verbatim: `extern btScalar gContactBreakingThreshold;`, repeating the declaration in `btPersistentManifold.h`. Surviving lineage source. |
| `IPCReadReg`, `IPCWriteReg` | R17 | `__IPCRegs` is a hardware register block (`vu32`); evidence note at the declaration in `ipc/ipcMain.h`. As SHSM ruled. |
| `__OSStopAudioSystem`, `__OSUnhandledException` | R17 | `__DSPRegs`, `__DIRegs` and `__ACRRegs` are hardware register blocks (`vu16`/`vu32`); evidence notes at the declarations in `revolution/hardware.h`. As SHSM ruled. |
| `OSWaitSemaphore` (OSSemaphore) | R17 | `OSSemaphore.count` is `volatile s32`, the declaration of the OpenRVL header in doldecomp/brawl (`include/OpenRVL/include/revolution/OS/OSSemaphore.h`); retail reloads the count after the wait loop. As SHSM ruled (sdk-walls2). |
| `__OSCurrHeap`, `__OSLastInterruptTime`, `__OSLastInterrupt`, `__OSLastInterruptSrr0`, `RunQueueBits`, `Prepared`, `DVDLowIntType` (OSAlloc, OSInterrupt, OSThread, OSExec) | R17 | file-scope `volatile` objects written from interrupt or callback context (AGENTS.md `volatile` ruling (a)); each declaration carries its `// volatile:` evidence. |
| `ScreenReport` (OSFatal) | R14 [checked] | `goto new_line` back to the row set-up: tp has the same `goto`, ogws `goto new_line`; the bytes need the backward branch. As SHSM ruled. |
| `__OSInitPlayTime`, `__OSPlayTimeGetConsumption`, `__OSGetPlayTimeCurrent` (OSPlayTime) | `ASSERTMSG1(FALSE, "Failed: %d\n", rv);` | the SDK's release-disabled assertion in the ES-failure branches (tp's text); load-bearing, as SHSM ruled. |

## OS rulings (lane 5)

- **Per-object flags.** `OSFatal.c` is built with `-fp_contract off` (SHSM's ruling: `RGB2YUV`, inlined into `Halt`,
  has no fused multiply-adds in retail; both public references build the SDK with it). `OSNet.c` carries
  `-inline noauto` and stays `NonMatching`: with it all eight functions are exact, without it two are not, and the
  flag on that unit alone is a lever until evidence appears (SHSM, user's ruling of 2026-11-16).
- **Dec 2009 deltas against SHSM's Feb 2009 source, rebuilt from the bytes with zeldaret/tp (Aug 2010) where it has
  the text:** `OSExceptionInit`, `__OSCacheInit`, `L2GlobalInvalidate` and `__OSContextInit` call no `DBPrintf`
  (tp's non-`SDK_SEP2006` text; their strings are absent from retail `.data`); `OSExceptionInit` skips every vector
  when the debugger is present, without `__DBIsExceptionMarked`. `OSInit` takes the arena base from
  `OSRoundUp32B(_db_stack_addr)` and MEM1's default top from a constant (0x81700000) in tp's local form: the Final
  map lists `_db_stack_addr` among the linker-generated symbols and no `__ArenaLo`/`__ArenaHi` (the generated
  `ldscript.lcf` defines both; source naming `__ArenaLo` would link to 0x80771080, not retail's 0x80771078). OS.c's
  `.sbss` order (`OSExceptionTable`, `AreWeInitialized`, `ZeroPS`, `ZeroF`) is tp's declaration order.
  `__OSLaunchNextFirmware` checks each DVDLow wait through tp's `CheckDVDLowIntType` switch (static and inlined:
  the Final map does not list it) and passes this SDK's ES line numbers (1037, 1046, 1055, 1071). `__start` calls
  `__init_data` before `__init_hardware`, calls no `DBInit`, and flushes each cleared `.bss` section through the new
  `__my_flush_cache`. `OSReboot` has the public `OSSetSaveRegion`/`OSGetSaveRegion`/`OSGetSavedRegion` (tp's names
  and bodies; the Final map lists the three, two of them `UNUSED`). OSFont's `Zenkaku2Code` has 1221 entries (the
  ELF symbol size 0x98A, tp's table), three fewer than SHSM's.
- **Embedded line numbers.** OS.c's `CheckTargets`/`CheckFirmare` `OSPanic` calls (1160, 1178, 1243) and OSExec's
  ES reports use `#line N` before the statement with `__LINE__`, N from the target constant (the SDK has no DWARF to
  confirm it).
- **`OSCalcCRC32` (OSCrc; not in the public references, rebuilt from the bytes).** A nibble-table CRC-32 over a
  `while (length--)` loop. The parameter types come from the mangled owner of the function-local table
  (`@LOCAL@OSCalcCRC32__FPCvUl@crc32_table`); the dead-stripped `OSCalcCRC16` and its table are not written (no
  reference text, no surviving data).
- **Split corrections for the linked os units.** `OS` (`OSInit`), `OSThread` (`__OSThreadInit`) and `__start`
  (`__init_registers`) relocate against the linker-generated `_db_stack_addr` and `_stack_addr` (0x80771078 and
  0x8076F078 in the Final map's "Linker generated symbols", past the last section, so dtk's analysis left bare
  immediates): `config.yml` `add_relocations` names them at each site (and at MetroTRK's two `InitMetroTRK` loads),
  and `block_relocations` drops the `gTRKInterruptVectorTable` pair dtk read into `OSInit`'s shared 0x8000 high half
  and literal 0x80004000 (tp's and ogws's `arenaLo = (void*)0x80004000`). `OSPlayTime`'s `.bss` split ends at
  0x806E0610, its only object `__OSExpireAlarm`; the 0x30 after it is dvd.o's alignment (SHSM's split does the same).
- **Parked units and why.** `OSExec`: code exact, but retail `.data` holds the strings of
  nine dead-stripped functions (`__OSLaunchDisk`, `OSLaunchDiskl`, `ExecCommon`/`OSExecl`, `__OSLaunchPartition`
  and others; the map lists them `UNUSED`), for which no reference has text, and the live `"2004/02/01"` sits after
  them.

## EXIBios `-schedule off` (ruling)

`revolution/exi/EXIBios.c` is built with `extra_cflags=["-schedule off"]`; `EXIUart`, `EXICommon` and the SI units
use the plain SDK profile. Accepted as an original per-file build setting, not a lever: with scheduling on, 18 of
the 19 EXIBios functions break in SHSM's build of the same code (47.7% to 77.5%; only `EXIImmEx` stays 100%),
including the one-statement `UnlockedHandler` (`EXIGetID(chan, 0, &id)`): retail keeps `stw r0, 0x14(r1)` before
`li r4, 0`, and no source spelling moves a prologue store against a parameter move in a one-call body.
doldecomp/ogws builds the same file the same way (`Object(Matching, "revolution/EXI/EXIBios.c",
extra_cflags=["-schedule off"])`), the only per-file flag among its EXI/SI units.

## GX, VI and DVD rulings (lane 5)

Ports of SHSM's `revolution/gx` (14 units, 178 functions), `revolution/vi` (3 units, 42) and `revolution/dvd` (8 units,
118), rebuilt against this game's Dec 2009 bytes (banners `GX 15:58:19`, `VI 15:58:44`, `DVD 15:55:57`, build
`0x4302_145`). Every function present in retail is exact under `match.exe`. SHSM's rulings carry over unchanged unless
a paragraph says otherwise.

- **Per-object flags.** The 14 GX units are built with `cflags_gx` = `-fp_contract off` (SHSM's ruling: no fused
  multiply-adds in the GX float code; tp and ogws build the SDK with it). vi and dvd use the plain SDK profile.
- **GX: `GX_XF_LOAD_REGS(size, addr)`.** ogws's macro (`cmd = 0; cmd |= addr; cmd |= size << 16;`) in `gx/__gx.h`:
  retail computes the slot address after the opcode byte store, which tp's single expression does not give.
- **GX: const object parameters (2009 SDK).** `GXSetCPUFifo`, `GXSetGPFifo`, `GXLoadTexObjPreLoaded`, `GXLoadTlut`
  and `GXInvalidateTexRegion` take const pointers (mscharged R4QK01 and Petari); MWCC gives a pointer-to-const
  parameter its own alias object, which moves loads past stores. Exact here with them (SHSM's ruling).
- **GX: asm helpers and `#pragma optimizewithasm off`.** The inline-asm helpers are listed above. They are written as
  plain `asm` blocks; `GXTransform.c` carries `#pragma optimizewithasm off` (SMGCommunity/Petari and
  koopthekoopa/wii-ipl `GXTransform.c`), so a function that expands one is not IR-optimised and `GXLoadTexMtxImm` keeps
  its two-armed selections (SHSM, "SDK wall rulings"). `__GXSetProjection` has no `wgpipe` temporary.
- **GX: `GXSetTexCoordCylWrap` (0x803BB2E0, 0x64 bytes) is live here.** SHSM's link dropped it; this game keeps it, so
  its body (zeldaret/tp `GXTexture.c`, the `GXSetTexCoordBias` shape with bit 17) carries this game's address.
- **GX: line arguments of no-op asserts.** `SET_REG_FIELD`, `ASSERTMSGLINE` and `CHECK_*` discard their line number in
  release, so every spelling is byte-neutral. The ported text still has `__LINE__` in many of them (free-tier open
  item below); the convention is tp's literal line number.
- **`math.h`.** New minimal `include/math.h` (`sqrtf`, `sinf`, `cosf`, ...): GXLight and GXPixel call `sqrtf`/`cosf`.
  Retail `GXInitLightSpot` calls `cos` and rounds with `frsp`, which is what MSL's inline `cosf` compiles to. MSL owns
  the header; extend it from MSL's real text when MSL math is reconstructed.
- **GX: reader-test sample (counted).** `GXInit`, `__GXInitGX`, `GXSetVtxDesc`, `GXSetVtxAttrFmt`, `__GXSetDirtyState`,
  `GXSetCullMode`, `GXSetTevColorIn`, `GXSetBlendMode`, `GXCopyDisp`, `GXPixModeSync` and `GXCallDisplayList` read as
  tp's text with named registers and macros (SHSM's review); `GXCallDisplayList`'s `*(u32*)&__GXData->vNumNot` is a
  pun on a named member, tp's text.
- **DVD: line numbers in the release panics.** The `DVD_ASSERTMSGLINE` checks stay in release; this build's lines are
  1093 (`DVDChangeDisk`, SHSM's 1090), and in `dvdfs.c` 452 (`DVDConvertPathToEntrynum`'s 8.3 report, tp's 443) and
  845/851 (`DVDReadAsyncPrio`, tp's 823/829). The dead-stripped `DVDRead` and `DVDSeek` checks carry the same +22 shift
  as `DVDReadAsyncPrio`; their lines reach no retail byte.
- **DVD: `entryToPath` (0x803A1230, 0x114 bytes) and `DVDOpen` (0x803A10E0, 0x120).** SHSM's `entryToPath` read the
  parent from the entry (464 bytes, inlined into `DVDOpen`: 692 bytes). Retail searches backwards for the parent of a
  file entry (the nearest directory before it whose end lies past it) and reads it from the entry only for a
  directory: zeldaret/tp's `entryToPath`, which compiles to retail's 0x114 bytes with `myStrncpy` inlined. `DVDOpen`
  then calls it out of line, with `DVDGetCurrentDir` and `DVDConvertEntrynumToPath` inlined (exact).
- **DVD: `static volatile BOOL ResetRequired`, `BB2` and `CurrDiskID` 32-byte aligned, `__DVDLayoutFormat` `vu32`,
  `StampIntType` inline.** SHSM's rulings (volatile with the evidence note; the aligned DMA targets turn the IR
  optimiser off for the functions that touch them); the bytes here agree.
- **dvd_broadway.c: dead-stripped bodies.** 20 functions the link dropped keep their bodies from xbret/xenoblade and
  PrimeDecomp/sdk because retail `.data` still holds their strings; marked `// no copy in retail (dead-stripped)`.
  The built `.data` layout matches.
- **dvdFatal.c, dvdDeviceError.c: Shift-JIS text.** The Japanese messages are UTF-8 in the source and converted by
  `sjiswrap` (rule `mwcc_sjis` in build.ninja). `match.exe` looks for `build/tools/sjiswrap.exe`, which the build does
  not create (the binary is `tools/bin/sjiswrap.exe`): without a copy there the units show a `.data` size mismatch.
- **VI.** `__VIInit`'s `volatile u32 a` delay-loop counter carries its `// volatile:` note (AGENTS.md profile row).
  `VISetCGMS` (dead-stripped; only its report string and `__FILE__` survive in `.data`) has an unknown placeholder
  line. vi3in1's `gammaSet[10]` holds the halfwords 0x8000 and 0xA000 at `gammaSet+0x170` (0x805A4760); dtk took that
  word for a pointer into `.text` (`UpdateControllerHighlighting+0x198`), so `gatecheck layout` reports a relocation
  difference there; the built bytes are identical. SHSM's equivalent is a `block_relocations` entry in its dtk config.
- **Invented names (R7).** `VISetTimeToDimming`, `VIDisplayState` (tp `SomeVIStruct`), vi.c's `VI_DIM_*`,
  `VI_DVD_STOP_*`, `VI_DI_*`, `VI_VERT_COUNT`/`VI_HORIZ_COUNT`, `U32_MAX`, `VI_FBB_*`; `__OSDiscLayers` (0x8000319C),
  dvdDeviceError's `DVD_DEVERR_*` and `DVD_REPORTKEY_RPC_STATE`; marked at the code.
- **Dead-stripped in this link, kept from the reference (`// no copy in retail`, not counted).** Every `EXTRA not in
  retail` function of these units, including `GXGetGPStatus`, `GXGetFifoBase`, `GXInitXfRasMetric`,
  `GXReadXfRasMetric`, `VIGetScanMode`, `VISetGamma` and `DVDCheckDiskAsync`, which SHSM's link kept and this one
  dropped.

## AX, MEM, IPC, SC and FS rulings (lane 5)

Ports of SHSM's `revolution/ax` (10 units), `revolution/mem` (4), `revolution/ipc` (4), `revolution/sc` (3) and
`revolution/fs` (1), rebuilt against this game's Dec 2009 bytes (banners `AX 15:55:44`, `SC 15:59:09`, build
`0x4302_145`). SHSM's rulings for these units carry over unless a paragraph says otherwise.

- **`-fp_contract off` on AXVPB (accepted, SHSM ruling).** `AXGetLpfCoefs` (`rf31 * rf31 - 1.0f`) has no `fmsubs` in
  retail; ogws and tp build the RVL SDK with `-fp_contract off`. Per object, as for OSFatal and KPAD. No other AX, MEM,
  IPC, SC or FS unit has a per-object flag.
- **`#pragma dont_inline on`/`reset` around `__AXDepopFadeMain` and `__AXDepopFadeRmt` (accepted, PROVISIONAL, SHSM
  ruling).** Retail calls the two fades out of line, 20 times from `__AXPrintStudio`; with the SDK's `-inline auto` all
  20 calls inline. A build decision about the inline set, not code (ogws uses `DECOMP_DONT_INLINE` on the same two
  functions); scoped to exactly the functions retail keeps out of line.
- **`AXSetVoiceAdpcm`'s ten hand-unrolled word copies, `AXGetLpfCoefs`'s `(f32)cos(...)` (pass the reader test, SHSM
  ruling).** ogws writes the sibling `AXSetVoiceAddr` the same way; the structure assignment scores 71.9% here and
  `cosf` reorders the `.sdata2` constants. Comments at the code.
- **DSPCode's microcode bytes (accepted; data, not code).** `axDspSlave` is the DSP slave program image copied to the
  DSP and never executed by the PowerPC: a byte array (R24 generated material), not an assembly body, so R18 does not
  apply. The bytes are byte-identical to this game's image (compared against `GormitiFinal.elf`), as are
  `__AXCompressorDefaultTable` (AXComp) and the three vectors.
- **Bare pointer tests in AXOut and AXAux (SHSM ruling).** `if (__AXUserFrameCallback)`, `if (current)` and AXAux's
  `!= 0` callback tests differ from ogws's `!= NULL`, which changes the bytes; kept for the bytes, commented.
- **`ISFS_FREE` (reader test passed, SHSM ruling).** Every fs.c exit path tests `blCtxt != 0` and then frees through a
  macro that tests again; retail performs both tests. tp open-codes the nested pair with the note that the original had
  a macro that already did the NULL check.
- **This SDK drop is the later one (zeldaret/tp `SDK_AUG2010` text).** `ipcclt` keeps 48 queued responses
  (`RESPONSE_REQ_BUF_LEN` 0x30, `__responses` is 0xD0 bytes) and 0x40 request buffers (`IPC_BUF_CNT`), where SHSM's
  Feb 2009 build has 16 and 0x20; `IPCCltReInit`, the relaunch bookkeeping of `IOS_IoctlvReboot` and `__timeout_alarm`
  are tp's `SDK_AUG2010` text. `ipcProfile` is tp's `SDK_AUG2010` request table (96 requests, a copy of every queued
  request, start times and the paths of open handles): `IPCiProfQueueReq` and `IPCiProfReply` now call the separate
  `AddReqInfo`/`DelReqInfo`. `DelReqInfo` compares `req->handle` with the saved `cmd`, tp's text, kept for the bytes.
  `scsystem` has the 38th item id `SC_ITEM_ID_MOTION_PLUS_MOVIE` (`"MPLS.MOVIE"`) before `IPL.TID`, as tp. SHSM's
  `ParseConfBuf` ruling (`2 * (SC_ITEM_ID_MAX_PLUS1 - 1)`, an off-by-one kept and commented) does not apply: retail
  here is `2 * SC_ITEM_ID_MAX_PLUS1`, tp's text.
- **Reconstructed from the bytes (no reference text).** `AXInitSpecifyMem` and `__AXVPBInitSpecifyMem` (AX.c, AXVPB.c:
  the same init chain as `AXInit` over a caller-supplied, 32-byte aligned voice buffer;
  at 0x803AEFA0 and 0x803B1ED0), `AXSetCompressor` and `AXGetMasterVolume` (AXCL, one-word accessors named after
  `AXSetMasterVolume`), `MEMGetTotalFreeSizeForExpHeap` and `MEMGetAllocatableSizeForExpHeapEx` (the second is in
  ogws; the first is not in any reference), `SCGetSimpleAddressRegionIdHi` (`SCSimpleAddress` and the checks on its id
  are invented from the asm, PROVISIONAL; the checks agree with freeqaz/rb3's `SCGetSimpleAddressID` and
  `SCGetSimpleAddressRegionIdHi`, and the target's re-tested TRUE/FALSE result shows them as one inlined helper, here
  the static `SCGetSimpleAddress`, an invented name). `ISFS_CreateDir` and `SCGetEuRgb60Mode`/`SCGetProgressiveMode` are tp's
  text; `SCGetBtCmpDevInfoArray`/`SCSetBtCmpDevInfoArray` take this link's map names (SHSM named them
  `...CmpDeviceInfoArray`, unverified there) and `__AXCompressorDefaultTable` is the map's name for SHSM's
  `__AXCompressorTable` table (the `.sbss` pointer now carries the name `__AXCompressorTable`).
- **No retail copy (dead-stripped, or inlined into callers), kept from the reference (marked `// no copy in retail`, not counted).** MEM:
  `MEMiFinalizeHeap`, `MEMRemoveListObject`, `MEMDestroyExpHeap`. AX: `AXInitEx` (inlined into `AXInit`),
  `__AXInitVoiceStacks`, `__AXPopFreeStack`, `__AXPopCallbackStack`, `__AXPushStackHead`,
  `__AXPopStackFromBottom`, `AXSetVoicePriority`, `AXGetAuxBCallback`, `AXGetAuxCCallback`, `AXRmtGetSamplesLeft`,
  `__AXDumpVPB`. FS: `ISFS_Rename`, `ISFS_GetUsage`.
- **Invented names (R7), SHSM's record:** `__AXAllocQuit`, `__AXAuxQuit`, `__AXClQuit`, `__AXOutQuit`, `__AXVPBQuit`,
  `__AXSPBQuit` (no reference has an `AXQuit` chain; `AXQuit`'s call order mirrors the init functions) and
  `AXPROFILE.unk_0x34`. `ISFS_GetUsageAsync` is absent from tp (named after the `ISFS_xxxAsync` pairs; the map has the
  name), as are the `ES_IOCTL_*` constants. `SC_PRODUCT_INFO_ADDR`/`_SIZE` (scsystem) are invented. The names
  `__AXCompressorReleaseFrames` and `__AXCompressorTable` (`.sbss`) are the map's.

## AXFX and NAND rulings (lane 5)

Ports of SHSM's `revolution/axfx` (7 units) and `revolution/nand` (5 units), plus `NANDErrorMessage` from zeldaret/tp
(no SHSM copy), rebuilt against this game's Dec 2009 bytes (NAND banner `Dec 11 2009 15:59:08`, build `0x4302_145`).
SHSM's sdk-axfx and sdk-nand-2 rulings carry over unless a paragraph says otherwise.

- **`-fp_contract off` on `AXFXReverbHiExp`, `AXFXReverbHiExpDpl2`, `AXFXReverbStdExp` (SHSM ruling).** Per object; the
  three thin reverb units and `AXFXHooks` have no float arithmetic.
- **`powf` in the comb coefficients (SHSM ruling).** MSL's inline `powf` wrapper (`include/math.h`) creates the Exp
  units' `.sdata2` constants in retail's order; tp's `pow(10.0f, ...)` puts the 10.0 double ahead of -3.0f.
- **`AXFXReverbStdExpCallback` (SHSM ruling, sdk-axfx-2).** No public source; the HiExp text with two combs and two
  allpasses written out, delay positions read into locals per sample, six written-out position updates, the comb lines
  indexed through `reverb->combLine[ch][n]`. Identical here.
- **`AXFX*GetMemSize` of the Exp units (accepted as authentic, body PROVISIONAL, SHSM ruling).** Their 32000.0f is the
  first constant of each Exp pool, which Init cannot put first. This game's Final map lists them `UNUSED` at 0x88
  (`AXFXReverbHiExpGetMemSize`), 0x8C (`...Dpl2`) and 0x60 (`AXFXReverbStdExpGetMemSize`); the bodies compile to 0x8C,
  0x94 and 0x68, so they are not the original text in every detail. Marked `// no copy in retail (dead-stripped)`;
  not counted.
- **Dead-stripped, kept from doldecomp/ogws (marked, not counted):** `AXFXReverbHiGetMemSize`, `AXFXReverbHiSettings`,
  `AXFXReverbHiGetMemSizeDpl2`, `AXFXReverbHiSettingsDpl2`; they compile to the map's `UNUSED` sizes (0xC, 0x64). Not
  reconstructed (no reference text, no data of their own): `AXFXReverbHiExpSettings[Dpl2]`,
  `AXFXReverbHiExpSettingsUpdate[Dpl2]`, `AXFXReverbStdGetMemSize`, `AXFXReverbStdSettings`, `AXFXReverbStdExpSettings`,
  `AXFXReverbStdExpSettingsUpdate` (declared only where a kept body calls them).
- **Std names confirmed.** This game's map names the objects `AXFXReverbStd.o` and `AXFXReverbStdExp.o` and every
  function in them (SHSM's invented `AXFXReverbStd*`/`AXFXReverbStdExp*` names, `GetMemSize` included, are the map's);
  SHSM's "unit name unconfirmed" item is closed here. Still invented: the types `AXFX_REVERBSTD`, `AXFX_REVERBSTD_EXP`
  (layout from the asm) and `AXFX_BUS_DPL2`. ogws's Dpl2 offsets stay corrected as in SHSM.
- **NAND compiler: `Wii/1.1` per object (accepted, PROVISIONAL).** `NANDErrorMessage`'s `__NANDShowErrorMessage`
  matches only under `Wii/1.1` and later (`flagsweep`: `Wii/1.0`, `1.0a`, `1.0RC1` and `0x4201_127` leave the
  message lookup's u8 index narrowed after each skip, 8 rows). The other five NAND units match under every `Wii/`
  version, so the six objects take `mw_version="Wii/1.1"` as one library build; `0x4302_145` in the banner is not
  the compiler that built this object.
- **This NAND is tp's later revision.** `nandConvertErrorCode` logs through `nandLoggingCallback` with the error code and
  calls `__NANDPrintErrorMessage` for the six user-visible errors; `NANDInit` calls `NANDSetAutoErrorMessaging(TRUE)`;
  `NANDLoggingAddMessageAsync` takes the error code and keeps an unknown one in `s_err`; `nandCreate` and
  `nandCreateDir` check the name with `nandCheckPathName` (and are therefore no longer inlined); `nandIsRelativePath`
  is global (nand.c calls it). Statics per the map's local symbols: `nandComposePerm`, `nandSafeOpenAsync`,
  `nandReadOpenCallback`, `nandSafeCloseAsync`, `nandCheckPathName`, `__NANDShowErrorMessage`, the error-message
  tables. Comments at the code.
- **`nandCheckPathName` (tp's text, two types from retail).** `len` is `u32` (retail addresses `absNewPath[len - 1]`
  from `absNewPath - 1`) and `nandCheckCharacter` takes `const char` (the inlined character is sign-extended at the
  comparison); with tp's `int len` and `char` the function is 93.5%. The Debug build's out-of-line copies
  (`nandCheckPathName` 0x164, `nandCheckCharacter` 0x80 bytes) agree: this text at `-O0` gives their compares and
  their `absNewPath[len - 1]` addressing (not compared byte for byte).
- **`__NANDSetErrorMessageList`'s skip is `i += 7`** (tp: `i = i + 7`, which under `Wii/1.1` narrows i at once); the
  table's row type is named `NANDErrorMessageEntry` (tp's struct is unnamed; name invented), tp's `var_r30` is `wasOn`
  (invented). The Latin-1 and Shift-JIS message texts are tp's UTF-8 spelling, converted by sjiswrap; retail's `.data`
  is byte-identical.
- **`nandSafeOpen` keeps tp's redundant tail tests** (`ret = 0` after a successful seek, `if (ret == 0)` around the
  mark): with them the stripped body compiles to the map's 0x3A8 (SHSM's simplified tail: 0x3A4).
- **Reconstructed from the bytes (no reference text):** `NANDSimpleSafeCancelAsync` (0x803C4480; an empty
  `ISFS_ReadDirAsync` of `/` into the function-local `s_dmy` only to get an ISFS completion) and
  `nandSimpleSafeCancelCallback` (0x803C4510; read files close their descriptor, write files are unwound from their
  stage; a failed step is reported and the walk continues, as in retail). `NAND_CANCEL_STAGE_KEEP` (0x40) is invented.
- **Names from this game's map (SHSM had them invented):** `NANDCreateAsync`, `NANDCreateDirAsync`, `NANDCheckAsync`,
  `NANDSimpleSafeOpenAsync`, `NANDSimpleSafeCloseAsync`; SHSM's invented `NANDGetFreeSpace` is the map's
  `NANDGetAvailableArea` (`UNUSED`, 0x11C, after `NANDCheck`). Still invented (SHSM's record): `NAND_ISFS_ERROR_BASE`,
  `NAND_SHUTDOWN_EVENT` (NANDCore), `NAND_STATE_CHECK`, `NAND_STATE_FREE_SPACE`, `NAND_HOME_MAX_*`, `NAND_USER_MAX_*`,
  `NAND_USAGE_UNKNOWN` (NANDCheck), `NAND_SIMPLE_SAFE_BLOCK_SIZE` (NANDOpenClose).
- **Dead-stripped, kept (marked, not counted); each listed one compiles to its map `UNUSED` size:** nand.c `NANDCreate`,
  `NANDPrivateCreateDir` (tp), `NANDCreateDirAsync` (modelled on `NANDPrivateCreateDirAsync`); NANDOpenClose
  `NANDSimpleSafeOpen`, `nandSafeOpen`, `NANDSimpleSafeClose`, `nandSafeClose` (their strings sit first in the unit's
  data), `nandCopy` (inlined into `nandSafeOpen`, no map entry); NANDCore `nandReportErrorCode` (global, every call
  inlined; 4 bytes);
  NANDCheck `nandCalcUsage`, `NANDCheck` (tp), `NANDGetAvailableArea` (modelled on `nandUserAreaCallback`).
- **OS header request (SHSM, still open):** NANDCore spells the power-off shutdown event `NAND_SHUTDOWN_EVENT 2`; the OS
  owner should export tp's `OS_SD_EVENT_*` constants in `revolution/os/OSReset.h`.

## MTX, SP, WENC, NdevExi2A and MIX rulings (lane 5)

Ports of zeldaret/tp's `revolution/mtx` (`mtx.c`, `mtxvec.c`, `mtx44.c`) and `dolphin/sp/sp.c`, doldecomp/ogws's
`WENC/wenc.c`, and SHSM's `revolution/NdevExi2AD` (2 units) and `revolution/mix` (`mix.c`, `mix_rmt.c` as our
`remote.c`), against this game's Dec 2009 bytes. The Final map names every object (`mtx.a mtx.o`, `sp.a sp.o`,
`wenc.a wenc.o`, `NdevExi2A.a DebuggerDriver.o`/`exi2.o`, `mix.a mix.o`/`remote.o`) and lists the dead-stripped
functions of each; SDK C units keep the reference's bodies for them, marked `// no copy in retail`.

- **MTX (tp text, the whole unit list in the map's order).** tp's `mtx44.c` is a later revision: this link's
  `mtx44.o` ends at `PSMTX44Transpose` and has no `mtxUnit` table, so the port stops there. `C_MTXOrtho` (mtx44) is
  exact. `PSMTXRotRad` needs MSL's inline `sinf` (`(float)sin(x)`: `bl sin` then `frsp`), which main's
  `include/math.h` defines; every mtx.c function is exact. Both units stay parked: the checker reports R18 in the dead-stripped asm-block bodies (`PSMTXConcatArray`, `PSMTXTranspose`, `PSMTXRotAxisRad`, `PSMTXQuat`, `PSMTXReflect`, `PSMTX44Identity`), which have no ledger row, and on `PSMTXRotRad` (below); open for a ruling. The dead-stripped `C_MTXPerspective`
  and `C_MTXLightPerspective` use main's inline `tanf`. The checker also reports
  `PSMTXRotRad` as R18 ("inline-asm helper `PSMTXRotTrig` called only here"): `PSMTXRotTrig` is a public SDK function
  with an address of its own, not a helper; a checker false positive to fix when the R18 ruling above is made.
- **SP (tp's GameCube text).** `SPPrepareSound`'s voice-sync masks are the Wii AX bits (`AX_PBSYNC_ADDR |
  AX_PBSYNC_ADPCM | AX_PBSYNC_SRC`, plus `AX_PBSYNC_ADPCM_LOOP` for the looped ADPCM case: 0x18400, 0x58400), where tp
  has the GameCube values (0x61000, 0x161000); the dead-stripped `SPPrepareEnd` takes `AX_PBSYNC_LOOP_FLAG |
  AX_PBSYNC_END_ADDR` (tp 0xA000), by the same translation, unconfirmed.
- **WENC `GC/3.0a5.2` (per object, PROVISIONAL).** ogws's text matches only under `GC/3.0a5.2` (every `Wii/` version
  53 or 54 differing rows, `GC/3.0a3`..`GC/3.0a5` 49 rows and two relocations); the map gives `WENCGetEncodeData`
  4-byte alignment, as the GC compilers emit. `WENCInfo` takes ogws's members.
- **NdevExi2A `GC/3.0a5` with the SDK flags (per object).** Every function of this game's library is 4-byte aligned
  and inlines `__EXI2Select`, `__EXI2Deselect`, `__EXI2Sync`, `__EXISwap32` and the mailbox helpers; SHSM's text is
  exact under `GC/3.0a5` with the RVL SDK profile (`-O4,p -inline auto -ipa file`), not with SHSM's `-O0 -inline off`
  (which gives SHSM's sizes). `__DBMtrHandler`, `__DBIntrHandler` and `__EXI2Imm` are local in this map, so they are
  `static` (and `__EXI2Imm` left `exi2.h`). `DebuggerDriver`'s `.sbss` order (`__DBMtrCallback` .. `__DBRecvDataSize`)
  and its `.sdata` `l_byOffsetCounter` were checked against symbols.txt.
- **Split ends of `wenc.c` and `exi2.c`.** Both are GC-compiled objects followed by a 16-aligned one, and their
  splits.txt `.text` ends included the alignment fill that the map gives to the next object (`*fill*` before
  `esp.o` and `usb.o`), so `match --data` reports the layout 4 and 8 bytes short although every function is exact.
  The ends are moved to the last function's end (0x803C879C, 0x80503EF8), as for `bte/sdp_utils.c`; this needs a
  re-split before the units can flip.
- **MIX (SHSM's ruling, adapted).** The map confirms SHSM's split: `mix.a` holds `mix.o` and `remote.o`, so the
  "unit name unconfirmed" note is gone. Our map names SHSM's invented `__MIXUpdateRmtChannel` and
  `__MIXResetRmtChannel` `__MIXRmtUpdateSettings` and `__MIXRmtResetChannel`, the init flag `__init`, and puts
  `__s_MIXRmtChannel` (global, `.bss`) and `__MIXRmtChannel` (`.sbss`) in `remote.o`. `MIXInitSpecifyMem` (SHSM lacks
  it; no public source) is modelled on `MIXInit` with the caller's memory holding the `MIXChannel` table followed by
  the `MIXRmtChannel` table; its `!AXIsInit() || mem == NULL` early return is the form the bytes take. Still
  invented: the `MIXRmtChannel` type and field names, the `MIX_MODE_*`, `MIX_FLAG_*`, `MIX_CTRL_*`,
  `MIX_RMT_MODE_*` and `MIX_MAX_VOICES` macros, `MIXSetAuxC`'s and the `auxC`/`vC*` field names. The dead-stripped
  MIX functions the map lists (`MIXGetSoundMode`, `MIXAdjustInput` .. `MIXGetFader`, `MIXRmtAux*`, `MIXRmtSetAux` ..
  `MIXRmtGetFader`) are not written yet (tp has the GameCube `MIX*` ones; the remote ones have no reference text).
  mix's `.sbss` order (`__MIXChannel`, `__init`, `__MIXMaxVoices`, `__MIXSoundMode`) was checked against symbols.txt.

## WPAD and WUD rulings (lane 5: WUD, WUDHidHost, WPADEncrypt, WPADMem, lint)

Ports of SHSM's `revolution/wud/WUD.c`, `wud/WUDHidHost.c`, `wpad/WPADEncrypt.c` and `wpad/WPADMem.c` (from
yannicksuter/mscharged-decomp R4QK01) to our `revolution/wpad/` unit paths, against this game's Dec 2009 bytes, with
zeldaret/tp's `SDK_AUG2010` variants where this drop follows them. `lint.c` has no public text and is rebuilt from the
bytes. SHSM's sdk-wpad-3 rulings carry over unless a paragraph says otherwise.

- **No debug printer in this drop.** None of the three link maps has `DEBUGPrint` or `WUD_DEBUGPrint` (no
  `debug_msg` object): the call sites are gone from the source with the printer, which accounts for most of the size
  differences against SHSM (`App_MEMalloc` 20 bytes against 80, `WPADiCreateKey` 1496 against 1776). The ports drop
  every print; WUDHidHost keeps them as `#define DEBUGPrint(...) ((void)0)`.
- **WUD renames.** Every WUD function with a retail copy takes the Final map's `__wud*` name and the statics its `_wud*`
  names (`SyncHandler` is `__wudSyncHandler`, `WUDSecurityCallback` is `__wudSecurityEventStackCallback`, the map's
  `__wudPowerMangeEventStackCallback` spelling kept); inlined helpers take the Debug map's names (`GormitiDebug.MAP`,
  `wpadD.a WUD.o`). The control block is `__rvl_wudcb` (tp's later name). `__wudProcSyncEvent` and
  `__wudProcDeleteEvent` are paired with the reference's `WUDiAutoSync` and `WUDiDeleteAllLinkKeys` by position only
  (marked unconfirmed at the code). Fifteen reference `WUDi*` globals the Final map lacks are statics here; their
  `wud.h` declarations were removed (no other user).
- **WUD init sequence (delta, from the bytes).** This drop adds an init state that polls `BTA_DmIsDeviceUp` with a
  frame counter (`WUD_STATE_INIT_WAIT_FOR_DEVICE_UP` = 1, the inlined `__wudInitWaitForDeviceUp`; the init states
  after it are renumbered) and a `u8` at control-block offset 0x748 (`waitDeviceUpFrames`, name invented); `WUDInit`
  sets both. `waitStartSearchFrames` is an `s8` at 0x749. `__wudSyncHandler`'s switch has an explicit empty
  `case WUD_STATE_SYNC_9`. The `OSPanic` line numbers (2745, 5387, 5544) are written with `#line` (embedded line
  numbers ruling).
- **WUD.c dead functions (SHSM's ruling).** Reference functions the Final map lists `UNUSED` in WUD.o
  (`WUDGetAllocatedMemSize`, `WUDSetClearDeviceCallback`, `WUDStartSyncDevice`, `WUDStartSyncSimple`,
  `WUDStartSyncSpDevice`, `WUDStartClearDevice`, `WUDGetConnectable`, `_WUDEnableTestMode`, `_WUDStartSyncDevice`,
  `_WUDDeleteStoredDevice`, `WUDRegisterDevice`, `WUDiGetQueueSizeForHandle`, `WUDiGetNotAckNumForHandle`) keep the
  reference bodies, marked `// no copy in retail`. `UNUSED` functions no reference has (`WUDRegisterWbcBuf`,
  `WUDSetSyncDeviceCallback`, `_WUDGetHostAddr` and others) are not written.
- **`WPADControlBlock` is tp's `SDK_AUG2010` layout** (0xBE0 bytes; `__rvl_wpadcb` is 0x2F80, `__rvl_p_wpadcb` points
  at it; `key`/`ft`/`sb` at 0xB0C/0xB1C/0xB24, `extState` 0xB85, `memBlock` 0xB8C, from the WPADEncrypt and WPADMem
  bytes). SHSM's member names are kept, tp's added; members no unit has read yet are `field_0x...`. The SHSM externs
  `_wpd`/`_wpdcb` (no such symbols here) were replaced by `__rvl_wpadcb`/`__rvl_p_wpadcb`. `WPADDevConfig` is 0x30
  bytes; `WPAD_NZFILTER_MPLS` and the Motion Plus config types were added.
- **`WPADWriteExtReg` takes the device select (delta).** `WPADWriteExtReg(chan, buf, len, u8 type, addr, cb)`: all six
  callers in `WPADControlBLC` pass 0xA4; the address is `WM_EXT_REG_ADDR_DYN(type, addr)` (tp's `& 0xFFFF` form).
- **`WPADiDecode` tests the extension state (delta).** Retail wraps the decode loop in `extState == 2 || extState == 3`;
  in SHSM's drop the same test sat in WPADHIDParser before the call.
- **`block_relocations` (config.yml).** WPADEncrypt `tb+0xA4` (.data:0x805923DC, SHSM's entry) and `tb+0x518`
  (0x80592850), and WUD `_wudPatchData+0x5C` (0x805936AC, the patch word 0x80010138) are data, not pointers. Until the
  split is regenerated, `match.exe --data` reports these words as relocation differences on WPADEncrypt and WUD
  (bytes identical).
- **WPADHIDParser.c (lane 5c).** Ported from robojumper/sdk_2009-12-11 `source/wpad/WPADHIDParser.c`, the public
  decompilation of this SDK drop (it names this game's debug ELF in its type comments). Built with
  `-lang c99 -fp_contract off` (mixed declarations as in the reference; SHSM's `-fp_contract off` ruling for the
  pointer calibration carries over). It includes `<errno.h>` as the reference does; `include/errno.h` carries
  MSL's `#pragma errno_name errno` (the CodeWarrior MSL headers' form for a plain `extern int errno`; public MSL
  decomps write `#pragma errno_name ...`, same bytes here), without which `__parse_dpd_data` reloads the status
  pointer after the `sin`/`cos` calls and allocates one callee-saved register fewer. `GET_DPD_BASIC_REPORT_*`
  index the report with `(data + n)[k]` instead of the reference's `(u8 *)((u32)data + n)[k]` (same bytes, no offset cast). The
  reference's `__wpadGetFsConfig`, `__wpadGetMpConfig`, `__wpadGetExtType2`, `__wpadInitExtension`,
  `__wpadInvertRxBuffer`, `__wpadGet*RxBuffer`, `__wpadCertReset`, `__parse_acc_data`, `__clamp`, `__parse_fs_data`,
  `__parse_bk_data` and `__parse_tr_data` have no copy in the map (inlined; nothing dead-stripped is written).
  Renames against the reference: `devConfig`/`extConfig`/`cmdBlkCB`/`encryptionKey` are our `devConf`/`extConf`/
  `cmdBlkCallback`/`key`; the reference's `configIndex` (0x924, which memory the calibration is read from) is our
  `oldFw`; `at_0x93c` is `field_0x93C`. `wmReadDataPtr` is typed `u8*`. The debug-only `WPADiIsDummyExtension`
  guard of the attach flag is absent. Added: `WPAD_BUTTON_ALL`/`_FS_ALL`/`_CL_ALL`, `WPAD_DEV_BULK_1..8`,
  `WPAD_FMT_MOTION_PLUS/TAIKO/TURNTABLE/BULK`, `WPAD_DEV_MODE_MPLS_PT_*`, `WPAD_MPLS_STATUS_*`, `WPAD_EBADE`,
  `WPADMPStatus`, `WPADBKStatus`, a reference-layout `WPADVSStatus` (size 0x46), the extension, certificate and
  interleave-flag enums, `LINTGetSize`, `WPADIsEnabledTKO/TBL/BLK` and `WPADiIsAvailableCmdQueue`.
- **lint.c.** The map's object name. A number is a `u32` array (element 0 the digit count, then 32-bit digits, least
  significant first); prototypes in `wpad/__wpad.h`, parameter names invented. `LINTMul` stays at 96.65% (register
  choice for the high word of the 64-bit sum; branch structure identical): the unit is parked. LINTSub's two quirks
  (the length trim starts one word past the top digit; the second borrow test reads past `bLen`) are labelled at the
  code (R36).
- **Open items.** `_dev_handle_index` (declared in `__wpad.h`) has no symbol in this link, and `__wpad.h`/`__wud.h`
  still declare `DEBUGPrint`/`WUD_DEBUGPrint`; the WPAD.c worker should settle them.

## Runtime & MetroTRK rulings (lane 8a)

- **`Runtime.PPCEABI.H`:** 8 of 9 units matched and linked (`__mem`, `__va_arg`, `global_destructor_chain`,
  `NMWException`, `ptmf`, `runtime`, `__init_cpp_exceptions`, `GCN_mem_alloc`). `__mem.c` `.init` split end
  adjusted from `0x80006020` to `0x80006018` in `config/GORMITI/splits.txt` (8-byte alignment padding before
  `__start.c`). `NMWException.cp` and `Gecko_ExceptionPPC.cp` carry `extra_cflags=["-Cpp_exceptions on"]`.
  `Gecko_ExceptionPPC.cp` remains `NonMatching` (5/12 exact: `__unregister_fragment`, `ExPPC_FindExceptionFragment`,
  `ExPPC_LongJump`, `__throw`, `__end__catch`; remaining diffs in `__register_fragment`, `ExPPC_FindExceptionRecord`,
  `ExPPC_NextAction`, `ExPPC_PopStackFrame`, `ExPPC_UnwindStack`, `__unexpected`, `ExPPC_ThrowHandler`).
- **`TRK_Hollywood_Revolution` (`MetroTRK/`):** 25 of 26 units matched and linked. `targsupp` stubs (`TRKAccessFile`,
  `TRKOpenFile`, `TRKCloseFile`, `TRKPositionFile`) updated from `type:label` to `type:function size:0x8` in
  `config/GORMITI/symbols.txt`; `TRKOpenFile`, `TRKPositionFile`, and `_MetroTRK_Has_Framing` added to `force_active`
  in `config/GORMITI/config.yml`. `MetroTRK/targimpl.c` remains `NonMatching` (33/34 exact; `TRKPPCAccessFPRegister`
  matches SHSM's 96.02% 4-row MWCC instruction scheduling wall). `flagsweep` closes it with a 4.2 compiler:
  under `Wii/1.0a` (4.2 build 142), `Wii/1.0RC1` (build 140) and `Wii/0x4201_127` all 34 functions are exact, and
  every other `TRK_Hollywood_Revolution` unit stays exact under each of them; only the 4.3 builds (`Wii/1.0` and
  later) schedule the NOP-array copy differently. Moving `TRKLib` to `Wii/1.0a` (a `configure.py` change) awaits
  a ruling.

## Permuter uses

None.

## Open items that do not block a match

- **NAND compiler version (for the user's ruling):** the six nand objects are built with `mw_version="Wii/1.1"`
  (PROVISIONAL, coordinator ruling: one compiler per prebuilt SDK library). Only `__NANDShowErrorMessage`
  (`NANDErrorMessage`) discriminates: 8 differing rows under `Wii/1.0`, `1.0a`, `1.0RC1` and `0x4201_127`, exact under
  `Wii/1.1`; the other five units match under every `Wii/` version. The NAND banner reads `0x4302_145`.
- **GX, VI, DVD open items (lane 5, [free]/[checked]):** about 290 `__LINE__` line arguments in the GX/VI/DVD
  no-op register and assert macros (restore tp's literal lines); `LoadProjPS` is a provisional helper shape (ogws marks
  its inline a fake; tp copies in C, which does not give retail's bytes); the R25 `()` parameter lists in `dvd.c` (tp's
  spelling of the state functions) and `GXGeometry.h`; the bare boot magics in `DVDInit` (R11); the `field_0x`
  placeholder names in `dvd.h`; `static inline tolower`/`isspace` in `include/ctype.h` (to be replaced by MSL's text);
  `__OSLaunchPartitionType` and `__OSLockedFlag` are declared in `dvd/__dvd.h` but owned by OS.
- **Dead-stripped in this link, kept from the reference (os):** `OSCache` `__LCEnable`, `LCEnable`, `LCStoreBlocks`,
  `LCStore`, `LCQueueWait` (with addresses in SHSM's link); `OSMessage` `OSJamMessage`; `OSSemaphore`
  `OSGetSemaphoreCount`; `OSThread` `OSJoinThread`; `OSReboot` `OSSetSaveRegion`, `OSGetSavedRegion`; `OSNet`
  `NWC24ResumeScheduler`; plus SHSM's kept bodies (OSThread's `OSSetIdleFunction` group, OSReset's `OSSetBootDol` and
  invented `OSGetSettingPagePath`, OSFont's `ExpandFontSheet` group). Marked `// no copy in retail`; not counted.
- **Invented names (os, R7):** `defaultArenaHi` (OSInit's local; tp's `sp10`), `ALARM_TAG_INTERNAL` (OSAlarm),
  `OS_SYSTEM_TIME_ADJUST` (OSTime), the OSAudioSystem register macros and `__ACRRegs`, OSThread's queue macros
  (`AddTail`, `AddPrio`, `RemoveItem`, `RemoveHead`), `DVDLOW_WAIT`/`ES_CHECK` (OSExec), as recorded in SHSM.
- **SDK headers of other libraries added for the os units (additions only):** `include/wchar.h`,
  `include/PowerPC_EABI_Support/Runtime/__ppc_eabi_linker.h`, `include/TRK/dolphin_trk.h`, `include/TRK/dserror.h`
  (SHSM's files); their owners (MSL, Runtime, MetroTRK lanes) take them over.

- **NAND and AXFX stripped functions not reconstructed (lane 5):** the Final map lists further `UNUSED` members:
  nand.c `NANDSeek`, `NANDReadDir`/`NANDPrivateReadDir`(`Async`), `NANDCreateDir`, `nandMove`/`NANDMove` family,
  `NANDFreeBlocks`(`Async`), `NANDGetLength`/`NANDTell`(`Async`), `NANDGetStatus`(`Async`), `nandSetStatus` family,
  `NANDSetUserData`/`NANDGetUserData`, the `TmpDir`/`HomeDir` usage calls, `NANDCountNumOpenableFiles`; NANDCore
  `nandIsAbsolutePath`, `nandIsJustBelowShared2`, `nandIsAddressMEM2`, the `NANDChangeDir` family, `NANDGetCurrentDir`,
  `NANDGetHomeDir`, `NANDGetType`(`Async`), `NANDPrivateGetType`; NANDOpenClose `NANDSafeOpen`, `NANDPrivateSafeOpen`,
  `NANDPrivateSimpleSafeOpen`, `NANDSafeClose` and their `Async` forms, the `NANDSafeCancel` family; NANDCheck
  `NANDGetAvailableAreaAsync`, `NANDSecretGetUser*`; NANDLogging `NANDLoggingPrepareFile`, `NANDLoggingAddMessage`,
  `write`. Those tp has text for (most of nand.c's, `nandIsAbsolutePath`, `NANDGetCurrentDir`, `NANDGetHomeDir`, the
  safe-open wrappers) could be added as `// no copy in retail` bodies (SDK dead-strip ruling); none owns data here.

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
