"""Compile the game independent camera bone cache regression."""
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory

root = Path(__file__).resolve().parents[1]
with TemporaryDirectory() as tmp:
    exe = Path(tmp) / 'camera_bone_cache'
    subprocess.run(['clang++', '-std=c++20', '-I', str(root / 'source/src'),
                    str(root / 'tests/camera_bone_cache.cpp'), '-o', str(exe)], check=True)
    subprocess.run([str(exe)], check=True)
