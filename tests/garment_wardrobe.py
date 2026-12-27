# SPDX-License-Identifier: GPL-3.0-or-later
"""Offline with synthetic data only. See GARMENT-STUDIO.md for build commands."""
import hashlib
import json
from pathlib import Path
import subprocess
import sys
import tempfile
from zipfile import ZipFile

if len(sys.argv) == 1:
    # check_editor.py --all needs no external validator or installed assets.
    repo = Path(__file__).resolve().parents[1]
    with tempfile.TemporaryDirectory() as directory:
        programs = []
        for name, folder in (("exporter", "source/src"), ("fixture", "tests")):
            target = Path(directory) / name
            subprocess.run(["clang++", "-std=c++20", "-Wall", "-Wextra", "-Werror",
                            "-I", repo / "source/src", repo / folder / "garment_wardrobe.cpp",
                            "-o", target], check=True)
            programs.append(target)
        subprocess.run([sys.executable, "-IB", __file__, *programs], check=True)
    sys.exit(0)
if not __debug__ or len(sys.argv) not in (3, 4):
    sys.exit("python tests/garment_wardrobe.py EXPORTER FIXTURE [TRUSTED_VF_CLI]")
exporter, fixture, *validator = [Path(p).resolve() for p in sys.argv[1:]]
counts = {"accepted": 0, "refused": 0, "pin": 0}


def run(exe, *args, ok=True):
    r = subprocess.run([exe, *args], capture_output=True, check=False)
    msg = (r.stdout + r.stderr).decode("utf-8", "replace")
    assert r.returncode == (0 if ok else 1), (exe, args, r.returncode, msg)
    if exe == exporter:
        counts["accepted" if ok else "refused"] += 1
        assert ("Draft only:" if ok else "No draft:") in msg, msg
    if exe in validator:
        counts["pin"] += 1
    return msg


def snapshot(folder):
    return {p.relative_to(folder): hashlib.sha256(p.read_bytes()).digest()
            for p in folder.rglob("*") if p.is_file()}


