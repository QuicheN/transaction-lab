#!/usr/bin/env python3
"""Grade scheduler.c against tests/cases. Usage: python3 tests/grade.py [scheduler source]"""
import subprocess
import sys
from pathlib import Path

TESTS = Path(__file__).resolve().parent
ROOT = TESTS.parent
DRIVER = TESTS / "driver"

src = Path(sys.argv[1]).resolve() if len(sys.argv) > 1 else ROOT / "scheduler.c"
cases = sorted((TESTS / "cases").glob("*.txt"))

build = subprocess.run(
    ["gcc", "-std=c11", "-Wall", "-I", str(ROOT), "-o", str(DRIVER),
     str(TESTS / "driver.c"), str(src), str(ROOT / "transaction.c"), str(ROOT / "database.c")],
    capture_output=True, text=True)
if build.returncode != 0:
    print("Compilation failed:\n" + build.stderr)
    print(f"Score: 0/{len(cases)}")
    sys.exit(1)

passed = 0
for case in cases:
    expected = (TESTS / "sols" / case.name).read_text().strip()
    try:
        run = subprocess.run([str(DRIVER), str(case)], capture_output=True, text=True, timeout=5)
        actual = run.stdout.strip()
    except subprocess.TimeoutExpired:
        actual = "TIMEOUT"
    if actual == expected:
        passed += 1
        print(f"PASS  {case.name}")
    else:
        print(f"FAIL  {case.name}")
        print("  expected:\n    " + expected.replace("\n", "\n    "))
        print("  actual:\n    " + (actual or "<no output>").replace("\n", "\n    "))

print(f"Score: {passed}/{len(cases)}")
