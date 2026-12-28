"""F5 production rows to fresh library, slot and VF v1 pack. Synthetic fixtures only.
Pass compiled f5_design (-DMGS_TEST_PINS), helper_main (unmodified production
build), garment_wardrobe fixture and a pinned VF CLI, in that order.
"""
import hashlib
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile
from _browser_character import textured
import _garment_fixtures as fixtures


def main(driver, helper, fixture, validator):
    assert hashlib.sha256(validator.read_bytes()).hexdigest() == '2f30ad907b7586712be53a798b89bf5a0a34c5b1dd82b3a906baa17aa167637c'
    with tempfile.TemporaryDirectory() as tmp:
        home = Path(tmp)
        plugins = home/'plugins'
        subprocess.run([fixture, plugins], check=True)
        (plugins/'ViceFramework'/'packs').mkdir(parents=True)
        (plugins/'ViceFramework'/'disable-wardrobe.txt').touch()
        (plugins/'ViceFramework.asi').touch()
        (plugins/'modmee_core').mkdir()
        (plugins/'modmee_core'/'character.bin').write_bytes(b'inert module')
        (plugins/'modmee.asi').touch()
        (plugins/'modmee_people.txt').write_text('fixture=1')
        rig = home/'rig'
        rig.mkdir()
        pins = {}
        for name, (data, virtual) in {**fixtures.body_files(2, True), **fixtures.carrier_files()}.items():
            if name.startswith('gilet'):
                data, virtual = textured(data, virtual)
            (rig/(name+'.zdd')).write_bytes(data)
            pins[name] = (virtual, hashlib.sha256(data).hexdigest().upper())
        actual = Path(__file__).resolve().parents[1]/'tools/characters/pack.py'
        pack = home/'pack.py'
        pack.write_text('# --studio-recipe\nimport runpy,sys\nsys.path.insert(0,'+repr(str(actual.parent))+')\n'
                        'from gta6imp import autofit\nassert autofit.REFERENCES.keys()=='+repr(pins)+'.keys()\n'
                        'autofit.REFERENCES='+repr(pins)+'\nrunpy.run_path('+repr(str(actual))+",run_name='__main__')\n")
        fx = home/'source & text'
        fx.mkdir()
        (fx/'sample.glb').write_bytes(fixtures.rigged_shirt_glb(full=True))
        (fx/'art.png').write_bytes(fixtures.png(8, 8, bytes([18, 34, 255, 255])*64))
        (fx/'mask.png').write_bytes(fixtures.png(8, 8, bytes([0, 0, 0, 255])*32+bytes([255]*4)*32))
        g = fixtures.Gltf()
        pos, nrm, uv, idx = fixtures.tube([((0, y, 0), 'y', .065, .06) for y in [0, .035, .065]],
                                          cap_start=True, cap_end=True)
        mesh = g.mesh('Cap', [dict(pos=pos, nrm=nrm, uv=uv, idx=idx, material=g.material('Blue', (.1, .2, .6, 1)))])
        g.doc['scenes'][0]['nodes'] = [g.node(name='Cap', mesh=mesh)]
        (fx/'cap.glb').write_bytes(g.glb())
        before = {file: file.read_bytes() for file in fx.iterdir()}
        env = dict(os.environ, MODMEE_MODEL_PYTHON=sys.executable, MODMEE_CHARACTER_PACK=str(pack),
                   MODMEE_FR1_RIG=str(rig), OPENBLAS_NUM_THREADS='1', OMP_NUM_THREADS='1')
        subprocess.run([driver, helper, plugins, fx], check=True, env=env, timeout=300)
        assert all(file.read_bytes() == value for file, value in before.items())
        credit = json.loads((plugins/'modmee_characters/0/CREDIT.json').read_bytes())
        assert credit['originalAssembly'] != credit['assembled'] and credit['sha256'] == credit['originalAssembly']
        assert credit['source'] == 'Synthetic / permitted'
        layer = json.loads((plugins/'modmee_characters/1/CREDIT.json').read_bytes())
        assert layer['studioLayer']['sha256'] == hashlib.sha256(before[fx/'cap.glb']).hexdigest()
        assert layer['studioLayer']['mode'] == 'Head' and layer['assembled'] != credit['assembled']
        assert layer['source'] == credit['source'] and layer['originalAssembly'] == credit['originalAssembly']
        packs = plugins/'ViceFramework'/'packs'
        manifest, = packs.glob('*/wardrobe.json')
        item, = json.loads(manifest.read_bytes())['items']
        assert item['id'] == 'look_3' and item['price'] == 425 and item['actor'] == 'lucia'
        assert item['source']['appearance'] == 'picture' and item['layer'] == 'top'
        result = subprocess.check_output([validator, 'check', packs, plugins], text=True)
        print(result)
        assert '1 product(s), 0 error(s)' in result
        for path in (plugins/'modmee_garments/drafts').glob('*/*/*'):
            subprocess.run([validator, 'check', path, plugins], check=True)
        print('PASS unchanged originals, edited assembly and credited new slot, pinned VF 0.4.0 reader')


if __name__ == '__main__':
    main(*(Path(arg).resolve() for arg in sys.argv[1:]))
