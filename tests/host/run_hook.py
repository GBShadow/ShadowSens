"""Test MIPS hook decoding, bounded scanning, two-phase install, and rollback."""
from pathlib import Path
import subprocess
import tempfile

root = Path(__file__).resolve().parents[2]
with tempfile.TemporaryDirectory(prefix="joysens-hook-") as directory:
    executable = Path(directory) / "hook_test.exe"
    subprocess.run([
        "gcc", "-std=gnu99", "-Wall", "-Wextra", "-fstack-protector-all",
        "-I", str(root / "src"),
        str(root / "src/hook.c"),
        str(root / "tests/host/hook_test.c"),
        "-o", str(executable),
    ], check=True)
    subprocess.run([str(executable)], check=True)
