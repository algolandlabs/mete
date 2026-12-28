# How lldb shows the values of a Mete program (N-T41). tools/ld writes this
# file into each APP.dSYM, where lldb looks for it; lldb runs it only when
# it is allowed to:
#
#     settings set target.load-script-from-symbol-file true
#
# (a line of ~/.lldbinit), or for one program by the command lldb prints.
#
# The layouts are the ones khan writes into the debug information
# (tools/khan/mach/debug.mete): this file only reads them. A value not yet
# set holds any bytes, so nothing here trusts a length or an address: what
# cannot be read is shown as `?`, never as an error.

import lldb

# The most bytes of a text and the most items of a list shown.
MAX_TEXT = 1024
MAX_ITEMS = 256
# The most members of a value, or items of a list, shown in one line.
IN_LINE = 8


def show_char(value, _):
	"""A `char`, which lldb knows as C's `char32_t`."""
	code = value.GetValueAsUnsigned(0)
	return quoted(chr(code), "'") if code < 0x110000 else "?"


def child(value, name):
	"""The member `name` as the layout has it, not as this file shows it."""
	return value.GetNonSyntheticValue().GetChildMemberWithName(name)


def quoted(text, quote):
	"""A text as Mete writes it."""
	out = []
	for c in text:
		if c in (quote, "\\"):
			out.append("\\" + c)
		elif c == "\n":
			out.append("\\n")
		elif c == "\t":
			out.append("\\t")
		elif c.isprintable():
			out.append(c)
		else:
			out.append("\\u{%x}" % ord(c))
	return quote + "".join(out) + quote


def show_str(value, _):
	"""A `str`: its bytes are at `data`, or, when the top bit of `buf` is
	set, in the value itself, the length in the byte that bit is of."""
	value = value.GetNonSyntheticValue()
	buf = child(value, "buf").GetValueAsUnsigned(0)
	if buf >> 63:
		at, size = value.GetLoadAddress(), buf >> 56 & 127
		if size > 23:
			return "?"
	else:
		at = child(value, "data").GetValueAsUnsigned(0)
		size = child(value, "len").GetValueAsSigned(0)
	if size == 0:
		return '""'
	if size < 0 or at == lldb.LLDB_INVALID_ADDRESS:
		return "?"
	error = lldb.SBError()
	data = value.GetProcess().ReadMemory(at, min(size, MAX_TEXT), error)
	if not error.Success() or data is None:
		return "?"
	return quoted(data.decode("utf-8", "replace"), '"') + ("..." if size > MAX_TEXT else "")


def list_len(value):
	"""The length of a `[]T` or a `[..]T`; None for one not set."""
	size = child(value, "len")
	if not size.IsValid() or size.GetError().Fail():
		return None
	n = size.GetValueAsSigned(-1)
	return n if 0 <= n < 1 << 48 else None


def header(value):
	"""The struct of a list: a `[..]T` is a pointer to its own, null when
	it is empty."""
	value = value.GetNonSyntheticValue()
	if value.GetType().IsPointerType():
		if value.GetValueAsUnsigned(0) == 0:
			return None
		return value.Dereference().GetNonSyntheticValue()
	return value


def show_list(value, _):
	"""The length; of a pointer to a list, whose items lldb does not open by
	itself, the first items too."""
	items = List(value, None)
	items.update()
	if items.n is None:
		return "?"
	text = "len %d" % items.total
	if value.GetType().IsPointerType() and items.n > 0:
		shown = [text_of(items.get_child_at_index(k)) for k in range(min(items.n, IN_LINE))]
		if items.total > len(shown):
			shown.append("...")
		text += " [" + ", ".join(shown) + "]"
	return text


