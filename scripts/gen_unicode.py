#!/usr/bin/env python3
"""Generates lib/std/unicode/tables.mete from the Unicode Character Database.

    scripts/gen_unicode.py            # write the tables
    scripts/gen_unicode.py --check    # exit 1 when the committed tables differ

The UCD files of `VERSION` are read from `--ucd DIR` (default:
`target/ucd-<version>/`, downloaded from unicode.org when missing). Only the
standard library of Python 3 is used.

Every table is a flat array of integers in `tables.mete`:

- range tables (categories, scripts, properties, widths): triples
  `lo, hi, stride`, sorted by `lo` (Go's `unicode.RangeTable`), or for the
  category and script tables `lo, hi, id` where `id` is the index into the
  `Category` / `Script` enum;
- `CASE_RANGES`: `lo, hi, dUpper, dLower, dTitle`, Go's `CaseRanges` with
  `UPPER_LOWER` as the delta of an alternating Upper/Lower run;
- `CASE_ORBIT`: `from, to` pairs for `simple_fold`;
- `FOLD_SIMPLE`: `from, to` pairs (CaseFolding.txt status C and S);
- `FOLD_FULL` and `SPECIAL_CASING`: fixed-width entries padded with 0.
"""

import io
import os
import sys
import urllib.request
from collections import defaultdict

VERSION = "17.0.0"
FILES = [
    "UnicodeData.txt", "SpecialCasing.txt", "CaseFolding.txt", "Scripts.txt",
    "PropList.txt", "EastAsianWidth.txt", "DerivedCoreProperties.txt",
    "emoji/emoji-data.txt",
]
MAX_CHAR = 0x10FFFF
UPPER_LOWER = MAX_CHAR + 1

CATEGORIES = [
    "Lu", "Ll", "Lt", "Lm", "Lo", "Mn", "Mc", "Me", "Nd", "Nl", "No",
    "Pc", "Pd", "Ps", "Pe", "Pi", "Pf", "Po", "Sm", "Sc", "Sk", "So",
    "Zs", "Zl", "Zp", "Cc", "Cf", "Cs", "Co", "Cn",
]

# The properties exported as `Property` (Go's `unicode.Properties`, plus the
# identifier and case properties a lexer or a case function needs, and the
# emoji ones). (name in the data file, enum variant)
PROPERTIES = [
    ("White_Space", "WhiteSpace"), ("ASCII_Hex_Digit", "AsciiHexDigit"),
    ("Bidi_Control", "BidiControl"), ("Dash", "Dash"), ("Deprecated", "Deprecated"),
    ("Diacritic", "Diacritic"), ("Extender", "Extender"), ("Hex_Digit", "HexDigit"),
    ("Hyphen", "Hyphen"), ("IDS_Binary_Operator", "IdsBinaryOperator"),
    ("IDS_Trinary_Operator", "IdsTrinaryOperator"), ("Ideographic", "Ideographic"),
    ("Join_Control", "JoinControl"), ("Logical_Order_Exception", "LogicalOrderException"),
    ("Noncharacter_Code_Point", "NoncharacterCodePoint"), ("Pattern_Syntax", "PatternSyntax"),
    ("Pattern_White_Space", "PatternWhiteSpace"), ("Quotation_Mark", "QuotationMark"),
    ("Radical", "Radical"), ("Regional_Indicator", "RegionalIndicator"),
    ("Sentence_Terminal", "SentenceTerminal"), ("Soft_Dotted", "SoftDotted"),
    ("Terminal_Punctuation", "TerminalPunctuation"), ("Unified_Ideograph", "UnifiedIdeograph"),
    ("Variation_Selector", "VariationSelector"),
    # DerivedCoreProperties.txt
    ("Alphabetic", "Alphabetic"), ("Lowercase", "Lowercase"), ("Uppercase", "Uppercase"),
    ("Cased", "Cased"), ("Case_Ignorable", "CaseIgnorable"), ("Math", "Math"),
    ("Default_Ignorable_Code_Point", "DefaultIgnorable"),
    ("ID_Start", "IdStart"), ("ID_Continue", "IdContinue"),
    ("XID_Start", "XidStart"), ("XID_Continue", "XidContinue"),
    ("Grapheme_Base", "GraphemeBase"), ("Grapheme_Extend", "GraphemeExtend"),
    # emoji-data.txt
    ("Emoji", "Emoji"), ("Emoji_Presentation", "EmojiPresentation"),
    ("Emoji_Modifier", "EmojiModifier"), ("Emoji_Modifier_Base", "EmojiModifierBase"),
    ("Emoji_Component", "EmojiComponent"), ("Extended_Pictographic", "ExtendedPictographic"),
]


