# Worked / pending C recovery

These are **stubs**, not recovered code.  They are not part of
`src/main/c`, not compiled by `tools/build.py`, and not in
`notes/c-functions.csv`.

Each stub carries the original target disassembly in its comment.  The
current best C size/status is in the header comment of each function.

* `d53f.c` - `FUN_1000_d53f` (0xD53F, 100 B): the remaining 30th function of
  the session-35 batch; best C is 101 B (1 byte short).
* `ui_nearmises.c` - `FUN_1000_d1e1` (0xD1E1) and `FUN_1000_d4a3` (0xD4A3).
* `oct_cluster.c` - `FUN_1000_d302`, `FUN_1000_d36e`, `FUN_1000_d396`,
  `FUN_1000_d5a3` (the oct-distance cluster).
* `list_nearmises.c` - the list/port-list builders and filters:
  `FUN_2000_2bd2`, `2c01`, `2dec`, `2f0e`, `2f4b`.
* `misc_nearmises.c` - older near-misses from earlier batches.

Functions that reached `codegen-match` are already in `src/main/c` and are
verified by `tools/ccheck.py`.
