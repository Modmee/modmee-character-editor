# SPDX-License-Identifier: GPL-3.0-or-later
"""Linux replay. Optional argument is a reviewed external VF 0.4.0 or 0.4.1 checkout."""
from pathlib import Path
import subprocess
import sys
import tempfile

root = Path(__file__).resolve().parents[1]
with tempfile.TemporaryDirectory() as dest:
    exe = Path(dest) / "vf_test"
    cmd = ["clang++", "-std=c++20", "-Wall", "-Wextra", "-Werror", "-I", root/"source/src",
           root/"tests/vf_outfit.cpp", "-o", exe]
    if len(sys.argv) > 1:
        vf = Path(sys.argv[1]).resolve()
        assert subprocess.check_output(["git", "-C", vf, "rev-parse", "HEAD"], text=True).strip() in (
            "7a3758da9ace36fcf49d7d61e9d32e7fe149c4d4", "32b3e24e069686212593afce0d09ce7d181dbb60")
        assert not subprocess.check_output(["git", "-C", vf, "status", "--porcelain"])
        cmd += ["-DMMVF_PIN", "-fdeclspec", "-Wno-ignored-attributes", "-I", vf/"include",
                "-I", vf/"src/win", vf/"src/win/layer_api.cpp", vf/"src/layers.cpp"]
    subprocess.run(cmd, check=True)
    subprocess.run([exe], check=True)
