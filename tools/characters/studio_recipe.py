"""Rebuild only a private, reviewed character snapshot. Never edit an input GLB."""
import copy
import hashlib
import io
import re
from PIL import Image
import numpy as np
from material_colours import read, write, check, linear
from tools.custom_rig import unpack, pick


def checked(path, digest, limit):
    check(not path.is_symlink() and path.is_file() and path.stat().st_size <= limit, 'Missing studio file')
    data = path.read_bytes()
    check(hashlib.sha256(data).hexdigest() == digest, 'Studio input changed after review')
    return data


def assembly(path, layer):
    model = hashlib.sha256(path.read_bytes()).hexdigest()
    if not layer:
        return model
    return hashlib.sha256((model+'|'+layer['mode']+'|'+layer['sha256']).encode('ascii')).hexdigest()


def revise(job, digest, source, dest, finished=False):
    recipe = checked(job/'operations.txt', digest, 65536)
    doc, data = read(source)
    views = doc.setdefault('bufferViews', [])
    materials = doc.setdefault('materials', [])
    meshes = doc['meshes']
    changed = {}
    seen = set()

    def append(payload):
        data.extend(bytes(-len(data) % 4))
        check(len(data)+len(payload) <= 256 << 20, 'Reduce model or PNG size')
        views.append(dict(buffer=0, byteOffset=len(data), byteLength=len(payload)))
        data.extend(payload)
        data.extend(bytes(-len(data) % 4))
        return len(views)-1

    layer = None
    clothing = []
    rows = recipe.decode('ascii').splitlines()
    if rows and rows[0].startswith('layer '):
        from tools.layers import Layer
        from tools.wholechar import NAMES
        check(not finished, 'A finished rig cannot take another layer. Use the original model')
        _, mode, sha = rows.pop(0).split()
        check(re.fullmatch('[0-9a-f]{64}', sha) and mode in ['aligned', 'fit', *NAMES], 'Invalid extra layer')
        # The library never receives an unreviewed input path. The converter
        # gets a hash-checked snapshot in its private temporary directory.
        snapshot = dest.parent/'extra.glb'
        with snapshot.open('xb') as f:
            f.write(checked(job/(sha+'.glb'), sha, 64 << 20))
        other, blob = read(snapshot)
        ext = other.get('extensions', {})
        check(not {'VRM', 'VRMC_vrm'}.intersection(ext), 'Review avatar conditions on the original first')
        layer = dict(sha256=sha, mode=mode, asset=other['asset'])
        del blob, other
        clothing.append(Layer(snapshot, 'rigid', NAMES.index(mode)) if mode in NAMES else Layer(snapshot, mode))
    for row in rows:
        fields = row.split()
        check(len(fields) in (3, 9), 'Invalid studio operation')
        ni, pi = map(int, fields[:2])
        check((ni, pi) not in seen and ni >= 0 and pi >= 0 and len(seen) < 1024, 'Invalid part')
        seen.add((ni, pi))
        node = pick(doc['nodes'], ni)
        if ni not in changed:
            mesh = pick(meshes, node['mesh'])
            check(len(meshes) < 8192, 'Too many meshes')
            # Shallow clone the mesh, deep clone only changed primitives.
            clone = dict(mesh, primitives=list(mesh['primitives']))
            changed[ni] = clone
            node['mesh'] = len(meshes)
            meshes.append(clone)
        parts = changed[ni]['primitives']
        part = copy.deepcopy(pick(parts, pi))
        if len(fields) == 3:
            check(fields[2] == 'hide', 'Invalid visibility')
            parts[pi] = None
            continue
        parts[pi] = part
        scale, offset = list(map(int, fields[2:5])), list(map(int, fields[5:8]))
        check(all(60 <= n <= 150 for n in scale) and all(abs(n) <= 150 for n in offset), 'Invalid fit')
        attrs = part['attributes']
        if scale != [100]*3 or any(offset):
            pos = unpack(doc, data, attrs['POSITION'], 'VEC3').astype(float)
            center = (pos.max(axis=0)+pos.min(axis=0))/2
            pos = ((pos-center)*(np.array(scale)/100)+center+np.array(offset)/1000).astype('<f4')
            check(np.isfinite(pos).all(), 'Invalid edited positions')
            attrs['POSITION'] = len(doc['accessors'])
            doc['accessors'].append(dict(bufferView=append(pos.tobytes()), componentType=5126, count=len(pos),
                                         type='VEC3', min=pos.min(axis=0).tolist(), max=pos.max(axis=0).tolist()))
        paint = fields[8]
        if paint == 'keep':
            continue
        mat = copy.deepcopy(pick(materials, part['material'])) if 'material' in part else {}
        mat.get('extensions', {}).pop('KHR_materials_pbrSpecularGlossiness', None)
        attrs.pop('COLOR_0', None)
        pbr = mat.setdefault('pbrMetallicRoughness', {})
        alpha = pbr.get('baseColorFactor', [1]*4)[3]
        if re.fullmatch('[0-9a-fA-F]{6}', paint):
            pbr.pop('baseColorTexture', None)
            pbr['baseColorFactor'] = [linear(x) for x in bytes.fromhex(paint)]+[alpha]
        else:
            check(re.fullmatch('[0-9a-f]{64}', paint), 'Invalid private texture')
            png = checked(job/(paint+'.png'), paint, 32 << 20)
            with Image.open(io.BytesIO(png), formats=['PNG']) as image:
                check(max(image.size) <= 2048, 'Oversized map')
                image.verify()
            images = doc.setdefault('images', [])
            textures = doc.setdefault('textures', [])
            images.append(dict(bufferView=append(png), mimeType='image/png'))
            textures.append(dict(source=len(images)-1))
            pbr.setdefault('baseColorTexture', {})['index'] = len(textures)-1
            pbr['baseColorFactor'] = [1, 1, 1, alpha]
        part['material'] = len(materials)
        materials.append(mat)
    for ni, mesh in changed.items():
        mesh['primitives'] = [part for part in mesh['primitives'] if part is not None]
        if not mesh['primitives']:
            node = doc['nodes'][ni]
            index = node.pop('mesh')
            node.pop('skin', None)
            meshes[index] = meshes[0]
    doc['buffers'][0]['byteLength'] = len(data)
    write(dest, doc, data)
    return assembly(dest, layer), layer, clothing
