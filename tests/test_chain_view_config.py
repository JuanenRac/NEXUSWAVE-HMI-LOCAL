"""NEXUSWAVE-HMI-LOCAL - the chain view configuration file matches the defaults of the model.

Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.
"""
import json
import re
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


class ChainViewConfigTest(unittest.TestCase):
    def test_file_matches_header_default(self):
        config = json.loads((ROOT / "docs" / "chain_view.config.json").read_text(encoding="utf-8"))
        self.assertEqual(set(config), {"stale_after_ms"})
        header = (ROOT / "core" / "chain_status.hpp").read_text(encoding="utf-8")
        match = re.search(r"kDefaultStaleAfterMs\s*=\s*(\d+)", header)
        self.assertIsNotNone(match)
        self.assertEqual(config["stale_after_ms"], int(match.group(1)))
        self.assertGreater(config["stale_after_ms"], 0)


if __name__ == "__main__":
    unittest.main()
