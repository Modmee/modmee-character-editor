"""Stock geometry must stay unavailable, including through direct converter requests."""
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory

root = Path(__file__).resolve().parents[1]
src = root / 'source/src'
with TemporaryDirectory() as temp:
    folder = Path(temp)
    exe, plugins = folder/'helper', folder/'plugins'
    plugins.mkdir()
    subprocess.run(['clang++', '-std=c++20', '-I', src, src/'garment_studio/helper_main.cpp',
                    '-o', exe], check=True)
    for cmd in ('stock-copy', 'stock-edit', 'stock-save'):
        p = subprocess.run([exe, cmd, '--plugins', plugins, '--source', '0'*64,
                            '--contour', '1', '--preview', '0'*64], cwd=folder,
                           capture_output=True, text=True)
        assert p.returncode == 2 and 'FAIL unknown command' in p.stdout, (cmd, p.stdout)
        assert not list(plugins.rglob('*'))
    print('PASS converter refuses stock geometry requests with no output files')
