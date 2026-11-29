# slot: accepted differences from tools/slot.py

Proven equal to the retired Python tools/slot.py by the differential harness, removed at retirement, commit 66ee84d3.

Lock files are the same JSON document (keys
`owner, lane, slot, time, epoch, pid, host, ttl_hours` in that order, one line, `json.dump` separators, `pid` the
caller's process), so the two tools honour each other's locks.

## D-slot-1. Tracebacks
- Behaviour: where the Python lets an exception escape (a lock file holding a JSON list, string or number; an
  `epoch` or `ttl_hours` that `float()` rejects; a non-string `lane`; any error under `--debug`), the C tool prints
  `Traceback (most recent call last):`, a line saying the port prints no stack, and the exception line
  (`TypeError: ...`, `ValueError: ...`, `ToolError: ...`) on stderr, with the Python's exit code 1. The Python prints
  its full stack.
- Reason: a stack of Python frames has no C counterpart. stdout, the exit code and the stderr class are the same
  (slotdiff scenario sc_corrupt_locks; cases.txt `--debug` cases).

## D-slot-2. Default --repo
- Behaviour: without `--repo`, the C tool uses the checkout that holds its executable (`<checkout>/build/tools/`),
  else the checkout holding the current folder, else the current folder.
- Reason: an executable has no source file location; for the normal layout (`build/tools/slot.exe` of a checkout, or
  a build tree elsewhere run from a checkout) both name the same checkout (every cases.txt case relies on it).

## D-slot-3. Default --base, and `N` across bases
- Behaviour: without `--base`, slots live in `SHSM_WT_BASE` when it is set, else in `<main checkout>-wt` beside the
  main checkout (`E:/x/gormiti-decomp` -> `E:/x/gormiti-decomp-wt`); the Python's default was the fixed folder of the
  machine it was written on. A slot argument `N` (all digits) names `<base>/slotN` first and, when no worktree is
  there, a worktree of the repository named `slotN` under any other folder.
- Reason: a fresh clone on another machine must not depend on that machine's drive layout, and slots made before the
  default moved stay reachable by number.

## D-slot-4. Shared ELFs and link maps
- Behaviour: `new`, `link` and `check --fix` also share `orig/<id>/MAP` (a junction, abbreviation `map`) and the
  three ELFs `orig/<id>/Gormiti{Final,Release,Debug}.elf` (abbreviations `final`, `release`, `debug`): a hard link
  to the main checkout's file when the slot is on the same volume, else a file symbolic link (`(symlink)` after its
  name in the `links:` list), else a copy (`(copy)`). `list` shows their states; a file of the slot's own counts as
  `local` (no problem), a symbolic link elsewhere or dangling is a problem for `check`. `remove` takes the MAP
  junction and any file symbolic link down link-only with the other reparse points before `git worktree remove`; a
  hard-linked ELF loses only the slot's name. The Python linked neither.
- Reason: `sibling.exe` and `brief` read the ELFs and maps, and slots used to get them by hand, with the risk that a
  hand-made junction was followed on removal.
