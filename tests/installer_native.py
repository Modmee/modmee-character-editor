"""Exercise native and hosted VISE destinations using the real installer and inert files."""
import hashlib
import os
from pathlib import Path
import shutil
import subprocess
import tempfile

root = Path(__file__).resolve().parents[1]
csc = Path(os.environ.get("SystemRoot", "/none")) / "Microsoft.NET/Framework64/v4.0.30319/csc.exe"
if csc.is_file():
    build, start = [str(csc), "/nologo"], []
elif shutil.which("mcs") and shutil.which("mono"):
    build, start = ["mcs", "-langversion:5"], ["mono"]
else:
    print("SKIP installer_native needs Framework csc or mcs and mono")
    raise SystemExit(0)

with tempfile.TemporaryDirectory(prefix="modmee-native-") as work:
    tmp = Path(work)
    sources = []
    for name in ("Installation.cs", "LmbConfig.cs", "Transaction.cs"):
        source = (root / "installer" / name).read_text(encoding="utf-8")
        if name == "Installation.cs" and os.sep != "\\":
            # Same Files.At separator adjustment as installer_aside.py.
            line = "root.TrimEnd('\\\\') + \"\\\\\", StringComparison.OrdinalIgnoreCase"
            assert source.count(line) == 1
            source = source.replace(line, "root.TrimEnd('/') + \"/\", StringComparison.OrdinalIgnoreCase")
        (tmp / name).write_text(source, encoding="utf-8")
        sources.append(str(tmp / name))
    rows = []
    for leaf in ("modmee.asi", "modmee_core/modmee_core.dll"):
        key = "editor/plugins/" + leaf
        path = tmp / "payload" / key
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(b"fixture")
        rows.append(hashlib.sha256(path.read_bytes()).hexdigest() + "  " + key)
    (tmp / "files").write_text("\n".join(rows) + "\n", encoding="ascii")
    subprocess.run([*build, "/warnaserror+", "/target:exe", "/out:native.exe", "/resource:files,files",
                    "/reference:System.Web.Extensions.dll", *sources, str(root / "tests/installer_native.cs")],
                   cwd=tmp, check=True)
    subprocess.run([*start, str(tmp / "native.exe")], cwd=tmp, check=True, timeout=60)