class List:
	"""The items of a `[]T` or a `[..]T` as its children."""

	def __init__(self, value, _):
		self.value = value
		# The items shown (None: the list cannot be read), and all it has.
		self.n = None
		self.total = 0

	def update(self):
		self.n = 0
		self.total = 0
		at = header(self.value)
		if at is None:
			return False
		n = list_len(at)
		self.data = child(at, "data")
		if n is None or not self.data.IsValid():
			self.n = None
			return False
		self.total = n
		self.item = self.data.GetType().GetPointeeType()
		self.n = min(n, MAX_ITEMS)
		return False

	def num_children(self):
		return self.n or 0

	def has_children(self):
		return True

	def get_child_index(self, name):
		try:
			return int(name.strip("[]"))
		except ValueError:
			return -1

	def get_child_at_index(self, k):
		if k < 0 or k >= self.num_children():
			return None
		at = self.data.GetValueAsUnsigned(0) + k * self.item.GetByteSize()
		return self.data.CreateValueFromAddress("[%d]" % k, at, self.item)


def text_of(value):
	"""A value in one line: its summary, its number, or its members."""
	if value is None or not value.IsValid() or value.GetError().Fail():
		return "?"
	if value.GetSummary():
		return value.GetSummary()
	if value.GetValue():
		return value.GetValue()
	return "{" + members(value) + "}"


def members(value):
	count = value.GetNumChildren()
	parts = [value.GetChildAtIndex(k) for k in range(min(count, IN_LINE))]
	shown = ["%s = %s" % (m.GetName(), text_of(m)) for m in parts]
	return ", ".join(shown + (["..."] if count > IN_LINE else []))


def show_optional(value, _):
	if child(value, "has").GetValueAsUnsigned(0) == 0:
		return "none"
	return text_of(child(value, "value"))


def field_names(kind):
	return [kind.GetFieldAtIndex(k).GetName() for k in range(kind.GetNumberOfFields())]


def is_union(kind, _):
	"""Whether a type is an error union, `E!T`."""
	return "!" in kind.GetName() and field_names(kind) in (["error"], ["error", "value"])


def show_union(value, _):
	"""The error by its name, else the value."""
	error = child(value, "error")
	if error.GetValueAsUnsigned(0) != 0:
		return error.GetValue() or "?"
	inner = child(value, "value")
	return text_of(inner) if inner.IsValid() else "ok"


def is_enum(kind, _):
	"""Whether a type is an enum with data: its tag, then a union of a
	struct a variant."""
	if field_names(kind) != ["tag", "data"]:
		return False
	return kind.GetFieldAtIndex(1).GetType().GetTypeClass() == lldb.eTypeClassUnion


def show_enum(value, _):
	"""The variant it is, with its own data alone."""
	name = child(value, "tag").GetValue() or "?"
	data = child(child(value, "data"), name)
	return "%s(%s)" % (name, members(data)) if data.IsValid() else name


def __lldb_init_module(debugger, _):
	# A command this lldb does not know (`--recognizer-function` is of
	# version 15) leaves its values shown as they are laid out.
	answer = lldb.SBCommandReturnObject()

	def run(command):
		debugger.GetCommandInterpreter().HandleCommand(command % {"py": __name__}, answer)

	# lldb knows the numbers as C's: a byte is a number, not a letter.
	run("type format add -w mete -f u 'unsigned char'")
	run("type format add -w mete -f d 'signed char'")
	run("type summary add -w mete -v -F %(py)s.show_char char32_t")
	run("type summary add -w mete -F %(py)s.show_str str")
	lists = r"^\[(\.\.)?\].+$"
	run("type summary add -w mete -e -x '" + lists + "' -F %(py)s.show_list")
	run("type synthetic add -w mete -x '" + lists + "' -l %(py)s.List")
	run(r"type summary add -w mete -x '^\?.+$' -F %(py)s.show_optional")
	run("type summary add -w mete --recognizer-function -F %(py)s.show_union %(py)s.is_union")
	run("type summary add -w mete --recognizer-function -F %(py)s.show_enum %(py)s.is_enum")
	run("type category enable mete")
