"""Test the save sequence with failures injected into every operation."""
from pathlib import Path
import subprocess
import tempfile

root = Path(__file__).resolve().parents[2]
with tempfile.TemporaryDirectory(prefix="joysens-save-") as directory:
    executable = Path(directory) / "save_test.exe"
    subprocess.run([
        "gcc", "-std=gnu99", "-I", str(root / "src"),
        str(root / "src/save_config.c"), str(root / "tests/host/save_config_test.c"),
        "-o", str(executable),
    ], check=True)
    subprocess.run([str(executable)], check=True)
