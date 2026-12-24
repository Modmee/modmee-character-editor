"""Resume a sealed story index after SixNG leaves additional work files."""
import os
from pathlib import Path
import sys
import tempfile
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools/previews'))
import generate


class IndexResumeTests(unittest.TestCase):
    def make_index(self, parent):
        root = Path(parent) / 'index'
        (root / 'work/index').mkdir(parents=True)
        (root / 'work/index/sealed.json').write_text('original')
        (root / 'parts.json').write_text('parts')
        with generate.cwd(root):
            generate.checkpoint(10)
        return root

    def test_extra_work_is_preserved_without_rebuilding(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = self.make_index(tmp)
            extra = root / 'work/index/interrupted.json'
            extra.write_text('partial')
            with patch.object(generate, 'six', side_effect=AssertionError('unexpected rebuild')):
                generate.metadata(root, False, None, None)
            self.assertTrue((root / 'parts.json').is_file())
            self.assertFalse(extra.exists())
            saved = list(Path(tmp).glob('unused-work-*/work/index/interrupted.json'))
            self.assertEqual(len(saved), 1)
            self.assertEqual(saved[0].read_text(), 'partial')
            with patch.object(generate, 'six', side_effect=AssertionError('unexpected rebuild')):
                generate.metadata(root, False, None, None)

    def test_changed_sealed_file_still_rebuilds(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = self.make_index(tmp)
            (root / 'work/index/sealed.json').write_text('changed')
            with patch.object(generate, 'six', side_effect=RuntimeError('rebuild')):
                with self.assertRaisesRegex(RuntimeError, 'rebuild'):
                    generate.metadata(root, False, None, None)
            self.assertTrue(list(Path(tmp).glob('unused-*')))

    def test_extra_outside_work_still_rebuilds(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = self.make_index(tmp)
            (root / 'unexpected.json').write_text('extra')
            with patch.object(generate, 'six', side_effect=RuntimeError('rebuild')):
                with self.assertRaisesRegex(RuntimeError, 'rebuild'):
                    generate.metadata(root, False, None, None)


if __name__ == '__main__':
    unittest.main()
