# Recipes, saves and upgrades (agent notes)

Why the FM-1 can sound older than the emulator (found 2026-12-11, 0.0.6): the FM-1 keeps its eight pieces in WORK on
flash, every value of each piece. The emulator page usually starts from the recipes. A new release changes the
recipes in `firmware/src/dsp/amb.c` (`PIECES`, the `#else` block: the Berlin twelve), not the pieces already saved.

- At every load (boot, `bln1in`, a set loaded) `proj_finish` in `firmware/src/app/project.c` gives a piece today's
  recipe when it is "untouched": its values hash to one of its own recipe's past versions.
  - DUB-1's past recipes: `firmware/src/app/recipe_prints.h` (from DUB-1's git history, which this repo doesn't have:
    never regenerate it here; `tools/gen_recipe_prints.py` no longer matches amb.c).
  - BLN-1's: `firmware/src/app/bln_prints.h`, from `tools/gen_bln_prints.py` (every version of the Berlin block in
    this repo's history, 12 hashes each). **After any change to the Berlin recipes run
    `tools/gen_bln_prints.py > firmware/src/app/bln_prints.h` and commit it.** `tests/run_tests.sh` (bln-prints)
    fails when it is stale. Without it a unit that ran an older release keeps the older sound.
  - A piece the user changed and saved keeps its values. GLO held 1.5 s resets one piece to its recipe.
- Every recipe value must be inside its parameter's range (`en_param_info`). One out of range makes any save, or set,
  holding that piece fail `project_valid`: at boot the FM-1 then reads the WORK version before it (an older
  release's pieces). Hart's Punch 65 and Rost's 55 (range -90..50) did this in 0.0.6. `tests/host/recipes_test.c`
  checks the twelve (the other C tests build `-DEN_DUB1_RECIPES` and don't see them).
- After changing recipes also rebuild the ready-made sets: `python3 tools/make_berlin_sets.py sets` (they embed the
  values). Sets already stored on a unit are not replaced; their untouched pieces get today's recipe when loaded.
- `tests/scenarios/blnupgrade.amb` loads WORKs saved by the 0.0.4, 0.0.5 and 0.0.6 builds
  (`tests/host/work-bln-*.bln1`). Make one from an old tag: a worktree, `sh host/build_host.sh`, then a script
  `wait 600` / `reboot` / `wait 600` / `bln1out FILE` on `build/host/amb_host_bln`. A user change only reaches WORK
  after a save (hold GLO: `press GLO`, `wait 600`, `release GLO`).
