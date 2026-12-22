"""NEXUSWAVE-HMI-LOCAL - the Japanese and Chinese fonts hold every glyph the texts use (run tools/make_fonts.py after changing one).

Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.
"""
import importlib.util
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SPEC = importlib.util.spec_from_file_location("make_fonts", ROOT / "tools" / "make_fonts.py")
MAKE_FONTS = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(MAKE_FONTS)


class FontsTest(unittest.TestCase):
    def test_glyphs_are_in_the_fonts(self):
        written = dict(line.split(" ", 1) for line in (ROOT / "main" / "fonts" / "glyphs.txt").read_text(encoding="utf-8").splitlines())
        needed = MAKE_FONTS.glyphs()
        for language in ("ja", "zh"):
            self.assertEqual(set(needed[language]) - set(written[language]), set(), language)
        for language in ("latin", "ja", "zh"):
            for size in MAKE_FONTS.SIZES:
                self.assertTrue((ROOT / "main" / "fonts" / f"nw_font_{language}_{size}.c").is_file())


if __name__ == "__main__":
    unittest.main()
