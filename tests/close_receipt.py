"""Compile the outfit close receipt regression."""
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory

root = Path(__file__).resolve().parents[1]
with TemporaryDirectory() as tmp:
    exe = Path(tmp) / 'close_receipt'
    subprocess.run(['clang++', '-std=c++20', '-I', str(root / 'source/src'),
                    str(root / 'tests/close_receipt.cpp'), '-o', str(exe)], check=True)
    subprocess.run([str(exe)], check=True)
