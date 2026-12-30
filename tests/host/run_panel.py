"""Test display panel framebuffer validation, rendering bounds, and formatting."""
from pathlib import Path
import subprocess
import tempfile

root = Path(__file__).resolve().parents[2]
with tempfile.TemporaryDirectory(prefix="joysens-panel-") as directory:
    executable = Path(directory) / "panel_test.exe"
    subprocess.run([
        "gcc", "-std=gnu99", "-Wall", "-Wextra", "-fstack-protector-all",
        "-I", str(root / "src"),
        str(root / "src/panel.c"),
        str(root / "tests/host/panel_test.c"),
        "-o", str(executable),
    ], check=True)
    subprocess.run([str(executable)], check=True)