def fetch(ucd):
    os.makedirs(ucd, exist_ok=True)
    for name in FILES:
        path = os.path.join(ucd, os.path.basename(name))
        if os.path.exists(path):
            continue
        url = f"https://www.unicode.org/Public/{VERSION}/ucd/{name}"
        sys.stderr.write(f"fetching {url}\n")
        with urllib.request.urlopen(url, timeout=120) as r, open(path, "wb") as f:
            f.write(r.read())


def read_lines(ucd, name):
    with open(os.path.join(ucd, name), encoding="utf8") as f:
        for line in f:
            line = line.split("#", 1)[0].strip()
            if line:
                yield [p.strip() for p in line.split(";")]


def code_range(text):
    if ".." in text:
        a, b = text.split("..")
        return int(a, 16), int(b, 16)
    return int(text, 16), int(text, 16)


def read_props(ucd, name, field=1):
    """{property: [(lo, hi), ...]} from a `code ; Prop` file."""
    props = defaultdict(list)
    for parts in read_lines(ucd, name):
        if len(parts) < field + 1:
            continue
        props[parts[field]].append(code_range(parts[0]))
    return props


def read_unicode_data(ucd):
    """{code: (category, decimal, upper, lower, title)}; ranges expanded."""
    data = {}
    first = None
    for p in read_lines(ucd, "UnicodeData.txt"):
        code = int(p[0], 16)
        name = p[1]
        entry = (p[2], p[6], p[12], p[13], p[14])
        if name.endswith(", First>"):
            first = code
            continue
        if name.endswith(", Last>"):
            for c in range(first, code + 1):
                data[c] = entry
            first = None
            continue
        data[code] = entry
    return data


# --- Range tables --------------------------------------------------------------

def to_ranges(points):
    """Sorted code points -> [(lo, hi, stride)] as Go's maketables: a run of
    points with one stride becomes one range; a stride-1 run is preferred."""
    points = sorted(set(points))
    out = []
    i = 0
    n = len(points)
    while i < n:
        lo = points[i]
        # Longest stride-1 run first.
        j = i
        while j + 1 < n and points[j + 1] == points[j] + 1:
            j += 1
        if j > i:
            out.append((lo, points[j], 1))
            i = j + 1
            continue
        # A run with a bigger stride, when it has at least three members.
        if i + 1 < n:
            stride = points[i + 1] - points[i]
            j = i + 1
            while j + 1 < n and points[j + 1] - points[j] == stride and points[j + 1] - points[j - 1] != 2:
                j += 1
            if j - i >= 2:
                out.append((lo, points[j], stride))
                i = j + 1
                continue
        out.append((lo, lo, 1))
        i += 1
    return out


def ranges_of(pairs):
    points = []
    for lo, hi in pairs:
        points.extend(range(lo, hi + 1))
    return to_ranges(points)


def tagged_ranges(tag_of, codes):
    """{code: tag} -> [(lo, hi, tag)] merging consecutive codes with one tag."""
    out = []
    for c in sorted(codes):
        t = tag_of(c)
        if out and out[-1][1] == c - 1 and out[-1][2] == t:
            out[-1] = (out[-1][0], c, t)
        else:
            out.append((c, c, t))
    return out


# --- Case tables ---------------------------------------------------------------

