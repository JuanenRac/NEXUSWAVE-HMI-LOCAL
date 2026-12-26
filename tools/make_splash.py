#!/usr/bin/env python3
# Cuts main/splash/logo.svg into the layers the start screen moves (main/splash/*.png). Run it by hand after changing the drawing.
# Needs Pillow and a Chromium browser that can take a screenshot without a window: py -3 tools/make_splash.py --browser PATH
# Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.
import argparse
import pathlib
import re
import subprocess
import tempfile
import time

from PIL import Image

ROOT = pathlib.Path(__file__).resolve().parents[1]
SPLASH = ROOT / "main" / "splash"
SCALE = 0.8  # 1280x720 of the drawing on the 1024 pixels of the screen

# name: (x, y, width, height) in screen pixels. main/splash_screen.inc places the layers at these same places.
LAYERS = {
    "bg": (0, 0, 1024, 600),
    "aura": (224, 64, 576, 248),
    "wave1": (0, 216, 1024, 96),
    "wave2": (0, 216, 1024, 96),
    "orbit": (312, 72, 372, 200),
    "emblem": (312, 72, 372, 200),
    "arc1": (632, 64, 72, 128),
    "arc2": (664, 40, 88, 168),
    "arc3": (696, 16, 104, 208),
    "fm1": (252, 436, 40, 52),
    "fm2": (252, 436, 40, 52),
    "fm3": (252, 436, 40, 52),
    "fm4": (252, 436, 40, 52),
    "rds": (370, 439, 48, 48),
    "shimmer": (0, 310, 203, 66),
}


def block(text, start, tag):
    """The element <tag> that begins at the first `start`, with what it holds."""
    at = text.index(start)
    at = text.rindex("<" + tag, 0, at + len(tag) + 1)
    depth = 0
    for found in re.finditer(r"<%s\b[^>]*?(/?)>|</%s>" % (tag, tag), text[at:]):
        if found.group(0).startswith("</"):
            depth -= 1
        elif not found.group(1):
            depth += 1
        if depth == 0:
            return text[at:at + found.end()]
    raise ValueError("not closed: " + start)


def elements(text, pattern):
    found = re.findall(pattern, text, re.S)
    if not found:
        raise ValueError("not in the drawing: " + pattern)
    return found


def parts(svg):
    """The pieces of the drawing for each layer, as they are written in it."""
    defs = block(svg, "<defs>", "defs")
    orbit = "".join(elements(svg, r'<path class="orbit-active".*?/>'))
    lines = block(svg, '<g stroke="#7DD3FC" stroke-width="1.4" opacity="0.65">', "g")
    bevel = block(svg, '<g fill="url(#silverBevel)"', "g")
    metal = block(svg, '<g fill="url(#silverMetal)">', "g")
    nodes = "".join(elements(svg, r'<circle class="net-node-.*?/>'))
    arcs = elements(svg, r'<path class="dt-arc-.*?/>')
    fm = elements(svg, r'<path class="fm-st-.*?/>')
    words = block(svg, '<g fill="url(#silverMetal)">\n      <path d="M 206 392', "g")  # NEXUS
    wave = block(svg, '<g fill="url(#electricBlue)">', "g")
    under = block(svg, '<g transform="translate(0, 502)">', "g")
    features = block(svg, '<g transform="translate(0, 578)">', "g")
    foot = block(svg, '<g transform="translate(0, 656)">', "g")
    # the parts of the row of features that move are layers of their own
    features = re.sub(r'<path class="fm-st-.*?/>', "", features)
    features = features.replace('class="rds-arrows"', 'visibility="hidden"')
    world = elements(svg, r'<rect x="50" y="30"[^>]*/>')[0]
    background = '<rect width="1280" height="750" fill="url(#bgRadial)"/>' + world + words + wave + under + features + foot
    fm_at = '<g fill="none" stroke="#F8FAFC" stroke-width="2.4" stroke-linecap="round" transform="translate(245,578)">%s</g>'
    rds = block(svg, '<g class="rds-arrows"', "g")
    shimmer = '<rect x="0" y="388" width="220" height="82" fill="url(#shimmerGrad)" transform="translate(190,0) skewX(-22)"/>'
    out = {
        "bg": background,
        "aura": elements(svg, r'<ellipse class="core-glow"[^>]*/>')[0],
        "wave1": block(svg, '<g class="wave-org-1"', "g").replace('class="wave-org-1"', 'fill="none" stroke-linecap="round"'),
        "wave2": block(svg, '<g class="wave-org-2"', "g").replace('class="wave-org-2"', 'fill="none" stroke-linecap="round"'),
        "orbit": '<g style="filter: blur(7px)">%s</g>' % orbit.replace("url(#blueOrbitGloss)", "#38BDF8"),
        "emblem": lines + orbit + bevel + metal + nodes,
        "rds": '<g transform="translate(492,578)">%s</g>' % rds,
        "shimmer": shimmer,
    }
    for i, arc in enumerate(arcs):
        out["arc%d" % (i + 1)] = '<g fill="url(#rfArcGrad)" filter="url(#blueGlow)">%s</g>' % arc
    for i, arc in enumerate(fm):
        out["fm%d" % (i + 1)] = fm_at % arc
    return defs, out