with tempfile.TemporaryDirectory() as temp:
    root = Path(temp).resolve()
    plugins = root / "plugins"
    run(fixture, plugins)
    library = plugins / "modmee_garments" / "library"
    top = next((library / "lucia").iterdir())
    vest = next((library / "jason").iterdir())
    pic = next(top.glob("additem-gp*"))
    ini = plugins / "modmee.ini"
    before = snapshot(plugins)
    packs = root / "drafts"
    packs.mkdir()
    first = packs / "atelier.tidal"
    second = packs / "test.vests"
    author = 'Workshop "A" \\ Montréal'

    def export(out, ok=True, extra=(), **changes):
        fields = dict(entry=top, out=out, item="wrap", author=author, finish="Indigo", price="1",
                      supplier="11111111", rack="22222222", anchor="33333333", appearance="picture")
        fields.update(changes)
        argv = [a for k, v in fields.items() for a in ("--" + k, v)]
        return run(exporter, *argv, *extra, ok=ok)

    def reject(**changes):
        out = root / "negative" / first.name
        out.parent.mkdir(exist_ok=True)
        msg = export(out, ok=False, **changes)
        assert not out.exists()
        return msg

    assert "f0bbeace" in export(first)
    assert "jason plain" in export(second, entry=vest, item="vest", appearance="plain",
                                    template="1234ACDC", price="10000000")
    assert "lucia plain" in export(packs / "test.plain", appearance="plain")
    assert "f0bbeace" in export(root / first.name, price="1200", name="New name", finish="New finish")
    (root / "another").mkdir()
    assert "48f90167" in export(root / "another" / first.name, item="wrap_pleated")
    manifest = first / "wardrobe.json"
    assert list(first.iterdir()) == [manifest]
    data = json.loads(manifest.read_bytes())
    assert data == {"version": 1, "author": author, "namespace": first.name, "items": [{
        "id": "wrap", "actor": "lucia", "name": "Cotton top", "finish": "Indigo", "template": "33333333",
        "price": 1, "shop": {"supplier": "11111111", "rack": "22222222", "anchor": "33333333"},
        "source": {"type": "modmee", "entry": top.name, "appearance": "picture"}}]}
    item = json.loads((second / "wardrobe.json").read_bytes())["items"][0]
    assert item["actor"] == "jason" and item["template"] == "1234acdc" and item["price"] == 10000000
    assert snapshot(plugins) == before
    # Replay both documented examples and compare each emitted field.
    examples = root / "examples"
    examples.mkdir()
    for path, key, entry, appearance, finish, price, ids in (
            ("studio.summer", "cotton_blue", top, "picture", "Indigo", "350", ("64C9E6B1", "19ED5F51", "56D431CB")),
            ("studio.work", "vest", vest, "plain", "Slate", "125", ("383E56DB", "85F1E418", "058C8F69"))):
        export(examples / path, entry=entry, item=key, author="My Studio", finish=finish,
               appearance=appearance, layer="top" if entry==top else "outerwear", price=price, supplier=ids[0], rack=ids[1], anchor=ids[2])
        doc = json.loads((examples / path / "wardrobe.json").read_bytes())
        assert doc["namespace"] == path and doc["author"] == "My Studio"
        assert doc["items"] == [dict(id=key, actor=entry.parent.name, name="Cotton top" if entry==top else "Work vest",
                                     finish=finish, layer="top" if entry==top else "outerwear", price=int(price), template=ids[2].lower(),
                                     shop=dict(zip(("supplier", "rack", "anchor"), (x.lower() for x in ids))),
                                     source=dict(type="modmee", appearance=appearance, entry=entry.name))]
    if validator:
        assert "2 product(s), 0 error(s)" in run(validator[0], "check", examples, plugins)
    print("PASS example drafts for Lucia picture and Jason plain")
    reject(layer="nonsense")
    reject(layer="outerwear", anchor="56D431CB")
    reject(layer="top", template="058C8F69")
    reject(entry=vest, appearance="plain", anchor="56D431CB")
    original = snapshot(packs)
    export(first, ok=False, name="Do not overwrite")
    assert snapshot(packs) == original
    for bad in ("con.one", "team.lpt0", "bad", "Upper.case", "_a.b", "too.many.parts", "a." + "b"*25):
        export(root / bad, ok=False)
        assert not (root / bad).exists()
    export(plugins / "test.install", ok=False)
    export(top / "test.overwrite", ok=False)
    for change in (dict(item="aux"), dict(item="com7"), dict(item="../bad"), dict(item="x"*25),
                   dict(anchor="FFFFFFFF"), dict(supplier="00000000"), dict(rack="0x123456"),
                   dict(template="f0bbeace"), dict(anchor="F0BBEACE"), dict(price="0"),
                   dict(price="1.0"), dict(price="10000001"), dict(price="-1"), dict(name="Indigo"),
                   dict(name=" padded"), dict(author="é"*41), dict(finish="é"*33), dict(finish="bad\n"),
                   dict(entry=vest), dict(appearance="auto"), dict(extra=["--item", "other"]),
                   dict(extra=["--unknown", "1"]), dict(extra=["--name"])):
        reject(**change)

    if validator:
        vf = validator[0]
        assert "F0BBEACE" in run(vf, "id", first.name, "wrap")
        assert "3 product(s), 0 error(s)" in run(vf, "check", packs, plugins)
        assert "must be resident" in run(vf, "inspect", first, plugins)
        run(vf, "pack", first, root / "result.zip")
        with ZipFile(root / "result.zip") as z:
            member = "plugins/ViceFramework/packs/atelier.tidal/wardrobe.json"
            assert z.namelist() == [member] and z.read(member) == manifest.read_bytes()
        assert "unchecked" in run(vf, "inspect", first)
        # A product may not shadow a different pack's stock dependency.
        export(packs / "test.conflict", template="F0BBEACE", appearance="plain")
        assert "shadows source" in run(vf, "check", packs, plugins, ok=False)

    for encoding in ("utf-8-sig", "utf-16", "utf-16-be"):
        ini.write_bytes((b"\xfe\xff" if encoding == "utf-16-be" else b"") +
                        "game_wardrobe=0\n Game_Wardrobe = 1 ; conflict\n".encode(encoding))
        assert "game_wardrobe" in reject()
        if validator:
            run(vf, "inspect", first, plugins, ok=False)
    ini.write_bytes(b"game_wardrobe=0\ngarment_picture=0\n")
    assert "garment_picture" in reject()
    export(root / "test.nopic", appearance="plain")
    ini.write_bytes(b"game_wardrobe=0\ngarment_picture=1\n")
    export(root / "test.enabled")
    ini.unlink()

    # All mutations are confined to this test's own temporary fixtures.
    for p in (top / "CREDIT.txt", top / "fit.mgf", top / "plan.txt", pic / "picture.txt",
              pic / "picture.ttpf", pic / "manifest.txt", pic / "additem.txt", next(pic.glob("*+lo.zdd"))):
        raw = p.read_bytes()
        p.write_bytes(raw[:-1] + bytes([raw[-1] ^ 1]))
        reject()
        if validator and p.suffix in (".ttpf", ".zdd"):
            # The pinned CLI checks model metadata, not payload hashes or Modmee's texture file.
            run(vf, "inspect", first, plugins)
        p.write_bytes(raw)
    entry = top / "entry.txt"
    content = entry.read_bytes()
    for bad in (content.replace(b"lead lucia", b"lead jason"), content + b"end\n",
                content.replace(b"end\n", b"lead lucia\nend\n"), content.replace(b"picture_kit ", b"other ")):
        entry.write_bytes(bad)
        reject()
    entry.write_bytes(content)
    # Keep every recorded digest consistent and change just a material
    # reference. A file hash alone cannot tell which texture it uses.
    mesh = next(pic.glob("*+hi.zdd"))
    raw = mesh.read_bytes()
    index = pic / "manifest.txt"
    table = index.read_bytes()

    def digest(b):
        return hashlib.sha256(b).hexdigest().encode()

    changed = bytearray(raw)
    changed[16 + 216] ^= 1
    mesh.write_bytes(changed)
    updated = table.replace(digest(raw), digest(changed))
    index.write_bytes(updated)
    entry.write_bytes(content.replace(digest(table), digest(updated)))
    assert "different picture" in reject()
    if validator:
        run(vf, "inspect", first, plugins)
    mesh.write_bytes(raw)
    index.write_bytes(table)
    entry.write_bytes(content)
    # Reuse a valid kit as a stock template, then try an explicit wrong actor.
    assert "collision" in reject(template="6561f010")
    if validator:
        invalid = root / "test.invalid"
        invalid.mkdir()
        data["namespace"] = invalid.name
        data["items"][0]["actor"] = "jason"
        (invalid / "wardrobe.json").write_text(json.dumps(data), encoding="utf-8")
        run(vf, "inspect", invalid, plugins, ok=False)
    low = next(vest.glob("additem-*/*o_alt_00+lo.zdd"))
    saved = low.read_bytes()
    low.unlink()
    reject(entry=vest, appearance="plain")
    if validator:
        run(vf, "inspect", second, plugins, ok=False)
    try:
        low.symlink_to(next(low.parent.glob("*+hi.zdd")))
    except OSError:
        print("Symlinks unavailable, link checks skipped")
    else:
        reject(entry=vest, appearance="plain")
        low.unlink()
        link = root / "alias"
        link.symlink_to(plugins, target_is_directory=True)
        reject(entry=link / top.relative_to(plugins))
        export(link / "test.alias", ok=False)
        link.unlink()
    low.write_bytes(saved)
    assert snapshot(plugins) == before
    assert counts["accepted"] == (10 if validator else 9)
    assert counts["refused"] >= 56 and counts["pin"] == (15 if validator else 0)
    print("PASS", counts)
