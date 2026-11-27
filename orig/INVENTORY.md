# Inventory: Gormiti: The Lords of Nature! (Wii, USA)

Nothing under `orig/` except this file and `orig/GORMITI/.gitkeep` is ever committed.

## Source archive
- `[WII] Gormiti - The Lords of Nature! (USA) (En,Fr,Es) (DWARF).7z` (15,125,007 bytes, one solid block), kept
  outside this repository. `7z l` lists only `Exe/` and `Exe/MAP/`: three ELFs and three link maps. **No disc image,
  no `main.dol`, no `boot.bin`**, so the disc's game ID is unknown.
- Game ID: `GORMITI` is a **placeholder**. No 6-character disc ID (`R????A` / `S????A` form) occurs in the Final ELF's
  strings; the only `/title/` paths are SDK ones (`/title/00010000`, `/title/%08x/%08x`). Rename the version
  (`config/GORMITI`, `orig/GORMITI`, `VERSIONS` in `configure.py`) when the real ID is known.

## orig/GORMITI/
| file | size | sha1 |
|---|---|---|
| `GormitiFinal.elf` | 21,380,120 | `6939edf741353b8d09ea29ca29c03192c2c90f39` |
| `GormitiRelease.elf` | 24,415,944 | `bee8ea7096e092ae23328d38da3dc07274489ecf` |
| `GormitiDebug.elf` | 26,310,936 | `ff44f183310bfcd37b52c64664efff7556698f6c` |
| `MAP/GormitiFinal.MAP` | 22,199,368 | `cde6004d797f73db2c4192d3a653077b8599e113` |
| `MAP/GormitiRelease.MAP` | 25,398,025 | `392275524d58739117c035aeced66a4d6f8b340f` |
| `MAP/GormitiDebug.MAP` | 30,855,921 | `c9847b464655c9856b9acfefcd98a9a07f0b2184` |
| `sys/main.dol` (derived) | 6,086,016 | `1ee4a081a067879913c917b865980a2500067eb8` |

`sys/main.dol` is not an input: it is `tools/bin/dtk.exe elf2dol orig/GORMITI/GormitiFinal.elf orig/GORMITI/sys/main.dol`
(dtk 1.8.4), the gate target (`config/GORMITI/build.sha1`). The Final ELF is treated as the shipped build: it is the
smallest of the three (`.text` 0x4FD30C against Release's 0x5D0508) and carries no debug-only code paths.

## Final ELF (`dtk elf info`)
```
.init      0x80004000 0x2488     extab   0x800064A0 0x17B0   extabindex 0x80007C60 0x4DC
.text      0x80008140 0x4FD30C   .ctors  0x80505460 0x520    .dtors     0x80505980 0xC
.rodata    0x805059A0 0x14188    .data   0x80519B40 0xAB4A0  .bss       0x805C5000 0x18A1C0
.sdata     0x8074F1C0 0x72B0     .sbss   0x80756480 0x312C   .sdata2    0x807595C0 0x59C8
.sbss2     0x8075EFA0 0xD8       entry 0x80006070            56,983 ELF symbols, no relocations
.debug_abbrev .debug_info .debug_line .debug_loc .debug_pubnames (DWARF 2)
```
The link map additionally lists `.debug_aranges`, `.debug_frame` and `.debug_macinfo` (empty in the ELF).

## Strings and banners
- RVL SDK banners: `<< RVL_SDK - {AI,AX,DSP,DVD,EXI,GX,KPAD,NAND,OS,SC,SI,VI,WPAD} release build: Dec 11 2009 ... (0x4302_145) >>`,
  `HBM ... Dec 10 2009 (0x4302_145)`, and `<< RVL_MWM - ACTIMAGINE_MO release build: Apr 29 2009 (0x4302_145) >>` (Mobiclip).
- Build paths: game and engine `Z:\Gormiti\Code\Main\...`, SDK headers `C:\RVL_SDK\include\...` and
  `C:\Revolution\RVL_SDK\include\...`, MSL `E:\Products\EPPC\TempBuildMSL\...`, MetroTRK `D:\Data\wiiProj\metrotrk\...`.