def main():
    ask = argparse.ArgumentParser()
    ask.add_argument("--browser", required=True, help="chrome or msedge")
    args = ask.parse_args()
    svg = (SPLASH / "logo.svg").read_text(encoding="utf-8")
    defs, pieces = parts(svg)
    # the classes that move would hide or shift a still picture: keep only the ones of the words
    still = re.sub(r"<style>.*?</style>", lambda found: "<style>%s</style>" % "".join(
        re.findall(r"\.(?:sub-ecosystem|feature-label|footer-motto)\s*\{[^}]*\}", found.group(0))), defs, flags=re.S)
    page = ['<!doctype html><meta charset="utf-8"><style>body{margin:0;background:transparent}svg{position:absolute;overflow:hidden}</style>',
            '<svg width="0" height="0">%s</svg>' % still]
    top, places = 0, {}
    for name, (x, y, width, height) in LAYERS.items():
        view = "%g %g %g %g" % (x / SCALE, y / SCALE, width / SCALE, height / SCALE)
        page.append('<svg style="left:%dpx;top:%dpx" width="%d" height="%d" viewBox="%s">%s</svg>' % (0, top, width, height, view, pieces[name]))
        places[name] = (0, top, width, top + height)
        top += height + 8
    with tempfile.TemporaryDirectory(dir=str(ROOT.parent), ignore_cleanup_errors=True) as work:
        work = pathlib.Path(work)
        (work / "atlas.html").write_text("".join(page), encoding="utf-8")
        shot = work / "atlas.png"
        ran = subprocess.run([args.browser, "--headless=new", "--no-sandbox", "--enable-logging=stderr", "--disable-gpu", "--hide-scrollbars", "--no-first-run", "--force-device-scale-factor=1",
                        "--user-data-dir=%s" % (work / "profile"), "--default-background-color=00000000",
                        "--window-size=1024,%d" % top, "--screenshot=%s" % shot, (work / "atlas.html").as_uri()],
                       check=True, timeout=120, capture_output=True)
        for _ in range(60):
            if shot.exists():
                break
            time.sleep(1)
        if not shot.exists():
            raise SystemExit("no picture: " + ran.stderr.decode("utf-8", "replace")[-3000:])
        with Image.open(shot) as atlas:
            atlas = atlas.convert("RGBA")
            if atlas.size != (1024, top):
                raise SystemExit("the browser drew %sx%s, expected 1024x%d" % (atlas.size + (top,)))
            total = 0
            for name, box in places.items():
                layer = atlas.crop(box)
                if name == "bg":
                    layer = layer.convert("RGB")
                out = SPLASH / (name + ".png")
                layer.save(out, optimize=True)
                total += out.stat().st_size
                print(name, layer.size, out.stat().st_size)
    print("total", total)


if __name__ == "__main__":
    main()
