# std.encoding.xml {#std-xml}

`std.encoding.xml` reads and writes XML 1.0: a text as a tree
(`xml.parse`), or an event at a time for a text too large for one
(`xml.Reader`), and a `xml.Writer` that escapes what it writes. The text
is UTF-8. `mete doc std.encoding.xml` lists every item.

```mete
const xml := @import("std").encoding.xml

fn main() -> ! {
	let doc := try xml.parse("<feed lang=\"uz\"><title>News &amp; more</title><item id=\"1\"><name>one</name></item><item id=\"2\"><name>two</name></item></feed>")
	print(doc.root.tag())                       // feed
	print(doc.root.attr("lang"))                // uz
	let title := doc.root.find("title") else xml.Node.Text("")
	print(title.text())                         // News & more
	for item in doc.root.find_all("item") {
		let name := item.find("name") else xml.Node.Text("")
		print("{item.attr("id") else "?"}: {name.text()}")
	}
}
```

The loop prints `1: one` and `2: two`.

## The tree {#std-xml.tree}

`xml.parse(text)` gives a `xml.Document`: its `root` element, and what the
text has around it (`version`, `encoding`, `standalone`, `doctype`, each
`""` when absent; `prolog` and `epilog`, the comments and instructions
before and after the root).

A `xml.Node` is one of `Element`, `Text`, `CData`, `Comment` and
`ProcessingInstruction`. The calls are for an element, and give nothing
for the rest:

| Call | Gives |
|---|---|
| `n.tag()` | the element's name without its prefix: `item` of `<p:item>` |
| `n.name()` | the whole name: `local`, `prefix`, `namespace` |
| `n.attr(name)` | an attribute's value, entities replaced; `none` when there is none |
| `n.attributes()` | all of them, in the order of the text |
| `n.find(name)`, `n.find_all(name)` | the first child element of that name, or `none`; all of them |
| `n.descendant(name)`, `n.descendants(name)` | the same at any depth, in the order of the text |
| `n.elements()` | the child elements |
| `n.children()` | every child: text, comments and the rest too |
| `n.text()` | the text of the element and of everything inside it, joined |
| `n.kind()`, `n.is_element()` | "element", "text", … |

`find` and `find_all` look at the children only, one level down;
`descendant` goes all the way. Names are matched without their prefix.

`text()` gives the text as it is in the document, the line breaks and
spaces between the elements too: `trim()` it, or ask the element that
holds only text.

```mete
const xml := @import("std").encoding.xml

fn main() -> ! {
	let doc := try xml.parse("<a>\n  <b>one</b>\n  <c><b>two</b></c>\n  <raw><![CDATA[x < y]]></raw>\n  <empty/>\n</a>")
	let root := doc.root.clone()
	print(len(root.children()))                 // 9
	print(len(root.elements()))                 // 4
	print(len(root.find_all("b")))              // 1
	print(len(root.descendants("b")))           // 2
	let raw := root.find("raw") else xml.Node.Text("")
	print(raw.text())                           // x < y
	let empty := root.find("empty") else xml.Node.Text("?")
	print(empty.text() == "")                   // true
	print(root.find("nothing") == none)         // true
}
```

`doc.root` is a part of the document: `let root := doc.root` moves it out,
after which `doc` cannot be used. Call through it (`doc.root.find(...)`),
or take a copy, as above.

## Namespaces {#std-xml.ns}

A prefix is bound to its namespace while the text is read, and a name
carries both. Two names are equal when their local part and namespace
are, whatever the prefix.

```mete
const xml := @import("std").encoding.xml

fn main() -> ! {
	let doc := try xml.parse("<a xmlns=\"urn:x\" xmlns:p=\"urn:p\"><p:b k=\"v\"/></a>")
	let b := doc.root.find("b") else xml.Node.Text("")
	let name := b.name()
	print(name.local)                           // b
	print(name.prefix)                          // p
	print(name.namespace)                       // urn:p
	print(name)                                 // p:b
	print(doc.root.name().namespace)            // urn:x
}
```

A prefix that no `xmlns:` binds is `Error.UnboundPrefix`.

## An event at a time {#std-xml.reader}

A `xml.Reader` gives the text step by step and keeps no tree: `next()` is
the next `xml.Event`, or `none` at the end.

```mete
const xml := @import("std").encoding.xml

fn main() -> ! {
	let mut r := xml.Reader.new("<list><item>a</item><item>b</item></list>")
	let mut items := 0
	while true {
		let event := (try r.next()) else { break }
		match event {
			Start(name, _) => {
				if name.local == "item" {
					items += 1
				}
			}
			_ => {}
		}
	}
	print(items)                                // 2
}
```

| Event | For |
|---|---|
| `Start(name, attributes)` | `<name …>`; `<name/>` gives a `Start` and then an `End` |
| `End(name)` | `</name>` |
| `Text(text)` | the text between tags, entities replaced; text of spaces only too |
| `CData(text)` | `<![CDATA[…]]>` |
| `Comment(text)` | `<!-- … -->` |
| `ProcessingInstruction(target, data)` | `<?target data?>` |
| `Declaration(version, encoding, standalone)` | `<?xml …?>` |
| `Doctype(text)` | `<!DOCTYPE …>` |

`r.depth()` is how many elements are open, and `r.line_number()` and
`r.col()` where the reader stands.

