# Local work directory

The only tracked files here are two read-only analysis inputs:

- `function-ranges.csv` — Ghidra body chunks per function, used by
  `tools/cclassify.py` and for function-boundary investigation.  The address
  is in Ghidra coordinates; `ranges` are inclusive address ranges.
- `calls_resolved2.txt` — snapshot of the small-candidate listing produced by
  `tools/list_candidates.py`.  It is a lead list, not an accepted-function
  list; regenerate it after changing the registries.

Everything else in this directory is local and ignored:

- `crec/` — `ccheck` compiles sources and writes objects/logs here;
- `toolchain.json` — local paths to MSC 6.00A, DOSBox and `MAIN.EXE`;
- `msc6-run/`, `dosbox/` — optional local toolchain copies if you choose to
  keep them here.

Do not commit `crec/`, `toolchain.json`, compiler files, DOSBox binaries or
the game executable.

To regenerate the candidate snapshot:

```sh
python tools/list_candidates.py > work/calls_resolved2.txt
```

On PowerShell, use UTF-8 explicitly:

```powershell
python tools/list_candidates.py | Out-File -Encoding utf8 work/calls_resolved2.txt
```
