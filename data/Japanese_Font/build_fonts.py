#!/usr/bin/env python3
"""
AlephOne JP font build script.

Requires fontTools:  python3 -m pip install fonttools

Commands
  aleph     Build AlephJPSansMono-Bold from AlephSansMono-Bold + M PLUS 1 Code Bold,
            fill the rest of the Shift_JIS list from Source Han Mono Bold, subset it, and install it into the theme and the embedded header.
  header    Subset any font to the Shift_JIS character list and write a C header:
              build_fonts.py header <font> <C variable name> <output .h>

All paths are relative to this script's directory.
"""

import os
import sys
import datetime

from fontTools.ttLib import TTFont, newTable
from fontTools.ttLib.scaleUpem import scale_upem
from fontTools.pens.ttGlyphPen import TTGlyphPen
from fontTools.pens.transformPen import TransformPen
from fontTools.pens.recordingPen import DecomposingRecordingPen
from fontTools.pens.cu2quPen import Cu2QuPen
from fontTools import subset

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.normpath(os.path.join(HERE, "..", ".."))

ALEPH_SANS_MONO = os.path.join(ROOT, "data", "AlephSansMono-Bold.ttf")
MPLUS = os.path.join(HERE, "MPLUS1Code-Bold.ttf")
# Fallback for Shift_JIS characters M PLUS 1 Code does not have
# (full-width ASCII, half-width kana, Greek, Cyrillic, symbols, JIS level 2 kanji).
SOURCE_HAN = os.path.join(HERE, "SourceHanMono-Bold.otf")
CHARSET = os.path.join(HERE, "Shift_JIS Character code.txt")

FULL_OUT = os.path.join(HERE, "AlephJPSansMono-Bold.ttf")
SUBSET_OUT = os.path.join(HERE, "Subset Font", "AlephJPSansMono-Bold-subset.ttf")
THEME_OUT = os.path.join(ROOT, "data", "default_theme", "resources", "AlephJPSansMono-Bold.ttf")
HEADER_OUT = os.path.join(ROOT, "Source_Files", "Misc", "jp-fonts", "AlephJPSansMono-Bold.h")

UPM = 2048
HALF_WIDTH = UPM // 2          # Latin glyphs become half-width
LATIN_X_SCALE = 0.75           # 1233 * 0.75 ~= 925, centered in 1024
KEEP_UNSCALED = {0x2610, 0x2611}  # checkboxes (☐ ☑) keep their original shape and width

FAMILY = "AlephJP Sans Mono"
PS_NAME = "AlephJPSansMono-Bold"


def charset_unicodes():
    with open(CHARSET, encoding="utf-8-sig") as f:
        text = f.read()
    return {ord(c) for c in text if c not in "\r\n"}


def draw_decomposed(glyph_set, name, pen):
    rec = DecomposingRecordingPen(glyph_set)
    glyph_set[name].draw(rec)
    rec.replay(pen)


def build_full():
    aleph = TTFont(ALEPH_SANS_MONO)
    mplus = TTFont(MPLUS)
    scale_upem(mplus, UPM)

    assert aleph["head"].unitsPerEm == UPM

    a_glyf, a_hmtx = aleph["glyf"], aleph["hmtx"]
    a_set = aleph.getGlyphSet()
    a_cmap = aleph.getBestCmap()
    wanted = charset_unicodes()
    keep = {a_cmap[u] for u in KEEP_UNSCALED if u in a_cmap}

    # 1. Narrow the Latin glyphs to half width (decomposed, hinting dropped).
    new_glyphs = {}
    for name in aleph.getGlyphOrder():
        width, _ = a_hmtx[name]
        if name in keep or width == 0:
            pen = TTGlyphPen(None)
            draw_decomposed(a_set, name, pen)
            new_glyphs[name] = (pen.glyph(), width)
            continue
        dx = (HALF_WIDTH - width * LATIN_X_SCALE) / 2
        pen = TTGlyphPen(None)
        draw_decomposed(a_set, name, TransformPen(pen, (LATIN_X_SCALE, 0, 0, 1, dx, 0)))
        new_glyphs[name] = (pen.glyph(), HALF_WIDTH)

    # 2. Add every M+ glyph whose code point AlephSansMono does not cover.
    m_set = mplus.getGlyphSet()
    m_hmtx = mplus["hmtx"]
    added = {}
    for uni, mname in sorted(mplus.getBestCmap().items()):
        if uni in a_cmap:
            continue
        name = added.get(mname)
        if name is None:
            name = "mp." + mname
            pen = TTGlyphPen(None)
            draw_decomposed(m_set, mname, pen)
            new_glyphs[name] = (pen.glyph(), m_hmtx[mname][0])
            added[mname] = name
        a_cmap[uni] = name

    # 3. Fill the rest of the Shift_JIS list from Source Han Mono (CFF -> quadratic).
    han = TTFont(SOURCE_HAN)
    h_set = han.getGlyphSet()
    h_hmtx = han["hmtx"]
    h_scale = UPM / han["head"].unitsPerEm
    h_added = {}
    for uni, hname in sorted(han.getBestCmap().items()):
        if uni in a_cmap or uni not in wanted:
            continue
        name = h_added.get(hname)
        if name is None:
            name = "sh." + hname
            width = round(h_hmtx[hname][0] * h_scale)
            sx, dx = h_scale, 0
            if UPM // 2 < width < UPM:
                # Source Han Mono's narrow glyphs are 2/3 em. Arrows and dashes become
                # full-width (as in JIS X 0208); everything else is squeezed to half-width.
                if 0x2010 <= uni <= 0x2015 or 0x2190 <= uni <= 0x21FF:
                    dx, width = (UPM - width) / 2, UPM
                else:
                    sx = h_scale * HALF_WIDTH / width
                    width = HALF_WIDTH
            tt = TTGlyphPen(None)
            pen = TransformPen(Cu2QuPen(tt, max_err=1.0, reverse_direction=True),
                               (sx, 0, 0, h_scale, dx, 0))
            draw_decomposed(h_set, hname, pen)
            new_glyphs[name] = (tt.glyph(), width)
            h_added[hname] = name
        a_cmap[uni] = name
    print("M PLUS 1 Code glyphs:", len(added), " Source Han Mono glyphs:", len(h_added))

    order = aleph.getGlyphOrder() + [n for n in new_glyphs if n[:3] in ("mp.", "sh.")]
    aleph.setGlyphOrder(order)
    a_glyf.glyphOrder = order
    a_glyf.glyphs = {}
    for name in order:
        glyph, width = new_glyphs[name]
        a_glyf[name] = glyph
        glyph.recalcBounds(a_glyf)
        a_hmtx[name] = (width, getattr(glyph, "xMin", 0))

    # Hinting no longer matches the transformed outlines.
    for tag in ("fpgm", "prep", "cvt ", "FFTM"):
        if tag in aleph:
            del aleph[tag]
    gasp = newTable("gasp")
    gasp.version = 1
    gasp.gaspRange = {0xFFFF: 0x000A}  # smoothing at all sizes, no grid-fitting
    aleph["gasp"] = gasp

    # Unicode cmap (format 4 for the BMP).
    cmap = aleph["cmap"]
    cmap.tables = [t for t in cmap.tables if t.isUnicode()]
    for t in cmap.tables:
        t.cmap = {u: g for u, g in a_cmap.items() if u <= 0xFFFF}

    post = aleph["post"]
    post.formatType = 2.0
    post.extraNames = []
    post.mapping = {}

    set_names(aleph, mplus)

    os2 = aleph["OS/2"]
    os2.recalcAvgCharWidth(aleph)
    os2.recalcUnicodeRanges(aleph)
    os2.ulCodePageRange1 |= (1 << 0) | (1 << 17)  # Latin 1, JIS/Japan
    aleph["post"].isFixedPitch = 0  # half- and full-width glyphs

    aleph.save(FULL_OUT)
    print("wrote", FULL_OUT, len(order), "glyphs")