def case_ranges(data):
    """Go's CaseRanges from the simple mappings of UnicodeData.txt."""
    deltas = {}
    for c, (cat, dec, up, low, title) in data.items():
        u = int(up, 16) if up else c
        l = int(low, 16) if low else c
        t = int(title, 16) if title else u
        if (u, l, t) != (c, c, c):
            deltas[c] = (u - c, l - c, t - c)
    codes = sorted(deltas)
    out = []
    i = 0
    while i < len(codes):
        c = codes[i]
        # An Upper/Lower alternating run: (0, 1, 0) at c, (-1, 0, -1) at c+1.
        if deltas[c] == (0, 1, 0) and deltas.get(c + 1) == (-1, 0, -1):
            j = c
            while deltas.get(j) == (0, 1, 0) and deltas.get(j + 1) == (-1, 0, -1):
                j += 2
            out.append((c, j - 1, UPPER_LOWER, UPPER_LOWER, UPPER_LOWER))
            while i < len(codes) and codes[i] < j:
                i += 1
            continue
        d = deltas[c]
        j = c
        while deltas.get(j + 1) == d:
            j += 1
        out.append((c, j, d[0], d[1], d[2]))
        while i < len(codes) and codes[i] <= j:
            i += 1
    return out


def apply_case(ranges, c, which):
    """What CASE_RANGES says for `c` (checks the generator's own table)."""
    for lo, hi, du, dl, dt in ranges:
        if lo <= c <= hi:
            d = (du, dl, dt)[which]
            if d == UPPER_LOWER:
                return lo + (((c - lo) & ~1) | (which & 1))
            return c + d
    return c


def case_orbit(folds, ranges):
    """Go's caseOrbit: classes of CaseFolding (C+S) that to_lower / to_upper
    alone do not cycle through, as `from -> next` pairs."""
    classes = defaultdict(set)
    for c, target in folds.items():
        classes[target].add(c)
        classes[target].add(target)
    orbit = []
    for members in classes.values():
        members = sorted(members)
        if len(members) < 2:
            continue
        ok = True
        for k, m in enumerate(members):
            nxt = members[(k + 1) % len(members)]
            l = apply_case(ranges, m, 1)
            u = apply_case(ranges, m, 0)
            step = l if l != m else u
            if step != nxt:
                ok = False
                break
        if not ok:
            for k, m in enumerate(members):
                orbit.append((m, members[(k + 1) % len(members)]))
    return sorted(orbit)


# --- Output ----------------------------------------------------------------------

