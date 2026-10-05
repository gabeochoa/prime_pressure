#!/usr/bin/env python3
import pathlib,re
root=pathlib.Path("src"); ti=(root/"testing/test_input.cpp").read_text()
assert "raylib::IsKeyPressed" not in ti and "raylib::GetCharPressed" not in ti, "test_input fallback wrapper returned"
bad=[f"{p}:{i}" for p in root.rglob("*") if p.suffix in (".h",".cpp") and "input_wrapper" not in p.name and "test_input" not in p.name for i,l in enumerate(p.read_text(errors="ignore").splitlines(),1) if re.search(r"raylib::(IsKeyPressed|GetCharPressed)\s*\(",l)]
assert not bad, f"direct raylib input bypass: {bad}"
runner=pathlib.Path("scripts/run_all_tests.sh").read_text()
assert '|| exit 1' in runner and "BUILD FAILED" in runner, "test runner must propagate failure (false-positive class)"
print("prime correct checks ok")
