"""Compile the editor close ordering regression."""
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory

root = Path(__file__).resolve().parents[1]
with TemporaryDirectory() as tmp:
    exe = Path(tmp) / 'close_order'
    subprocess.run(['clang++', '-std=c++20', '-I', str(root / 'source/src'),
                    str(root / 'tests/close_order.cpp'), '-o', str(exe)], check=True)
    subprocess.run([str(exe)], check=True)
