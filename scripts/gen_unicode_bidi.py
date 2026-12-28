#!/usr/bin/env python3
"""Generates lib/std/unicode/bidi_tables.mete from the Unicode Character
Database: what the bidirectional algorithm (UAX #9) and Arabic
joining need.

    scripts/gen_unicode_bidi.py            # write the tables
    scripts/gen_unicode_bidi.py --check    # exit 1 when the committed tables differ

The UCD files of `VERSION` are read from `--ucd DIR` (default:
`target/ucd-<version>/`): extracted/DerivedBidiClass.txt (saved as
DerivedBidiClass.txt), BidiBrackets.txt, BidiMirroring.txt,
ArabicShaping.txt. Only the standard library of Python 3 is used.

Tables are flat arrays of integers:

- `BIDI_CLASS`: `lo, hi, class` triples sorted by `lo`, `class` the index
  into `bidi.Class`; a code point in no range is `L` (the file's default).
- `BIDI_BRACKETS`: `code, pair, kind` sorted by `code`; kind 0 opening,
  1 closing.
- `BIDI_MIRROR`: `code, mirror` sorted by `code`.
- `COMBINING`: `lo, hi, class` sorted by `lo`: the Canonical_Combining_Class
  of the code points where it is not 0 (UnicodeData.txt, field 3).
- `JOINING`: `lo, hi, type` sorted by `lo`; type 0 U (non-joining), 1 R,
  2 L, 3 D, 4 C (join-causing), 5 T (transparent); a code point in no
  range is U, but marks and format characters are T (ArabicShaping.txt's
  note) — those are in the table.
"""

import os
import sys

VERSION = "17.0.0"
CLASSES = ["L", "R", "AL", "EN", "ES", "ET", "AN", "CS", "NSM", "BN", "B",
           "S", "WS", "ON", "LRE", "LRO", "RLE", "RLO", "PDF", "LRI", "RLI",
           "FSI", "PDI"]
JOIN = ["U", "R", "L", "D", "C", "T"]


def lines(ucd, name):
    with open(os.path.join(ucd, name), encoding="utf8") as f:
        for line in f:
            line = line.split("#")[0].strip()
            if line:
                yield [p.strip() for p in line.split(";")]


def code_range(text):
    if ".." in text:
        lo, hi = text.split("..")
        return int(lo, 16), int(hi, 16)
    return int(text, 16), int(text, 16)


def merged(rows):
    """Adjacent ranges of one value joined."""
    rows.sort()
    out = []
    for lo, hi, v in rows:
        if out and out[-1][2] == v and out[-1][1] + 1 == lo:
            out[-1][1] = hi
        else:
            out.append([lo, hi, v])
    return out


def flat(name, ty, rows, doc):
    text = "".join("/// %s\n" % d for d in doc)
    text += "pub const %s: []%s = [\n" % (name, ty)
    for row in rows:
        text += "\t" + ", ".join(str(x) for x in row) + ",\n"
    return text + "]\n"


def generate(ucd):
    # DerivedBidiClass.txt lists every code point that is not L, and in
    # its header the defaults of unassigned ranges (@missing lines), which
    # the plain lines repeat for the ranges themselves.
    classes = []
    with open(os.path.join(ucd, "DerivedBidiClass.txt"), encoding="utf8") as f:
        missing = []
        for line in f:
            if line.startswith("# @missing:"):
                rng, value = [p.strip() for p in line[len("# @missing:"):].split(";")]
                names = {"Left_To_Right": "L", "Right_To_Left": "R", "Arabic_Letter": "AL",
                         "European_Terminator": "ET", "Boundary_Neutral": "BN"}
                missing.append((code_range(rng), names[value]))
    # Later @missing lines override earlier ones; assigned lines override all.
    value = {}
    spans = []
    for (lo, hi), v in missing:
        spans.append((lo, hi, v))
    explicit = []
    for parts in lines(ucd, "DerivedBidiClass.txt"):
        lo, hi = code_range(parts[0])
        explicit.append((lo, hi, parts[1]))
    # Paint: defaults in order, then explicit ranges, over a sparse map of
    # boundaries.
    points = set([0, 0x110000])
    for lo, hi, _ in spans + explicit:
        points.add(lo)
        points.add(hi + 1)
    points = sorted(points)
    rows = []
    for a, b in zip(points, points[1:]):
        v = "L"
        for lo, hi, x in spans:
            if lo <= a and b - 1 <= hi:
                v = x
        rows.append([a, b - 1, v])
    index = {}
    for i, r in enumerate(rows):
        index[r[0]] = i
    for lo, hi, x in explicit:
        i = index[lo]
        while i < len(rows) and rows[i][1] <= hi:
            rows[i][2] = x
            i += 1
    classes = merged([[lo, hi, CLASSES.index(v)] for lo, hi, v in rows if v != "L"])

    brackets = sorted([int(p[0], 16), int(p[1], 16), 0 if p[2] == "o" else 1]
                      for p in lines(ucd, "BidiBrackets.txt") if p[2] in ("o", "c"))
    mirrors = sorted([int(p[0], 16), int(p[1], 16)] for p in lines(ucd, "BidiMirroring.txt"))

    # Joining types: ArabicShaping.txt, and T for Mn, Me, Cf not listed
    # there (its header's rule), read from UnicodeData.txt.
    joining = {}
    combining = []
    for p in lines(ucd, "ArabicShaping.txt"):
        joining[int(p[0], 16)] = p[2]
    with open(os.path.join(ucd, "UnicodeData.txt"), encoding="utf8") as f:
        for line in f:
            parts = line.split(";")
            c = int(parts[0], 16)
            if c not in joining and parts[2] in ("Mn", "Me", "Cf"):
                joining[c] = "T"
            if parts[3] != "0":
                combining.append([c, c, int(parts[3])])
    combining = merged(combining)
    join_rows = merged([[c, c, JOIN.index(v)] for c, v in joining.items() if v != "U"])

    out = "// Generated by scripts/gen_unicode_bidi.py\n"
    out += "// from the Unicode Character Database %s. Do not edit: run the script.\n" % VERSION
    out += "//\n// Flat arrays of integers; the script's docstring says how each is laid out.\n\n"
    out += flat("BIDI_CLASS", "u32", classes, ["`lo, hi, class`: the Bidi_Class of the code points that are not L."]) + "\n"
    out += flat("BIDI_BRACKETS", "u32", brackets, ["`code, pair, kind` (0 opening, 1 closing): paired brackets (UAX #9 BD14–BD16)."]) + "\n"
    out += flat("BIDI_MIRROR", "u32", mirrors, ["`code, mirror`: the character shown in its place in right-to-left text (L4)."]) + "\n"
    out += flat("COMBINING", "u32", combining, ["`lo, hi, class`: the Canonical_Combining_Class of the code points where it is not 0."]) + "\n"
    out += flat("JOINING", "u32", join_rows, ["`lo, hi, type` (1 R, 2 L, 3 D, 4 C, 5 T): the Joining_Type of the code points that are not U."])
    return out


def main():
    args = sys.argv[1:]
    check = "--check" in args
    ucd = os.path.join("target", "ucd-" + VERSION)
    if "--ucd" in args:
        ucd = args[args.index("--ucd") + 1]
    text = generate(ucd)
    target = os.path.join("lib", "std", "unicode", "bidi_tables.mete")
    if check:
        with open(target, encoding="utf8") as f:
            if f.read() != text:
                print("bidi_tables.mete is not what the script generates")
                sys.exit(1)
        return
    with open(target, "w", encoding="utf8") as f:
        f.write(text)
    print("wrote", target)


if __name__ == "__main__":
    main()
