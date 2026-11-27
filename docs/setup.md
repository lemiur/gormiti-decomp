# Project setup

How the target, `symbols.txt` and `splits.txt` were made, how to rebuild them, and how to run the all-asm gate.
Toolchain and library profiles are in `docs/toolchain.md`; the inputs are in `orig/INVENTORY.md`.

## Target
- No retail disc exists; `GormitiFinal.elf` is the shipped build. The gate target is
  `dtk elf2dol orig/GORMITI/GormitiFinal.elf orig/GORMITI/sys/main.dol`, sha1
  `1ee4a081a067879913c917b865980a2500067eb8` (`config/GORMITI/build.sha1`, and `hash:` in `config.yml`).
- `GORMITI` is a placeholder version name (no disc ID is known).

## Restoring a checkout
1. Copy `GormitiFinal.elf`, `GormitiRelease.elf`, `GormitiDebug.elf` into `orig/GORMITI/` and the three `.MAP` files
   into `orig/GORMITI/MAP/` (from the archive in `orig/INVENTORY.md`), then
   `tools/bin/dtk.exe elf2dol orig/GORMITI/GormitiFinal.elf orig/GORMITI/sys/main.dol`.
2. Copy `dtk.exe`, `ninja.exe`, `objdiff-cli.exe`, `sjiswrap.exe` and the `binutils/` folder into `tools/bin/`, and the
   CodeWarrior folders `Wii/` and `GC/` into `tools/compilers/` (versions and hashes in `docs/toolchain.md`).
3. Build the C tools, `tools/build_c.cmd` (CMake and Visual Studio 2022; `--test` also runs the CTest suite), then
   `build/tools/configure.exe` and `tools/bin/ninja.exe`.

## The gate
Every unit is `NonMatching`, so the link takes every object from dtk's split asm. The gate is one command,
`build/tools/gate.exe` (`docs/tools.md`): on a clean tree it rebuilds from scratch in `build/gate/tree`
(`build/tools/configure.exe`, then `tools/bin/ninja.exe`, whose CHECK step runs `dtk shasum -c
config/GORMITI/build.sha1`), then checks the checksum, coverage, regressions against
`config/GORMITI/baseline_report.json`, data layout, rules and the ledger. On the all-asm tree it prints
`GATE OK 1ee4a081a067879913c917b865980a2500067eb8 units=0 functions=0 (<s>s)`; a clean gate takes about 15
seconds. Coverage accepts zero `Matching` units only while the committed baseline links none either. The same
ninja run writes the objdiff report, `build/GORMITI/report.json`.

## symbols.txt and splits.txt
Regenerate with `bash tools/setup/import.sh` (Git Bash), then one `tools/bin/ninja.exe`: dtk's split step rewrites
both files once (it adds `data:` hints and the linker-generated `_rom_copy_info`, `_bss_init_info`,
`_eti_init_info`, and trims the last `.dtors`/`extabindex`/`.init` ranges). The committed files are that rewritten
state; the import followed by one split reproduces them byte for byte. The importer is awk and shell, a one-time
setup step outside the build (interim: the one non-C tool left; port it to C when the inputs need regenerating).

What it does:
1. **Map.** `dtk map config` on the Final map fails ("Duplicate TU in .debug_info") because the map lists the
   `.debug_*` section layouts. The importer drops those layouts and the empty first `extabindex` layout, then runs
   `dtk map config`. This gives every unit's section ranges (1,232 units, the map's own object boundaries, common
   `.bss` included) and every symbol with size and alignment.
2. **ELF.** `dtk elf config` on the Final ELF gives the symbol binding (`scope:weak`, 9,780 of them, and the correct
   `local` scopes; the map has no weak binding and calls some locals global). The importer keeps the map's symbols
   with the ELF's scope. The ELF's own splits are worse than the map's (it cuts some `.bss` ranges at common
   symbols and leaves an `.sbss2` range ending at 0) and are not used, except for the section table (alignments).
