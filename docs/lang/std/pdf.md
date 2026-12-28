# std.pdf {#std-pdf}

`std.pdf` writes PDF files, and reads, joins and splits them. `mete doc
std.pdf` lists every item.

```mete
const std := @import("std")
const pdf := std.pdf

fn main() -> ! {
	let mut doc := pdf.Document.new()
	doc.title = "Hisobot"
	let font := doc.add_font(std.font.regular())
	let mut page := pdf.Page.new(pdf.A4)
	page.content.text(font, 14.0, 72.0, 760.0, doc.run(font, "Salom, dunyo!"))
	page.content.fill_rgb(0.2, 0.4, 0.8)
	page.content.rect(72.0, 600.0, 200.0, 100.0)
	page.content.fill()
	doc.add(page)
	let bytes := try doc.finish()

	let mut back := try pdf.read(bytes)
	let pages := back.pages()
	print(len(pages))                           // 1
	print(pdf.page_text(back, pages[0]))        // Salom, dunyo!
}
```

Write it down with `fs.write_file("a.pdf", bytes)`.

Lengths are points, 72 to an inch (`pdf.mm(20.0)` for millimetres), from
the **lower left** corner of the page with y going up: 760 is near the top
of an A4 page, which is 842 high. The page draws what you say where you
say it: there are no paragraphs that break by themselves. `std.font.measure`
tells how wide a text is.

| You want | Call |
|---|---|
| a picture | `doc.add_image(…)`, `page.content.draw_image(id, x, y, w, h)` |
| a chart or a drawing | `pdf` draws a [scene](#std-graphics) |
| links, bookmarks | `page.link_uri`, `doc.bookmark` |
| a form to fill in, a note | `doc.add_field`, `doc.annotate` |
| a file inside | `doc.attach(name, data)` |
| a password | `doc.security = pdf.Security{user: "…"}` |
| files joined, pages taken out | `pdf.merge(files)`, `pdf.split(file, pages)` |
| text from a file | `pdf.read(bytes)`, `pdf.page_text` |
| PDF/A, PDF/UA | `doc.pdfa`, `doc.ua` |

## Errors {#std-pdf.errors}

`doc.finish()` gives all mistakes of the drawing as one error with the
page it is on (a `save` left open, a font number that does not exist, a
picture that is not there); `pdf.describe(e)` is the message. Reading
fails with its own error (`pdf.describe_read(e)`): not a PDF, or a wrong
password (`pdf.read_with(bytes, password)`).

Scanned pages have no text: `page_text` gives nothing, and there is no
recognition of letters in std.