def flat(name, ty, rows, per_line=6, doc=None):
    nums = [str(x) for row in rows for x in row]
    out = io.StringIO()
    if doc:
        out.write(f"/// {doc}\n")
    out.write(f"pub const {name}: [{len(nums)}]{ty} = [\n")
    width = len(rows[0]) if rows else 1
    group = width * max(1, per_line // width)
    for i in range(0, len(nums), group):
        out.write("\t" + ", ".join(nums[i:i + group]) + ",\n")
    out.write("]\n")
    return out.getvalue()


def generate(ucd):
    data = read_unicode_data(ucd)
    props = read_props(ucd, "PropList.txt")
    derived = read_props(ucd, "DerivedCoreProperties.txt")
    emoji = read_props(ucd, "emoji-data.txt")
    scripts = read_props(ucd, "Scripts.txt")
    widths = read_props(ucd, "EastAsianWidth.txt")
    all_props = {}
    all_props.update(props)
    all_props.update({k: v for k, v in derived.items() if k != "InCB"})
    all_props.update(emoji)

    out = io.StringIO()
    out.write(f"""// Generated by scripts/gen_unicode.py from the
// Unicode Character Database {VERSION}. Do not edit: run the script.
//
// Range tables are flat arrays of `lo, hi, stride` (a code point `c` is in
// the range when `lo <= c <= hi` and `(c - lo) % stride == 0`), sorted by
// `lo`; the category and script tables carry an enum index instead of a
// stride. The docstring of the script says how the case tables are laid out.

const search := @import("search.mete")

// The Unicode version of the tables.
pub const VERSION: str = "{VERSION}"

// A delta in `CASE_RANGES` that means "an alternating Upper/Lower run".
pub const UPPER_LOWER: i32 = {UPPER_LOWER}

""")

    # Categories.
    cat_index = {c: i for i, c in enumerate(CATEGORIES)}
    out.write("// The general category of every assigned code point (Cn is what is not here).\n")
    out.write("pub enum Category {\n")
    for c in CATEGORIES:
        out.write(f"\t{c}\n")
    out.write("\n\t// The two-letter name (`Lu`).\n\tpub fn name(self) -> str {\n\t\tmatch self {\n")
    for c in CATEGORIES:
        out.write(f'\t\t\t{c} => "{c}"\n')
    out.write("\t\t}\n\t}\n}\n\n")
    cats = tagged_ranges(lambda c: cat_index[data[c][0]], data.keys())
    out.write(flat("CATEGORY", "u32", cats,
                        doc="`lo, hi, category` triples: the general category of every assigned code point."))
    out.write("\n")

    # Scripts.
    # `Unknown` (Zzzz) is last: the script of what Scripts.txt does not list.
    script_names = sorted(s for s in scripts if s != "Unknown") + ["Unknown"]
    script_index = {s: i for i, s in enumerate(script_names)}
    out.write("// The script of a code point (Scripts.txt); `Unknown` for what has none.\n")
    out.write("pub enum Script {\n")
    for s in script_names:
        out.write(f"\t{s}\n")
    out.write("\n\t// The name as in Scripts.txt (`Latin`).\n\tpub fn name(self) -> str {\n\t\tmatch self {\n")
    for s in script_names:
        out.write(f'\t\t\t{s} => "{s}"\n')
    out.write("\t\t}\n\t}\n}\n\n")
    script_of = {}
    for s, pairs in scripts.items():
        for lo, hi in pairs:
            for c in range(lo, hi + 1):
                script_of[c] = script_index[s]
    out.write(flat("SCRIPT", "u32", tagged_ranges(lambda c: script_of[c], script_of.keys()),
                        doc="`lo, hi, script` triples: the script of every code point that has one."))
    out.write("\n")

    # Properties.
    out.write("// Binary properties (PropList.txt, DerivedCoreProperties.txt, emoji-data.txt).\n")
    out.write("pub enum Property {\n")
    for _, variant in PROPERTIES:
        out.write(f"\t{variant}\n")
    out.write("\n\t// The name as in the data files (`White_Space`).\n\tpub fn name(self) -> str {\n\t\tmatch self {\n")
    for name, variant in PROPERTIES:
        out.write(f'\t\t\t{variant} => "{name}"\n')
    out.write("\t\t}\n\t}\n}\n\n")
    prop_tables = {}
    for name, variant in PROPERTIES:
        if name not in all_props:
            raise SystemExit(f"property {name} is not in the data files")
        prop_tables[name] = ranges_of(all_props[name])
    # The table of a property is returned as a view of the constant;
    # the arms' arrays have different lengths and each becomes the `[]u32`
    #. Kept in step with what those fixes wrote into tables.mete.
    out.write(
        "// The range table of the property `p` (`lo, hi, stride` triples, sorted,\n"
        "// for `search.in_table`): the program's data, viewed in place;\n"
        "// each arm's array becomes the `[]u32`.\n"
        "pub fn property_table(p: Property) -> []u32 {\n\tmatch p {\n"
    )
    for name, variant in PROPERTIES:
        out.write(f"\t\t{variant} => PROP_{name.upper()}\n")
    out.write("\t}\n}\n\n")
    out.write(
        "// Does `c` have the property `p`?\n"
        "pub fn has_property(p: Property, c: char) -> bool {\n"
        "\tsearch.in_table(property_table(p), c)\n}\n\n"
    )
    for name, variant in PROPERTIES:
        out.write(flat(f"PROP_{name.upper()}", "u32", prop_tables[name],
                        doc=f"`lo, hi, stride` ranges of the code points with the property {name}."))
        out.write("\n")

    # East Asian width: W and F.
    wide = []
    for w in ("W", "F"):
        wide.extend(widths.get(w, []))
    out.write("// East_Asian_Width W and F (two columns in a terminal).\n")
    out.write(flat("WIDE", "u32", ranges_of(wide)))
    out.write("\n")

    # Decimal digits: the zero of every run of ten.
    zeros = sorted(c for c, e in data.items() if e[1] == "0" and e[0] == "Nd")
    out.write("// The zero of every run of ten decimal digits (Nd).\n")
    out.write(flat("DIGIT_ZEROS", "u32", [(z,) for z in zeros], per_line=8))
    out.write("\n")

    # Case ranges, orbit, folding.
    ranges = case_ranges(data)
    out.write("// Simple case mappings: `lo, hi, dUpper, dLower, dTitle` (Go's CaseRanges).\n")
    out.write(flat("CASE_RANGES", "i32", ranges, per_line=5))
    out.write("\n")
    folds_simple = {}
    folds_full = {}
    for p in read_lines(ucd, "CaseFolding.txt"):
        code, status, mapping = int(p[0], 16), p[1], p[2]
        if status in ("C", "S"):
            folds_simple[code] = int(mapping, 16)
        elif status == "F":
            folds_full[code] = [int(m, 16) for m in mapping.split()]
    out.write("// `simple_fold`: the next code point of a folding class that\n// `to_lower` / `to_upper` alone do not reach (Go's caseOrbit).\n")
    out.write(flat("CASE_ORBIT", "u32", case_orbit(folds_simple, ranges), per_line=8))
    out.write("\n")
    out.write("// CaseFolding.txt status C and S: `from, to`.\n")
    out.write(flat("FOLD_SIMPLE", "u32", sorted(folds_simple.items()), per_line=8))
    out.write("\n")
    out.write("// CaseFolding.txt status F: `from, to1, to2, to3` (0 pads).\n")
    rows = [(c, *(m + [0] * (3 - len(m)))) for c, m in sorted(folds_full.items())]
    out.write(flat("FOLD_FULL", "u32", rows, per_line=4))
    out.write("\n")

    # SpecialCasing.txt, unconditional entries only.
    special = []
    for p in read_lines(ucd, "SpecialCasing.txt"):
        if len(p) > 4 and p[4]:
            continue  # a condition (Final_Sigma, a language): handled in code or not at all
        code = int(p[0], 16)
        lower = [int(x, 16) for x in p[1].split()]
        title = [int(x, 16) for x in p[2].split()]
        upper = [int(x, 16) for x in p[3].split()]
        if lower == [code] and title == [code] and upper == [code]:
            continue
        row = [code]
        for m in (lower, title, upper):
            row.extend(m + [0] * (3 - len(m)))
        special.append(tuple(row))
    special.sort()
    out.write("// SpecialCasing.txt without conditions: `code, lower x3, title x3, upper x3`\n// (0 pads). The conditional ones (Final_Sigma, tr/az/lt) are in case.mete.\n")
    out.write(flat("SPECIAL_CASING", "u32", special, per_line=10))

    stats = (f"categories {len(cats)} ranges, scripts {len(script_names)} "
             f"({sum(1 for _ in tagged_ranges(lambda c: script_of[c], script_of.keys()))} ranges), "
             f"properties {len(PROPERTIES)}, case ranges {len(ranges)}, orbit {len(case_orbit(folds_simple, ranges))}, "
             f"fold simple {len(folds_simple)}, fold full {len(folds_full)}, special {len(special)}")
    return doc_comments(out.getvalue()), stats


def doc_comments(text):
    """Makes the `//` block directly over a `pub` item its `///` doc comment
    (M27: `mete doc` reads `///`), as `mete doc --promote` does."""
    lines = text.split("\n")
    for i, line in enumerate(lines):
        if not line.lstrip().startswith("pub "):
            continue
        j = i - 1
        while j >= 0 and lines[j].lstrip().startswith("//") and not lines[j].lstrip().startswith("///"):
            j -= 1
        for k in range(j + 1, i):
            lines[k] = lines[k].replace("//", "///", 1)
    return "\n".join(lines)


def main():
    root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    ucd = os.path.join(root, "target", f"ucd-{VERSION}")
    check = False
    args = sys.argv[1:]
    while args:
        a = args.pop(0)
        if a == "--check":
            check = True
        elif a == "--ucd":
            ucd = args.pop(0)
        else:
            raise SystemExit(__doc__)
    fetch(ucd)
    text, stats = generate(ucd)
    target = os.path.join(root, "lib", "std", "unicode", "tables.mete")
    if check:
        with open(target, encoding="utf8") as f:
            if f.read() != text:
                raise SystemExit(f"{target} is out of date: run scripts/gen_unicode.py")
        print("tables.mete is up to date")
        return
    os.makedirs(os.path.dirname(target), exist_ok=True)
    with open(target, "w", encoding="utf8") as f:
        f.write(text)
    print(f"wrote {target}: {stats}")


if __name__ == "__main__":
    main()
