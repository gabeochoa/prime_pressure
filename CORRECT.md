# /correct — prime_pressure
## Classes + evidence
1. **Double key consumption / duplicate input wrappers** — `e1d05e6` ProcessBoxingInput double `IsKeyPressed`, `84b2f50`, `8db1267`; two wrappers existed: `game_input` (correct: test mode returns false) and dead `test_input::is_key_pressed/get_char_pressed` (fell back to `raylib::` on empty queue/mismatch — nondeterminism, cf. `3d46b51` harness determinism, TESTING_FRAMEWORK_NOTES "reverted to direct raylib"). Level: architecture — delete the second wrapper; one reader owns consumption (`key_consumed_this_frame`).
2. **Direct raylib bypass** — `game.cpp` called `raylib::IsKeyPressed(ESC/F1)` in both duplicated game/test loops, outside test queue (real ESC could kill a test). Level: architecture — route through `game_input`; lint guard bans the call elsewhere.
3. **Test runner false positives** — PROJECT_RULES/notes demand exceptions fail tests; `run_all_tests.sh` ended in `echo`, exiting 0 with FAILED>0, and ignored `make` failure. Level: lint/CI — runner now exits 1 on build/test failure.

## Commits (local)
- `b414872` be - remove duplicate test input wrapper that fell back to hardware
- `0971b58` be - route game loop keys through game input wrapper
- `16a1cd3` be - make test runner exit nonzero on failure

## Proof
`python3 scripts/check_correct.py` fails on pre-fix tree (fallback wrapper + 2 direct calls in game.cpp + runner without exit propagation — verified before fixing) and passes now. Full `make`/game tests not run in this pass (needs raylib window); dirty `vendor/fmt/core.h` pre-existing and untouched.
