"""The published atlas advisory must block builds unless both artifacts prove exclusion."""
import io
import sys
import unittest
from pathlib import Path
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "Tools"))
from deps import review
from package import verify_bitmap_text

ATLAS = {'id': 'CVE-2026-145773'}
BITMAP = 'T DrawTextEx\nT GetFontDefault\nT LoadFontDefault\n'


class Dependencies(unittest.TestCase):
    def setUp(self):
        # Keep fixture messages separate from live GitHub audit annotations.
        capture = patch('sys.stdout', new_callable=io.StringIO)
        capture.start()
        self.addCleanup(capture.stop)

    def test_both_platforms_required(self):
        with patch('package.subprocess.check_output', return_value=BITMAP) as nm:
            review([{'vulns': [ATLAS]}, {}])
            self.assertEqual(nm.call_count, 2)
            self.assertEqual({c.args[0][-1].name for c in nm.call_args_list},
                             {'CipherCove.exe', 'CipherCove'})

    def test_unsafe_or_unverifiable(self):
        for bad in ('', BITMAP+'T GenImageFontAtlas\n', BITMAP+'T LoadFontFromMemory\n'):
            for binaries in ([BITMAP,bad], [bad,BITMAP]):
                with patch('package.subprocess.check_output', side_effect=binaries):
                    with self.assertRaises(SystemExit):
                        verify_bitmap_text()

    def test_unrelated_findings_and_incomplete_data(self):
        other = {'id': 'OTHER-1'}
        for response in ([], [{}, {'next_page_token': 'next'}], [{}, {'vulns': [ATLAS]}],
                         [{'vulns': [other]}, {}], [{'vulns': [ATLAS, other]}, {}]):
            with patch('package.subprocess.check_output', return_value=BITMAP):
                with self.assertRaises(SystemExit):
                    review(response)


if __name__ == '__main__':
    unittest.main()
