#!/usr/bin/env python3
# Writes the pictures of the start screen (main/splash/*.png) as C arrays; the builds of the firmware and of the simulator run it.
# Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.
import pathlib
import sys

NAMES = ["bg", "aura", "wave1", "wave2", "orbit", "emblem", "arc1", "arc2", "arc3", "fm1", "fm2", "fm3", "fm4", "rds", "shimmer"]


def source(folder):
    out = ["// Made by tools/embed_splash.py from main/splash/*.png.", '#include "art.h"']
    for name in NAMES:
        data = (folder / (name + ".png")).read_bytes()
        rows = (",".join("0x%02x" % byte for byte in data[at:at + 24]) for at in range(0, len(data), 24))
        out.append("static const unsigned char %s_png[] = {\n%s};" % (name, ",\n".join(rows)))
        out.append("const nw_art nw_art_%s = {%s_png, sizeof(%s_png)};" % (name, name, name))
    return "\n".join(out) + "\n"


def main():
    folder = pathlib.Path(__file__).resolve().parents[1] / "main" / "splash"
    out = pathlib.Path(sys.argv[1])
    text = source(folder)
    if not out.exists() or out.read_text(encoding="utf-8") != text:
        out.parent.mkdir(parents=True, exist_ok=True)
        out.write_text(text, encoding="utf-8", newline="\n")


if __name__ == "__main__":
    main()
