"""Run all host-side ShadowSens regression test suites."""
from pathlib import Path
import subprocess
import sys

here = Path(__file__).resolve().parent
suites = [
    "run_config_read.py",
    "run_save_config.py",
    "run_panel.py",
    "run_hook.py",
    "run_input.py",
]

for suite in suites:
    print(f"=== {suite} ===")
    result = subprocess.run([sys.executable, str(here / suite)])
    if result.returncode != 0:
        sys.exit(result.returncode)
print("=== ALL HOST SUITES PASSED ===")
