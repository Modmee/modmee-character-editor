"""Check which changes invalidate rendered pictures and published bundles."""
from pathlib import Path
from tempfile import TemporaryDirectory
from types import SimpleNamespace
from unittest.mock import patch
import sys
import unittest
import hashlib
import os

root = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(root / 'tools/previews'))
import inputs


class PreviewCacheKeys(unittest.TestCase):
    def setUp(self):
        self.temp = TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.root = Path(self.temp.name)
        for name in inputs.SCRIPTS:
            (self.root / name).write_text(name, encoding='utf8')
        for name in ('three.js', 'node.exe', 'browser.exe', 'catalog.inc'):
            (self.root / name).write_text(name, encoding='utf8')
        self.a = SimpleNamespace(three=self.root / 'three.js', node=self.root / 'node.exe',
                                 browsers=[self.root / 'browser.exe'], catalog=[self.root / 'catalog.inc'])
        self.here = patch.object(inputs, 'HERE', self.root)
        self.here.start()
        self.addCleanup(self.here.stop)

    def test_installer_changes_do_not_discard_rendered_cards(self):
        engine = inputs.tool_key(self.a, include_catalog=False)
        bundle = inputs.tool_key(self.a)
        (self.root / 'install_cards.py').write_text('new backup policy', encoding='utf8')
        self.assertEqual(engine, inputs.tool_key(self.a, include_catalog=False))
        self.assertEqual(bundle, inputs.tool_key(self.a))

    def test_bundle_rejects_linked_generation_files(self):
        folder = self.root / 'pack'
        folder.mkdir()
        token = 'a' * 64
        generation = folder / token
        generation.mkdir()
        (folder / 'current').write_text(token, encoding='ascii')
        inputs.safe_bundle(folder)
        original = self.root / 'outside'
        original.write_bytes(b'not a pack')
        try:
            os.link(original, generation / 'stock.msc')
        except OSError as exc:
            self.skipTest(str(exc))
        with self.assertRaises(ValueError):
            inputs.safe_bundle(folder)

    def test_discovery_changes_do_not_discard_rendered_cards(self):
        engine = inputs.tool_key(self.a, include_catalog=False)
        for name in ('inputs.py', 'previews.py'):
            (self.root / name).write_text('new discovery ' + name, encoding='utf8')
        self.assertEqual(engine, inputs.tool_key(self.a, include_catalog=False))

    def test_legacy_key_reconstructs_the_previous_release(self):
        import PIL
        old_inputs = (self.root / 'inputs.py').read_bytes()
        old_install = (self.root / 'install_cards.py').read_bytes()
        old_generate = (self.root / 'generate.py').read_bytes()
        paths = [self.root / p for p in inputs.SCRIPTS] + [self.a.three, self.a.node, *self.a.browsers]
        sha = lambda data: hashlib.sha256(data).hexdigest()
        def previous_key(catalog):
            files = paths + (self.a.catalog if catalog else [])
            return inputs.digest(inputs.encode([PIL.__version__, sys.version,
                                 [(p.name, inputs.filehash(p)) for p in files]]))
        expected = [previous_key(False), previous_key(True)]
        (self.root / 'inputs.py').write_text('new inputs', encoding='utf8')
        (self.root / 'install_cards.py').write_text('new installer', encoding='utf8')
        (self.root / 'generate.py').write_text('reviewed cache adapter', encoding='utf8')
        with patch.object(inputs, 'LEGACY_SCRIPT_HASHES', [('lf', sha(old_inputs), sha(old_install))]), \
             patch.object(inputs, 'LEGACY_GENERATE_HASHES', {'lf': sha(old_generate)}), \
             patch.object(inputs, 'COMPAT_GENERATE_HASH', sha(b'reviewed cache adapter')):
            self.assertEqual([inputs.legacy_tool_keys(self.a, False)[0],
                              inputs.legacy_tool_keys(self.a, True)[0]], expected)
            (self.root / 'generate.py').write_text('unreviewed renderer', encoding='utf8')
            self.assertEqual(inputs.legacy_tool_keys(self.a, False), [])

    def test_verified_legacy_card_is_reused_for_the_same_row(self):
        import generate
        import io
        from PIL import Image
        row = {'body': 'female', 'item': '0300020b', 'state': '44e21c90', 'asset': 'mesh'}
        base = {'mesh': 'one'}
        token = inputs.digest(inputs.encode(['story', inputs.digest(inputs.encode(base)), row]))
        legacy = self.root / 'old'
        card = legacy / token[:2] / (token + '.png')
        image = io.BytesIO()
        Image.new('RGBA', (192, 192), (30, 60, 90, 255)).save(image, format='PNG')
        generate.store_card(card, image.getvalue(), 'png')
        paths = {}
        with patch.object(generate, 'render', side_effect=AssertionError('unexpected render')):
            generate.fill(SimpleNamespace(format='png'), 'story', {'row': row}, base,
                          self.root / 'new', paths, self.root, lambda: None, fallback=[legacy])
        self.assertEqual(paths, {'row': card})

    def test_renderer_and_tool_changes_invalidate_cards(self):
        for name in ('render.mjs', 'serve.mjs', 'three.js', 'node.exe', 'browser.exe'):
            with self.subTest(name=name):
                engine = inputs.tool_key(self.a, include_catalog=False)
                (self.root / name).write_text('changed ' + name, encoding='utf8')
                self.assertNotEqual(engine, inputs.tool_key(self.a, include_catalog=False))

    def test_catalog_changes_only_invalidate_the_bundle(self):
        engine = inputs.tool_key(self.a, include_catalog=False)
        bundle = inputs.tool_key(self.a)
        (self.root / 'catalog.inc').write_text('changed selection', encoding='utf8')
        self.assertEqual(engine, inputs.tool_key(self.a, include_catalog=False))
        self.assertNotEqual(bundle, inputs.tool_key(self.a))

    def test_shared_tool_snapshot_matches_fresh_keys(self):
        tools = inputs.tool_hashes(self.a)
        self.assertEqual(inputs.tool_key(self.a), inputs.tool_key(self.a, tools=tools))
        (self.root / 'node.exe').write_text('new node', encoding='utf8')
        self.assertNotEqual(inputs.tool_key(self.a), inputs.tool_key(self.a, tools=tools))


if __name__ == '__main__':
    unittest.main()
