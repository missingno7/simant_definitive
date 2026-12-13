Superseded. See tag `dos-anchor` for the last building state.

# Final comparison with the original

The last run used the uncommitted Stage 1 tree, before removing the virtual
session interface. Base `9c7f24426ecae6c5ef40caaaecf2bdd84242d713` plus
`git diff HEAD --binary` (worker file `build/workers/cut/stage1.patch`, SHA256
`6cd82bcaf039818fb39abaa4914cefb047d5a0c25477ddc50574728c2218a5b7`).
The handoff in [recon.lock.json](recon.lock.json) pins
`c7c0c211a232ae1b8cdd4416e7c52f9dbbeb015d`.

```powershell
$env:SIMANT_ASSETS='D:\Prog\simant_recon\assets'
$env:SIMANT_HANDOFF='D:\Prog\simant_recon\build\current\handoff'
$env:SIMANT_VECTORS="$env:SIMANT_HANDOFF\vectors"
python tools/check.py --generator "MinGW Makefiles"
g++ -std=c++20 -O1 -Icore/include -Ireference/include -Iresources/include -Ioracle/include -Itests '-DSIMANT_ROOT=\".\"' tests/oracle/vectors.cpp build/check/oracle/libsimant_oracle.a build/check/resources/libsimant_resources.a build/check/reference/libsimant_reference.a build/check/core/libsimant_core.a -o build/workers/cut/vectors.exe
build/workers/cut/vectors.exe
python -B -u tests/oracle/sim_compare.py build/check/core/libsimant_core.a
```

* Recorded vectors exited 1. Of 2,593 cases in 361 implemented functions,
  2,509 matched. [All 84 differences](tests/oracle/rule_cases.md) are listed
  by case and rule. Zero non-portable skips and zero unbound names.
* Live comparison exited 1 on the first difference, `DropMyEgg` case 3,
  arguments (1, 0, 0, 0, 0), keys 9. Byte 0 of MeEggCarried was 4 in DOS
  and 253 in the product (D13). A diagnostic repeat counted 453 completed
  matches across 74 functions at the exception. Later cases did not run.
  The counter was read with `python -B -` and this input.

```python
import runpy,sys
sys.path.insert(0,"tests/oracle")
sys.argv=['tests/oracle/sim_compare.py','build/check/core/libsimant_core.a']
try:runpy.run_path(sys.argv[0],run_name='__main__')
except AssertionError as ex:
 tb=ex.__traceback__
 while tb.tb_next: tb=tb.tb_next
 c=tb.tb_frame.f_locals['self']
 print('completed',sum(c.counts.values()),'functions',len(c.counts))
 raise
```

# DOS save import sources

Paths below are relative to this directory. Extract the data mapping and
world reconstruction separately from the session.

* `reference/src/persistence.cpp`, `reference/include/simant/persistence.hpp`
  contain the 307-record, 48,386-byte stream, transfer order, partial reads,
  pre-load initialization and life-grid rebuild.
* `reference/src/binding.cpp`, `reference/include/simant/binding.hpp` and
  `reference/include/simant/game.hpp` identify destination fields and widths.
  The corresponding Stage 1 declarations and initial bytes are in
  `core/include/simant/simulation.hpp` and `core/src/game.cpp`. Use them to
  account for fields that existed only in the save layout, including
  partial-word writes and trailing bytes. These files are reading aids.
* `reference/src/session.cpp`, `reference/src/session_view.hpp` document
  finish_load, including recount and pause.
* `resources/src/session_resources.cpp` and
  `resources/include/simant/session_resources.hpp` describe legacy trail data.
* Check against `tests/core/test_persistence.cpp` and
  `tests/oracle/persistence_compare.cpp`, `tests/oracle/persistence_compare.py`.

The inline surface and nest byte mappings live in `core/include/simant/life_tiles.hpp`
in the active tree. Reuse the product's world_generation.cpp, map_patches.cpp, life_tiles.cpp,
food_water_counts.cpp, step.cpp and identity.cpp in core/src for regeneration,
restamping, counts, pause and assigning identities after load.
