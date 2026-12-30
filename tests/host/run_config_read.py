"""Run the PSP configuration reader against host file I/O on Windows."""
from pathlib import Path
import subprocess
import shutil
import tempfile

root = Path(__file__).resolve().parents[2]
with tempfile.TemporaryDirectory(prefix="joysens-test-") as temporary:
    temp = Path(temporary)
    executable = temp / "config_read_test.exe"
    command = [
        "gcc", "-std=gnu99", "-fstack-protector-all", "-DRELEASE",
        "-Dsscanf=joy_scan", "-Dstrcasecmp=joy_strcasecmp",
        "-Dstrncasecmp=joy_strncasecmp", "-Dasm(...)=",
        "-I", str(root / "tests/host"),
        "-I", str(root / "src"), str(root / "tests/host/config_read_test.c"),
        str(root / "src/config.c"), str(root / "src/kernelLibcEx.c"),
        "-o", str(executable),
    ]
    subprocess.run(command, check=True)
    subprocess.run([str(executable), str(temp / "test.ini")], check=True)
    shipped_ini = temp / "shipped.ini"
    shutil.copyfile(root / "release/SEPLUGINS/joysens.ini", shipped_ini)
    subprocess.run([str(executable), str(shipped_ini), "shipped"], check=True)
