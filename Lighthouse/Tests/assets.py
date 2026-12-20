"""Ensure even same-size changes to build inputs stop packaging."""
import hashlib
import sys
import tempfile
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "Tools"))
from assets import verified, embed


class Resources(unittest.TestCase):
    def test_current(self):
        with tempfile.TemporaryDirectory() as tmp:
            embed(Path.cwd(), Path(tmp))
            self.assertTrue((Path(tmp) / 'assets.bin').is_file())

    def test_changes(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            manifest = root / 'approved'
            item = root / 'item'
            digest = hashlib.sha256(b'abc').hexdigest()
            manifest.write_text(f'{digest}  item\n')
            for value in (b'xyz', b'ab', b'abcd'):
                item.write_bytes(value)
                with self.assertRaises(ValueError):
                    list(verified(root, manifest))
            item.rename(root / 'other')
            (root / 'other').write_bytes(b'abc')
            item.symlink_to(root / 'other')
            with self.assertRaises(ValueError):
                list(verified(root, manifest))


if __name__ == '__main__':
    unittest.main()
