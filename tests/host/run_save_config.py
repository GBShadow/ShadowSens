"""Test atomic multi-field configuration saving against host file I/O."""
from pathlib import Path
import shutil
import subprocess
import tempfile

root = Path(__file__).resolve().parents[2]
with tempfile.TemporaryDirectory(prefix="joysens-save-") as directory:
    temp = Path(directory)
    executable = temp / "save_test.exe"
    subprocess.run([
        "gcc", "-std=gnu99", "-fstack-protector-all", "-DRELEASE",
        "-Dsscanf=joy_scan", "-Dstrcasecmp=joy_strcasecmp",
        "-Dstrncasecmp=joy_strncasecmp", "-Dasm(...)=",
        "-I", str(root / "tests/host"), "-I", str(root / "src"),
        str(root / "src/save_config.c"), str(root / "src/config.c"),
        str(root / "src/kernelLibcEx.c"),
        str(root / "tests/host/save_config_test.c"),
        "-o", str(executable),
    ], check=True)
    shipped = temp / "joysens.ini"
    shutil.copyfile(root / "release/SEPLUGINS/joysens.ini", shipped)
    subprocess.run([str(executable), str(shipped)], check=True)