3. **Unit names.** Each map unit is named after its real translation unit, in this order of evidence:
   - `dwarf` (842 units): the DWARF compile unit with the same `.text` start (and file stem), its `DW_AT_name`
     relative to `Z:\Gormiti\Code\Main\`, e.g. `game/AI/AiDebug.cpp`, `libs/FMOD/src/fmod_systemi.cpp`,
     `libs/Spirit/Graphics/src/RwCore/babbox.c`. The linker's renamed duplicates (`utils1.obj`, `Bloom1.obj`,
     `ClipPoly1.obj`, `audio1.obj`, `UIManager1.obj`) pair by address. One deviation: `game/Objects/FrontEnd/FMA
     Borders/` is written `FMA_Borders/` (dtk split lines cannot hold a space).
   - `map` (101): the object path the map records, MSL (`MSL_C/MSL_Common/Src/alloc.c`, `MSL_C++/.../ios.cpp`) and
     MetroTRK (`MetroTRK/custconn/cc_gdev.c`, `MetroTRK/__exception.s`).
   - `shsm` (234): SDK, HBM, BTE and runtime objects (the map gives only `os.a __start.o`): the path SHSM uses for
     the same object of the same library, e.g. `revolution/os/OSAlarm.c`, `revolution/hbm/nw4hbm/lyt/lyt_pane.cpp`,
     `Runtime.PPCEABI.H/NMWException.cp`.
   - `rule` (55): no evidence beyond the object name: `revolution/<lib>/<stem>.c` (`revolution/wpad/WUD.c`,
     `revolution/mtx/mtx.c`, ...), `Runtime.PPCEABI.H/GCN_mem_alloc.c`, and `libMobiclip/<stem>.cpp` (its objects are
     named `Bignum.cpp.obj`, so the extension is known). Directory and extension of the SDK ones are unconfirmed.
4. **configure.py.** `tools/setup/configure_libs.awk` prints the `config.libs` block: one entry per map library
   (`.a`) in link order, plain objects as `game`, every unit `NonMatching`.

## Notes for the next steps
- **Tool port.** Done for the C tools (`tools/c`, from SHSM); the importer above is still awk and shell.
- **Unit port (step 7).** SHSM paths differ from this project's for the DWARF-named middleware: SHSM `fmod/X.cpp` is
  here `libs/FMOD/src/X.cpp` (or `libs/FMOD/wii/src/`, `libs/FMOD/tools/fmod_event/src/`), SHSM `rwsdk/...` is
  `libs/Spirit/Graphics/...`, SHSM `zlib/X.c` is `libs/ZLib/src/X.c`, SHSM `MetroTRK/<public layout>` is
  `MetroTRK/<map layout>`. SHSM's zlib `adler32`, `crc32` and `zutil` compile to 100% here unchanged (see
  `docs/toolchain.md`): the smallest candidates for the first ported unit.
- **RenderWare header layout.** Headers sit under `include/` at the directory the DWARF file tables give them,
  relative to `Z:\Gormiti\Code\Main\`, and are included by that path: SHSM `include/rwsdk/plcore/X.h` is
  `include/libs/Spirit/Graphics/src/RwCore/plcore/X.h` (also `badevice.h`), SHSM `include/rwsdk/{baimage,baraster,
  batextur,batypehf}.h` are in `src/RwCore/`, the SDK headers `rpcriter.h` and `rpdbgerr.h` in
  `libs/Spirit/Graphics/include/wii/`, toolkit headers beside their toolkit (`tool/dict/rtdict.h`). The original
  toolkits include the SDK's concatenated `rwplcore.h`/`rwcore.h` instead; the per-module headers keep one
  declaration each. SHSM's `rwtypes.h` has no DWARF counterpart and sits at `include/libs/Spirit/Graphics/rwtypes.h`
  (header name unconfirmed). A header ported from SHSM carries `// Reference: SHSM <path>`.
- **FMOD header layout.** The same rule: SHSM `include/fmod/X.h` is `include/libs/FMOD/src/X.h`, except the event
  system's headers (`fmod_event.h`, `fmod_event*.h`, `fmod_music*.h`, `fmod_composition*.h`, `fmod_sound{bank,def}.h`,
  `fmod_simplemempool.h`, `fmod_buckethash.h`, `fmod_segmentplayer.h`) in `libs/FMOD/tools/fmod_event/src/`, the Wii
  headers (`fmod_channel_revolution.h`, `fmod_sample_revolution.h`, `fmod_output_revolution.h`, `fmod_codec_dsp.h`,
  `fmod_codec_gcadpcm.h`, `fmodwii.h`) in `libs/FMOD/wii/src/` and `dlmalloc.h` in `libs/FMOD/lib/dlmalloc/`. The
  public headers (`fmod.h`, `fmod.hpp`, `fmod_codec.h`, `fmod_dsp.h`, `fmod_event.h`, `fmod_event.hpp`,
  `fmod_memoryinfo.h`, `fmodwii.h`) also exist as copies in `libs/FMOD/api/rvl/inc/`, the directory the game's units
  include them from; FMOD's own units use the `src` (or `tools`, `wii`) copy. Where the line tables name a header SHSM
  does not have, the declarations move to it: `FMOD::Global` and `gGlobal` to `fmod_globals.h`, `FMOD::Plugin` to
  `fmod_plugin.h`, the wide-character string routines to `fmod_stringw.h`. Headers of the RVL SDK and MSL that FMOD
  needs are minimal (`include/revolution/{types,dvd,ax}.h`, `os/OSCache.h`, `include/{new,string.h,stdio.h,stdlib.h}`):
  only the declarations in use, to be completed by the SDK work.
- Library `.text` sizes, DWARF coverage and per-library compiler hypotheses: `docs/toolchain.md`.
