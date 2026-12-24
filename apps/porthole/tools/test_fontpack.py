#!/usr/bin/env python3
"""The packed glyph that host/test_gfx565.cpp draws, from the packer's side."""

import unittest

from fontpack import PACKED, Bitmap, pack

ROWS = [0] * 18 + [15] * 16 + [7, 0] + [3, 0, 0] + [15] * 15


class FontPackTest(unittest.TestCase):
    def test_runs(self):
        self.assertEqual(pack(ROWS, 18).hex(), "0ffef070f301ff")

    def test_same_glyph_is_stored_once(self):
        bitmap = Bitmap()
        self.assertEqual([bitmap.add(c, 18) for c in (ROWS, [15] * 18, ROWS)], [PACKED, PACKED | 7, PACKED])
        self.assertEqual(len(bitmap.data), 8)


if __name__ == "__main__":
    unittest.main()