## Writing {#std-xml.write}

A `xml.Writer` writes the tags and escapes the text and the attributes'
values. `Writer.new("  ")` puts each element on a line, indented by that
text; `Writer.new("")` writes one line.

```mete
const xml := @import("std").encoding.xml

fn main() {
	let mut w := xml.Writer.new("")
	w.start("list")
	w.attr("note", "a \"b\" <c>")
	w.text_element("item", "x < y & z")
	w.start("empty")
	w.end()
	w.end()
	print(w.done())
	// <list note="a &quot;b&quot; &lt;c&gt;"><item>x &lt; y &amp; z</item><empty/></list>
}
```

| Call | Writes |
|---|---|
| `w.declaration("1.0", "UTF-8")` | `<?xml version="1.0" encoding="UTF-8"?>` |
| `w.start(name)`, `w.end()` | an element's opening and its closing; one that got nothing inside is `<name/>` |
| `w.attr(name, value)` | an attribute of the element just started, before anything is written inside it |
| `w.text(text)` | text, escaped |
| `w.text_element(name, text)` | `<name>text</name>` |
| `w.cdata(text)`, `w.comment(text)`, `w.instruction(target, data)`, `w.doctype(text)` | the rest |
| `w.done()` | the text; the writer is used up |

`xml.encode(doc, indent)` and `xml.encode_node(node, indent)` write a tree
back; `xml.escape(text, false)` is the escaping alone (`true` for an
attribute's value: quotes too).

## Errors {#std-xml.errors}

Every `xml.Error` carries `line` and `col`, both from 1; `col` counts
bytes.

| Error | The text |
|---|---|
| `UnexpectedEnd` | ends inside a tag, a comment, or before the root is closed; is empty |
| `Unexpected(found, expected)` | has a character that cannot be there: `<a x=1/>` (a value without quotes), a bare `<` in text |
| `Mismatched(found, expected)` | closes another element than the open one: `<a><b></a>` |
| `UnknownEntity(name)` | has `&name;` that is not `lt`, `gt`, `amp`, `quot` or `apos`: `&nbsp;` |
| `BadReference` | has `&#…;` that is no character, or a `&` without its `;` |
| `UnboundPrefix(prefix)` | uses a prefix no `xmlns:` binds |
| `DuplicateAttribute(name)` | has an attribute twice on one element |
| `TrailingData` | has a second root element, or text outside the root |
| `TooDeep` | nests elements deeper than 512 |

```mete
const xml := @import("std").encoding.xml

fn check(text: str) -> str {
	let doc := xml.parse(text) else |e| {
		return "{e}"
	}
	"ok: {doc.root.tag()}"
}

fn main() {
	print(check("<a><b/></a>"))                 // ok: a
	print(check("<a><b></a>"))                  // Error.Mismatched(line: 1, col: 9, found: "a", expected: "b")
	print(check("<a>"))                         // Error.UnexpectedEnd(line: 1, col: 4)
	print(check("<a/><b/>"))                    // Error.TrailingData(line: 1, col: 5)
	print(check("<a>&nbsp;</a>"))               // Error.UnknownEntity(line: 1, col: 4, name: "nbsp")
	print(check("<p:a/>"))                      // Error.UnboundPrefix(line: 1, col: 2, prefix: "p")
	print(check("<a x=\"1\" x=\"2\"/>"))        // Error.DuplicateAttribute(line: 1, col: 10, name: "x")
}
```

## Edge cases {#std-xml.edges}

| Case | What happens |
|---|---|
| `&amp;`, `&lt;`, `&#65;`, `&#x42;` | replaced when read; written back as entities where needed |
| `&nbsp;`, `&copy;` and other names of HTML | `Error.UnknownEntity`: XML has five; write `&#160;` |
| entities a DTD declares | not read: `Error.UnknownEntity`; no DTD is checked, no schema |
| `<![CDATA[a < b]]>` | a `CData` node; `text()` gives its text as it is |
| spaces and line breaks between elements | `Text` nodes of their own: `elements()` passes over them, `children()` does not |
| `<a/>` and `<a></a>` | the same element, without children |
| an attribute without quotes, a tag in capitals closed in small letters | errors: this is XML, not HTML |
| a text without a root element | `Error.TrailingData` for plain text, `Error.UnexpectedEnd` for an empty one |
| comments | kept: nodes of the tree, written back |
| a text in another encoding than UTF-8 | not read, whatever its declaration says |

## Not here {#std-xml.not}

| Looked for | Is |
|---|---|
| `ElementTree.fromstring`, `DOMParser`, `quick_xml` | `xml.parse(text)` for a tree, `xml.Reader` for events |
| `root.find("a/b")`, XPath | a step at a time: `root.find("a")`, then `.find("b")`; `descendant` for any depth |
| `el.text` of the element only, without its children's | `children()`, and the `Text` ones of them |
| `el.get("id", "0")` | `el.attr("id") else "0"` |
| a struct from XML, XML from a struct | not in std: read the tree, write with a `Writer` |
| HTML | not XML: an HTML page is not read by this module |
| a tree changed in place | a `Node` is a value: build the new one (`xml.Node.Element(name, attributes, children)`) or write with a `Writer` |
| validation by a DTD or a schema | not in std |
| JSON, TOML, CSV | [std.encoding](#std-encoding) |
