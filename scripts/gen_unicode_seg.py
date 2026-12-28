#!/usr/bin/env python3
"""Generates lib/std/unicode/seg_tables.mete from the Unicode Character
Database: what text segmentation (UAX #29) and line
breaking (UAX #14) need.

    scripts/gen_unicode_seg.py            # write the tables
    scripts/gen_unicode_seg.py --check    # exit 1 when the committed tables differ

The UCD files of `VERSION` are read from `--ucd DIR` (default:
`target/ucd-<version>/`): GraphemeBreakProperty.txt and
WordBreakProperty.txt (from auxiliary/), DerivedCoreProperties.txt,
emoji-data.txt, LineBreak.txt, EastAsianWidth.txt, UnicodeData.txt. Only
the standard library of Python 3 is used.

Tables are flat arrays of integers, `lo, hi, value` triples sorted by
`lo`; a code point in no range has the value 0 (`Other`, `None`):

- `GRAPHEME_BREAK`: value the index into `GRAPHEME` below.
- `INCB`: Indic_Conjunct_Break, value 1 Linker, 2 Consonant, 3 Extend.
- `WORD_BREAK`: value the index into `WORD` below.
- `EXT_PICT`: `lo, hi, 1` for Extended_Pictographic (a stride-1 range
  table, so `search.in_table` reads it).
- `LINE_BREAK`: value the index into `LINE` below, resolved by UAX #14's
  LB1 already: AI, SG and XX are AL; SA is CM for Mn and Mc, AL for the
  rest; CJ is NS. AL is the default (not in the table).
- `EAST_ASIAN`: `lo, hi, 1` for East_Asian_Width F, W and H ($EastAsian
  of LB19a and LB30).
"""

import os
import sys

VERSION = "17.0.0"
# Index 0 is the default of each property; the order is seg.mete's enums.
GRAPHEME = ["Other", "CR", "LF", "Control", "Extend", "ZWJ", "Regional_Indicator",
            "Prepend", "SpacingMark", "L", "V", "T", "LV", "LVT"]
WORD = ["Other", "CR", "LF", "Newline", "Extend", "ZWJ", "Regional_Indicator",
        "Format", "Katakana", "Hebrew_Letter", "ALetter", "Single_Quote",
        "Double_Quote", "MidNumLet", "MidLetter", "MidNum", "Numeric",
        "ExtendNumLet", "WSegSpace"]
INCB = ["None", "Linker", "Consonant", "Extend"]
LINE = ["AL", "BK", "CR", "LF", "CM", "NL", "WJ", "ZW", "GL", "SP", "ZWJ",
        "B2", "BA", "BB", "HY", "CB", "CL", "CP", "EX", "IN", "NS", "OP", "QU",
        "IS", "NU", "PO", "PR", "SY", "AK", "AP", "AS", "EB", "EM", "H2", "H3",
        "HL", "ID", "JL", "JV", "JT", "RI", "VF", "VI", "HH"]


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


def property_rows(ucd, name, values, field=1, filter_name=None):
    """`lo, hi, index` rows of a `code; value` file (or `code; name; value`
    when `filter_name` picks one property out of a file of many)."""
    rows = []
    for p in lines(ucd, name):
        if filter_name is not None:
            if p[1] != filter_name:
                continue
            value = p[2]
        else:
            value = p[field]
        lo, hi = code_range(p[0])
        rows.append([lo, hi, values.index(value)])
    return merged(rows)


def line_rows(ucd):
    """LineBreak.txt resolved by LB1 (its one @missing line is XX, which
    resolves to AL, the default)."""
    category = {}
    with open(os.path.join(ucd, "UnicodeData.txt"), encoding="utf8") as f:
        for line in f:
            parts = line.split(";")
            category[int(parts[0], 16)] = parts[2]
    rows = []
    for p in lines(ucd, "LineBreak.txt"):
        lo, hi = code_range(p[0])
        v = p[1]
        if v in ("AI", "SG", "XX"):
            v = "AL"
        elif v == "CJ":
            v = "NS"
        if v == "SA":
            for c in range(lo, hi + 1):
                k = "CM" if category.get(c) in ("Mn", "Mc") else "AL"
                if k != "AL":
                    rows.append([c, c, LINE.index(k)])
            continue
        if v != "AL":
            rows.append([lo, hi, LINE.index(v)])
    return merged(rows)


def flat(name, rows, doc):
    text = "".join("/// %s\n" % d for d in doc)
    text += "pub const %s: []u32 = [\n" % name
    for row in rows:
        text += "\t" + ", ".join(str(x) for x in row) + ",\n"
    return text + "]\n"


def generate(ucd):
    grapheme = property_rows(ucd, "GraphemeBreakProperty.txt", GRAPHEME)
    word = property_rows(ucd, "WordBreakProperty.txt", WORD)
    incb = property_rows(ucd, "DerivedCoreProperties.txt", INCB, filter_name="InCB")
    pict = merged([list(code_range(p[0])) + [1] for p in lines(ucd, "emoji-data.txt")
                   if p[1] == "Extended_Pictographic"])

    line = line_rows(ucd)
    east = merged([list(code_range(p[0])) + [1] for p in lines(ucd, "EastAsianWidth.txt")
                   if p[1] in ("F", "W", "H")])

    out = "// Generated by scripts/gen_unicode_seg.py\n"
    out += "// from the Unicode Character Database %s. Do not edit: run the script.\n" % VERSION
    out += "//\n// Flat arrays of `lo, hi, value`; the script's docstring says what each value is.\n\n"
    out += flat("GRAPHEME_BREAK", grapheme, ["`lo, hi, class`: the Grapheme_Cluster_Break of the code points that are not Other."]) + "\n"
    out += flat("INCB", incb, ["`lo, hi, kind` (1 Linker, 2 Consonant, 3 Extend): Indic_Conjunct_Break (GB9c)."]) + "\n"
    out += flat("WORD_BREAK", word, ["`lo, hi, class`: the Word_Break of the code points that are not Other."]) + "\n"
    out += flat("EXT_PICT", pict, ["`lo, hi, 1`: the Extended_Pictographic code points (GB11, WB3c)."]) + "\n"
    out += flat("LINE_BREAK", line, ["`lo, hi, class`: the Line_Break of the code points that are not AL, resolved by LB1."]) + "\n"
    out += flat("EAST_ASIAN", east, ["`lo, hi, 1`: East_Asian_Width F, W or H (UAX #14's $EastAsian)."])
    return out


def main():
    args = sys.argv[1:]
    check = "--check" in args
    ucd = os.path.join("target", "ucd-" + VERSION)
    if "--ucd" in args:
        ucd = args[args.index("--ucd") + 1]
    text = generate(ucd)
    target = os.path.join("lib", "std", "unicode", "seg_tables.mete")
    if check:
        with open(target, encoding="utf8") as f:
            if f.read() != text:
                print("seg_tables.mete is not what the script generates")
                sys.exit(1)
        return
    with open(target, "w", encoding="utf8") as f:
        f.write(text)
    print("wrote", target)


if __name__ == "__main__":
    main()
