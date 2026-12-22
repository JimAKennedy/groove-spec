# SPDX-License-Identifier: Apache-2.0
"""JSON text, as section 4.2 of the language design defines it, read from bytes.

Every value comes back as a Value that knows its JSON Pointer, line, column and
byte offset. The text is scanned once, front to back, checking UTF-8 as it goes,
so the first fault in the text is the one reported.

Two kinds of fault come out of here:

- TextFault: the text is not JSON (syntax, UTF-8, a raw control character, a lone
  surrogate escape). It has a line and a column and no pointer.
- a value fault, returned beside the root: the text is JSON but breaks a value rule
  (a repeated key, an integer beyond 64 bits, a sixty-fifth level). Only the first
  in text order is kept, and only reported when the whole text is JSON.
"""

INT64_MIN = -(2**63)
INT64_MAX = 2**63 - 1
MAX_DEPTH = 64

_WHITESPACE = b" \t\n\r"
_DIGITS = b"0123456789"
_HEX = b"0123456789abcdefABCDEF"
_SIMPLE_ESCAPES = {
    ord('"'): '"',
    ord("\\"): "\\",
    ord("/"): "/",
    ord("b"): "\b",
    ord("f"): "\f",
    ord("n"): "\n",
    ord("r"): "\r",
    ord("t"): "\t",
}


class TextFault(Exception):
    """The text is not JSON; line and column count from 1."""

    def __init__(self, line, column):
        super().__init__("not JSON text at %d:%d" % (line, column))
        self.line = line
        self.column = column


class Value:
    """One JSON value and where it was written.

    kind is one of object, array, string, integer, number, boolean, null.
    For an object, value is a list of (key, Value) in the order written; for an
    array a list of Value; for a number with a fraction or exponent, its text.
    """

    __slots__ = ("kind", "value", "pointer", "line", "column", "offset")

    def __init__(self, kind, value, pointer, line, column, offset):
        self.kind = kind
        self.value = value
        self.pointer = pointer
        self.line = line
        self.column = column
        self.offset = offset

    def member(self, key):
        for name, item in self.value:
            if name == key:
                return item
        return None

    def keys(self):
        return [name for name, _ in self.value]


def fits_int64(text):
    """Whether a JSON integer, written without a leading zero, is within 64 bits.

    Decided from its digits, not by converting it, so the size of the text never
    matters and no interpreter setting is involved."""
    negative = text.startswith("-")
    digits = text[1:] if negative else text
    limit = str(-INT64_MIN) if negative else str(INT64_MAX)
    if len(digits) != len(limit):
        return len(digits) < len(limit)
    return digits <= limit


def pointer_token(text):
    return text.replace("~", "~0").replace("/", "~1")


class ValueFault:
    """The first value rule broken, with the pointer of the value it is at."""

    __slots__ = ("pointer", "line", "column")

    def __init__(self, pointer, line, column):
        self.pointer = pointer
        self.line = line
        self.column = column


def _utf8_second_byte_range(lead):
    """For a valid lead byte: (bytes that follow, lowest and highest second byte)."""
    if 0xC2 <= lead <= 0xDF:
        return 1, 0x80, 0xBF
    if lead == 0xE0:
        return 2, 0xA0, 0xBF
    if 0xE1 <= lead <= 0xEC or 0xEE <= lead <= 0xEF:
        return 2, 0x80, 0xBF
    if lead == 0xED:
        return 2, 0x80, 0x9F
    if lead == 0xF0:
        return 3, 0x90, 0xBF
    if 0xF1 <= lead <= 0xF3:
        return 3, 0x80, 0xBF
    if lead == 0xF4:
        return 3, 0x80, 0x8F
    return None


