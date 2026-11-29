# doctor: deviations from tools/doctor.py

Proven equal to the retired Python tools/doctor.py by the differential harness, removed at retirement, commit 66ee84d3.

## D-doctor-1. Default root
- Behaviour: without `--root`, the C doctor checks the checkout it is run from (`shsm_find_root`); doctor.py checks the
  checkout that holds the script (`dirname(dirname(__file__))`).
- Reason: the C tool has no script path; run from a checkout (as every caller and the harness do) both name the same
  root. With `--root` the two agree exactly (harness cases `--root ...`).

## D-doctor-3. The asm-index line runs asmindex.exe
- Behaviour: the `asm-index` line runs `asmindex.exe --stats --json --root <root>` from the folder of doctor.exe
  (`build/tools/`); the fix hints are `build/tools/asmindex.exe [--stats]`. When asmindex.exe is absent the line is
  `WARN asm-index: index --stats exited -1 without JSON`.
- Reason: asmindex.exe is built with doctor.exe by the same build.

## D-doctor-4. The ghidra line runs decomp.exe
- Behaviour: the `ghidra` line runs `decomp.exe --root <root> status` from the folder of doctor.exe (`build/tools/`);
  the hints are `build/tools/decomp.exe status|setup`. When decomp.exe is absent the line is `MISSING ghidra:
  decomp.exe not built` (hint `tools/build_c.cmd`).
- Reason: decomp.exe is built with doctor.exe by the same build.

## D-doctor-5. `--debug` on an error
- Behaviour: with `--debug`, an error raised by the checks prints one line `<ExceptionClass>: <message>` on stderr and
  exits 1; doctor.py re-raises, printing a traceback (also exit 1).
- Reason: a C tool has no traceback; the exit code and the stderr class are the same.

## D-doctor-7. `--install-hooks` installs the C pre-commit shim
- Behaviour: `--install-hooks` copies `tools/hooks/pre-commit-c` (the shim that runs `build/tools/pre_commit.exe` of
  the checkout being committed, and says so and exits 0 when the executable is not built) into the hooks directory,
  LF only. A checkout without `pre-commit-c` is an error (exit 2). A hook carrying the `shsm-hook` marker line counts
  as doctor's own for the `hooks` line, for reinstalling over it and for `--uninstall-hooks`; this includes an older
  shim that fell back to a Python script.
- Reason: the owner's ruling of 2026-11-13: a checkout whose C tools are built commits through the C hook.

## D-doctor-8. `--fix toolchain`
- Behaviour: a component the Python did not have. It installs what `tools/bin` and `tools/compilers` lack: dtk,
  objdiff-cli and sjiswrap (checked by their sha256 pins), ninja and gc-wii-binutils (by their zip's sha256 pin;
  binutils goes to `tools/bin/binutils`, `configure.py`'s copy), and the compilers zip of the `compilers` pin
  (`configure.py`'s `compilers_tag`), checked file by file against the `compilers:` pins before it is put in place.
  Downloads go through download_tool's `dt_get` (its `SHSM_DOWNLOAD_TOOL_MIRROR` seam included) into memory, zips
  are unpacked under `build/tmp/doctor_fix/` and moved in; nothing is written on a hash mismatch. A file there with
  its pinned hash is kept (`<tool>: ok (...)`); one with another hash is refused (`move it away first`), never
  replaced; an existing `tools/compilers` only gains the files it lacks. Every tool is tried; exit 1 when one fails.
- Reason: a fresh clone gets the pinned toolchain with one command (the owner's request), with the same pins the
  checks use.

## D-doctor-9. `--fix orig`
- Behaviour: a component the Python did not have. It checks the files of `orig/INVENTORY.md`'s table under
  `## orig/<id>/` by sha1 (a missing one is reported with a pointer to the inventory and never fetched; one with
  another sha1 fails the component), then, with the Final ELF present, derives `orig/<id>/sys/main.dol` by
  `tools/bin/dtk.exe elf2dol` (printed as `$ ...` and run from the root, as the other fixes) unless it is there with
  `config/<id>/build.sha1`'s hash, removing a stale copy first, and checks the result against `build.sha1`.
- Reason: the gate target is derived, not shipped (`orig/INVENTORY.md`); the step was manual.

## D-doctor-10. Check lines that changed with the fixes
- Behaviour: the `compilers` line requires every compiler version `configure.py` uses (`Wii/1.0`, `Wii/1.0a`,
  `Wii/1.1`, `GC/3.0a5`, `GC/3.0a5.2`; the Python required three) and checks the sha256 of each `compilers:` pin
  (`MISMATCH <file> sha256 differs from its pin`); the fix hints of `dtk`, `objdiff-cli`, `ninja`, `compilers` and
  `sjiswrap` name `build/tools/doctor.exe --fix toolchain`, those of `dol` `--fix orig`; the `binutils` line also
  says whether `tools/bin/binutils` has `powerpc-eabi-as.exe`. `--fix` without a name runs every component,
  `toolchain` and `orig` first.
- Reason: the checks point at the command that repairs them, and a compiler a `Matching` unit needs is required.
