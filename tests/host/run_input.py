"""Test input mapping, remap modes 0..6, controls, and config loading (FULL and LITE)."""
from pathlib import Path
import shutil
import subprocess
import tempfile

root = Path(__file__).resolve().parents[2]
with tempfile.TemporaryDirectory(prefix="joysens-input-") as directory:
    temp = Path(directory)
    shipped = temp / "shipped.ini"
    bad = temp / "bad.ini"
    shutil.copyfile(root / "release/SEPLUGINS/joysens.ini", shipped)

    variants = [
        ("full", ["-DCONFIG", "-DRELEASE"], [
            str(root / "src/joy_core.c"),
            str(root / "src/panel.c"),
            str(root / "src/save_config.c"),
            str(root / "src/config.c"),
            str(root / "src/kernelLibcEx.c"),
        ]),
        ("lite", ["-DCONFIG", "-DRELEASE", "-DJOYSENS_LITE", "-DCONFIG_NOSAVE"], [
            str(root / "src/joy_core.c"),
            str(root / "src/config.c"),
            str(root / "src/kernelLibcEx.c"),
        ]),
    ]

    for name, defines, sources in variants:
        executable = temp / f"input_test_{name}.exe"
        cmd = [
            "gcc", "-std=gnu99", "-Wall", "-Wextra", "-fstack-protector-all",
            *defines,
            "-Dsscanf=joy_scan", "-Dstrcasecmp=joy_strcasecmp",
            "-Dstrncasecmp=joy_strncasecmp", "-Dasm(...)=",
            "-I", str(root / "tests/host"), "-I", str(root / "src"),
            *sources,
            str(root / "tests/host/input_test.c"),
            "-lm",
            "-o", str(executable),
        ]
        subprocess.run(cmd, check=True)
        subprocess.run([str(executable), str(shipped), str(bad)], check=True)