def set_names(font, mplus):
    name = font["name"]
    version = "Version " + datetime.date.today().strftime("%Y.%m%d")
    copyright_ = (
        "Copyright (c) 2003 by Bitstream, Inc. All Rights Reserved. "
        "DejaVu changes are in public domain. "
        + mplus["name"].getDebugName(0) + " "
        + "Copyright 2014-2019 Adobe (http://www.adobe.com/), with Reserved Font Name 'Source'."
    )
    values = {
        0: copyright_,
        1: FAMILY,
        2: "Bold",
        3: f"{PS_NAME};{version}",
        4: f"{FAMILY} Bold",
        5: version,
        6: PS_NAME,
        11: "https://mjolnir.logue.be/",
        13: "This font combines Aleph Sans Mono Bold (Bitstream Vera license) and "
            "M PLUS 1 Code Bold and Source Han Mono Bold (SIL Open Font License 1.1). "
            "See AlephJPSansMonoLicense.txt.",
        14: "https://openfontlicense.org",
    }
    name.names = []
    for nid, text in values.items():
        name.setName(text, nid, 3, 1, 0x409)
        name.setName(text, nid, 1, 0, 0)


def subset_font(src, dst, extra_unicodes=()):
    font = TTFont(src)
    options = subset.Options()
    options.hinting = False
    options.layout_features = []
    options.name_IDs = ["*"]
    options.name_languages = ["*"]
    options.name_legacy = True
    options.notdef_outline = True
    options.glyph_names = False
    options.drop_tables += ["DSIG", "vhea", "vmtx", "VORG"]
    sub = subset.Subsetter(options)
    sub.populate(unicodes=charset_unicodes() | set(extra_unicodes))
    sub.subset(font)
    os.makedirs(os.path.dirname(dst), exist_ok=True)
    font.save(dst)
    print("wrote", dst, os.path.getsize(dst), "bytes")


def write_header(src, var, dst):
    """Same layout as bin2h -cz: byte array plus a trailing NUL, and its size."""
    data = open(src, "rb").read() + b"\0"
    with open(dst, "w", newline="\n") as out:
        out.write(f"unsigned char {var}[]={{\n")
        for i in range(0, len(data), 32):
            prefix = "" if i == 0 else ","
            out.write(prefix + ",".join(f"0x{b:02x}" for b in data[i:i + 32]) + "\n")
        out.write("};\n")
        out.write(f"const int {var}_size={len(data)};\n")
    print("wrote", dst)


def build_aleph():
    build_full()
    aleph_unicodes = TTFont(ALEPH_SANS_MONO).getBestCmap().keys()
    subset_font(FULL_OUT, SUBSET_OUT, aleph_unicodes)
    with open(SUBSET_OUT, "rb") as f, open(THEME_OUT, "wb") as g:
        g.write(f.read())
    print("wrote", THEME_OUT)
    write_header(SUBSET_OUT, "AlephJPSansMonoBold", HEADER_OUT)


def main(argv):
    if len(argv) >= 2 and argv[1] == "aleph":
        build_aleph()
    elif len(argv) == 5 and argv[1] == "header":
        font, var, out = argv[2], argv[3], argv[4]
        tmp = out + ".subset" + os.path.splitext(font)[1]
        subset_font(font, tmp)
        write_header(tmp, var, out)
        os.remove(tmp)
    else:
        print(__doc__)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
