#!/usr/bin/env python3
"""NEXUSWAVE-HMI-LOCAL - writes the LVGL fonts of the screen into main/fonts/.

Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.

Inter (Latin) at three sizes and, for Japanese and Chinese, only the glyphs that core/screen_text.hpp and core/alarm_text.hpp use, from Noto Sans JP and SC (all SIL OFL 1.1).
Run it again after changing a Japanese or Chinese text (tests/test_fonts.py says when). Needs fontTools and, in a folder named by NW_FONT_MODULES:
    npm install lv_font_conv @fontsource/inter @fontsource/noto-sans-jp @fontsource/noto-sans-sc
"""
import glob
import os
import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / "main" / "fonts"
SIZES = {"s": 18, "m": 24, "l": 34}
STRING = re.compile(r'"((?:[^"\\]|\\.)*)"')


def glyphs() -> dict[str, str]:
    """The characters beyond Latin that each of ja and zh needs, and "names": those of the language names."""
    source = "".join((ROOT / "core" / name).read_text(encoding="utf-8") for name in ("screen_text.hpp", "alarm_text.hpp", "processor_text.hpp", "processor_params.hpp"))
    rows = [STRING.findall(line) for line in source.splitlines() if line.startswith('    {"')]
    rows = [row for row in rows if len(row) == 8]
    names = STRING.findall(re.search(r"kLanguageNames\{([^}]*)\}", source).group(1))
    wanted = {"ja": [row[5] for row in rows], "zh": [row[6] for row in rows], "names": names}
    return {key: "".join(sorted({c for text in texts for c in text if ord(c) >= 0x2E80})) for key, texts in wanted.items()}


def main() -> int:
    from fontTools.ttLib import TTFont

    modules = Path(os.environ.get("NW_FONT_MODULES", ROOT / "node_modules"))
    OUT.mkdir(parents=True, exist_ok=True)
    convert = ["node", str(modules / "lv_font_conv" / "lv_font_conv.js")]
    fontsource = modules / "@fontsource"
    inter = fontsource / "inter" / "files" / "inter-latin-500-normal.woff"
    inter_ext = fontsource / "inter" / "files" / "inter-latin-ext-500-normal.woff"
    needed = glyphs()

    def slices(family: str, chars: str) -> list[str]:
        arguments, missing = [], set(chars)
        for path in sorted(glob.glob(str(fontsource / family / "files" / f"{family}-*-500-normal.woff"))):
            cmap = TTFont(path).getBestCmap()
            mine = "".join(sorted(c for c in missing if ord(c) in cmap))
            if mine:
                arguments += ["--font", path, "--symbols", mine]
                missing -= set(mine)
        if missing:
            sys.exit(f"{family} lacks: {sorted(missing)}")
        return arguments

    def write(name: str, size: int, fonts: list[str]) -> None:
        output = OUT / f"{name}.c"
        subprocess.run(convert + fonts + ["--size", str(size), "--bpp", "4", "--format", "lvgl", "--lv-include", "lvgl.h",
                                          "--no-compress", "-o", str(output), "--lv-font-name", name], check=True)
        body = output.read_text(encoding="utf-8")
        # the generator notes the command it was run with: only the names of the files are kept
        body = re.sub(r"(--font|-o) [^\s]*?[\\/]([^\\/\s]+)(?=\s)", r"\1 \2", body)
        output.write_text(body, encoding="utf-8", newline="\n")

    latin = ["--font", str(inter), "-r", "0x20-0xFF,0x152-0x153,0x2014,0x2018-0x201F,0x2026",
             "--font", str(inter_ext), "-r", "0x100-0x151,0x154-0x17F"]
    for tag, size in SIZES.items():
        # the Latin fonts carry the names of the Japanese and Chinese languages, drawn whatever language is chosen
        names = needed["names"]
        write(f"nw_font_latin_{tag}", size, latin + slices("noto-sans-jp", "".join(c for c in names if c in "日本語")) +
              slices("noto-sans-sc", "".join(c for c in names if c not in "日本語")))
        for language, family in (("ja", "noto-sans-jp"), ("zh", "noto-sans-sc")):
            write(f"nw_font_{language}_{tag}", size, latin + slices(family, needed[language]))
    declared = [f"nw_font_{language}_{tag}" for language in ("latin", "ja", "zh") for tag in SIZES]
    (OUT / "fonts.h").write_text(
        "// NEXUSWAVE-HMI-LOCAL - the fonts of the screen, written by tools/make_fonts.py. Inter and Noto Sans: SIL Open Font License 1.1.\n"
        "#pragma once\n\n#include \"lvgl.h\"\n\n" + "".join(f"LV_FONT_DECLARE({name});\n" for name in declared), encoding="utf-8", newline="\n")
    (OUT / "glyphs.txt").write_text(f"ja {needed['ja']}\nzh {needed['zh']}\n", encoding="utf-8", newline="\n")
    return 0


if __name__ == "__main__":
    sys.exit(main())