class _Reader:
    def __init__(self, data):
        self.data = data
        self.pos = 0
        self.line = 1
        self.column = 1
        self.fault = None

    # -- positions --

    def _peek(self):
        if self.pos < len(self.data):
            return self.data[self.pos]
        return None

    def _fail_here(self):
        """The current byte cannot continue the text, or the text ended too soon."""
        raise TextFault(self.line, self.column)

    def _advance_ascii(self):
        self.pos += 1
        self.column += 1

    def _expect(self, byte):
        if self._peek() != byte:
            self._fail_here()
        self._advance_ascii()

    def _skip_whitespace(self):
        while True:
            byte = self._peek()
            if byte is None or byte not in _WHITESPACE:
                return
            self.pos += 1
            if byte == 0x0A:
                self.line += 1
                self.column = 1
            else:
                self.column += 1

    def _note(self, pointer, line, column):
        if self.fault is None:
            self.fault = ValueFault(pointer, line, column)

    # -- the text --

    def read(self):
        self._skip_whitespace()
        root = self._read_value("", 1)
        self._skip_whitespace()
        if self.pos != len(self.data):
            self._fail_here()
        return root, self.fault

    def _read_value(self, pointer, depth):
        """Read one value. Containers are read with an explicit stack, not recursion."""
        start = self._open(pointer, depth)
        if start[0] == "scalar":
            return start[1]
        root = start[1]
        # Each frame: [value, depth, state, seen keys]; state "first" or "next".
        stack = [[root, depth, "first", set()]]
        while stack:
            frame = stack[-1]
            container, level, state, seen = frame
            self._skip_whitespace()
            closing = ord("]") if container.kind == "array" else ord("}")
            byte = self._peek()
            if state == "first" and byte == closing:
                self._advance_ascii()
                stack.pop()
                continue
            if state == "next":
                if byte == closing:
                    self._advance_ascii()
                    stack.pop()
                    continue
                self._expect(ord(","))
                self._skip_whitespace()
            frame[2] = "next"
            if container.kind == "array":
                child_pointer = "%s/%d" % (container.pointer, len(container.value))
            else:
                if self._peek() != ord('"'):
                    self._fail_here()
                key = self._read_string()
                self._skip_whitespace()
                self._expect(ord(":"))
                self._skip_whitespace()
                child_pointer = container.pointer + "/" + pointer_token(key)
                if key in seen:
                    self._note(child_pointer, self.line, self.column)
                seen.add(key)
            opened = self._open(child_pointer, level + 1)
            child = opened[1]
            if container.kind == "array":
                container.value.append(child)
            else:
                container.value.append((key, child))
            if opened[0] == "container":
                stack.append([child, level + 1, "first", set()])
        return root

    def _open(self, pointer, depth):
        """Start a value: return ("scalar", value) whole, or ("container", value) opened."""
        byte = self._peek()
        line, column, offset = self.line, self.column, self.pos
        if byte == ord("{") or byte == ord("["):
            if depth > MAX_DEPTH:
                self._note(pointer, line, column)
            self._advance_ascii()
            kind = "object" if byte == ord("{") else "array"
            return "container", Value(kind, [], pointer, line, column, offset)
        if byte == ord('"'):
            text = self._read_string()
            return "scalar", Value("string", text, pointer, line, column, offset)
        if byte is not None and (byte == ord("-") or byte in _DIGITS):
            return "scalar", self._read_number(pointer)
        for word, kind, value in (
            (b"true", "boolean", True),
            (b"false", "boolean", False),
            (b"null", "null", None),
        ):
            if byte == word[0]:
                for expected in word:
                    if self._peek() != expected:
                        self._fail_here()
                    self._advance_ascii()
                return "scalar", Value(kind, value, pointer, line, column, offset)
        self._fail_here()

    def _read_digits(self):
        """One or more digits; the first missing digit is the fault."""
        if self._peek() is None or self._peek() not in _DIGITS:
            self._fail_here()
        while self._peek() is not None and self._peek() in _DIGITS:
            self._advance_ascii()

    def _read_number(self, pointer):
        line, column, start = self.line, self.column, self.pos
        integer = True
        if self._peek() == ord("-"):
            self._advance_ascii()
        if self._peek() == ord("0"):
            self._advance_ascii()
        else:
            self._read_digits()
        if self._peek() == ord("."):
            integer = False
            self._advance_ascii()
            self._read_digits()
        if self._peek() is not None and self._peek() in b"eE":
            integer = False
            self._advance_ascii()
            if self._peek() is not None and self._peek() in b"+-":
                self._advance_ascii()
            self._read_digits()
        text = self.data[start : self.pos].decode("ascii")
        if not integer:
            return Value("number", text, pointer, line, column, start)
        if not fits_int64(text):
            # Kept as text: it is never used as a number, and Python 3.11 and later
            # refuse to convert a string of more than 4,300 digits.
            self._note(pointer, line, column)
            return Value("integer", text, pointer, line, column, start)
        return Value("integer", int(text), pointer, line, column, start)

    def _read_hex4(self):
        code = 0
        for _ in range(4):
            byte = self._peek()
            if byte is None or byte not in _HEX:
                self._fail_here()
            code = code * 16 + int(chr(byte), 16)
            self._advance_ascii()
        return code

    def _read_string(self):
        """Read a string from its opening quote; return its text with escapes read."""
        self._advance_ascii()
        parts = []
        while True:
            byte = self._peek()
            if byte is None:
                self._fail_here()
            if byte == ord('"'):
                self._advance_ascii()
                return "".join(parts)
            if byte == ord("\\"):
                parts.append(self._read_escape())
            elif byte < 0x20:
                self._fail_here()
            elif byte < 0x80:
                parts.append(chr(byte))
                self._advance_ascii()
            else:
                parts.append(self._read_utf8())

    def _read_escape(self):
        line, column = self.line, self.column
        self._advance_ascii()
        byte = self._peek()
        if byte is not None and byte in _SIMPLE_ESCAPES:
            self._advance_ascii()
            return _SIMPLE_ESCAPES[byte]
        if byte != ord("u"):
            self._fail_here()
        self._advance_ascii()
        unit = self._read_hex4()
        if 0xDC00 <= unit <= 0xDFFF:
            raise TextFault(line, column)
        if not 0xD800 <= unit <= 0xDBFF:
            return chr(unit)
        # A high surrogate's pairing is judged only once the escape after it is
        # complete (section 4.2): the text ending first is a text that ends too
        # soon, and a bad character within that escape is a syntax fault there.
        byte = self._peek()
        if byte is None:
            self._fail_here()
        if byte != ord("\\"):
            raise TextFault(line, column)
        self._advance_ascii()
        byte = self._peek()
        if byte is not None and byte in _SIMPLE_ESCAPES:
            raise TextFault(line, column)
        if byte != ord("u"):
            self._fail_here()
        self._advance_ascii()
        low = self._read_hex4()
        if not 0xDC00 <= low <= 0xDFFF:
            raise TextFault(line, column)
        return chr(0x10000 + ((unit - 0xD800) << 10) + (low - 0xDC00))

    def _read_utf8(self):
        """One multi-byte UTF-8 sequence, checked against Unicode Table 3-7."""
        lead = self.data[self.pos]
        shape = _utf8_second_byte_range(lead)
        if shape is None:
            self._fail_here()
        following, low, high = shape
        for index in range(1, following + 1):
            at = self.pos + index
            column = self.column + index
            if at >= len(self.data):
                raise TextFault(self.line, column)
            byte = self.data[at]
            if index > 1:
                low, high = 0x80, 0xBF
            if not low <= byte <= high:
                raise TextFault(self.line, column)
        end = self.pos + following + 1
        character = self.data[self.pos : end].decode("utf-8")
        self.pos = end
        self.column += 1
        return character


def parse(data):
    """Read JSON text from bytes.

    Returns (root, fault): the root Value, and the first value rule broken in
    text order as a ValueFault, or None. Raises TextFault when the text is not
    JSON.
    """
    return _Reader(bytes(data)).read()
