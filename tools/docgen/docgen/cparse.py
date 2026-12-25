"""C and C++ parsing.

Two independent passes are combined:

``tree_sitter_pass``
    A real grammar (tree-sitter-c / tree-sitter-cpp).  Accurate extents,
    parameters, class and namespace context.  It chokes on 16-bit Windows
    keywords (``_far``, ``_pascal``, ``_based``), which is why it is not used
    alone.

``heuristic_pass``
    A brace-first scanner that strips comments, strings and preprocessor lines
    and then classifies every top-level ``{``.  It understands K&R definitions,
    ``_loadds``/``WINAPI`` decoration and definitions hidden inside inactive
    ``#ifdef`` branches, which is exactly what this codebase needs.

The union of both passes is what gets documented, so a function found by either
parser always receives a page.
"""

from __future__ import annotations

import re
from dataclasses import dataclass, field

from .util import read_text, source_hash

C_KEYWORDS = {
    "if", "else", "for", "while", "do", "switch", "case", "default", "return",
    "sizeof", "goto", "break", "continue", "typedef", "struct", "union", "enum",
    "class", "namespace", "template", "operator", "new", "delete", "throw", "try",
    "catch", "using", "public", "private", "protected", "virtual", "friend",
    "__asm", "_asm", "asm", "__try", "__except", "__finally", "asm",
}

TYPE_WORDS = {
    "void", "char", "short", "int", "long", "float", "double", "unsigned",
    "signed", "const", "volatile", "struct", "union", "enum", "register",
    "static", "extern", "inline", "far", "_far", "__far", "near", "_near",
    "__near", "pascal", "_pascal", "__pascal", "cdecl", "_cdecl", "__cdecl",
    "loadds", "_loadds", "based", "_based", "huge", "_huge", "api",
}

IDENT = re.compile(r"[A-Za-z_$?@][A-Za-z0-9_$?@]*")
STORAGE_RE = re.compile(r"\b(static|extern|inline|__inline|_inline)\b")


# ---------------------------------------------------------------------------
# Masking
# ---------------------------------------------------------------------------


def mask_comments_and_strings(text: str) -> str:
    """Blank out comments and string/char literal bodies, preserving offsets.

    Newlines are preserved so that offsets map 1:1 to the original file, which
    keeps every reported line number exact.
    """
    out = list(text)
    i = 0
    n = len(text)
    while i < n:
        ch = text[i]
        nxt = text[i + 1] if i + 1 < n else ""
        if ch == "/" and nxt == "*":
            j = text.find("*/", i + 2)
            j = n if j < 0 else j + 2
            for k in range(i, j):
                if out[k] != "\n":
                    out[k] = " "
            i = j
        elif ch == "/" and nxt == "/":
            j = text.find("\n", i)
            j = n if j < 0 else j
            for k in range(i, j):
                out[k] = " "
            i = j
        elif ch == "'":
            j = i + 1
            while j < n and text[j] not in "'\n":
                j += 2 if text[j] == "\\" else 1
            for k in range(i + 1, min(j, n)):
                if out[k] != "\n":
                    out[k] = " "
            i = min(j + 1, n)
        elif ch == '"':
            j = i + 1
            while j < n and text[j] not in '"\n':
                j += 2 if text[j] == "\\" else 1
            for k in range(i + 1, min(j, n)):
                if out[k] != "\n":
                    out[k] = " "
            i = min(j + 1, n)
        else:
            i += 1
    return "".join(out)


def mask_preprocessor(masked: str) -> tuple[str, dict[int, str]]:
    """Blank preprocessor directive lines and inactive ``#if 0`` regions.

    Returns the masked text plus a mapping of line number to directive text.
    Blanking the directives stops ``#define X {`` from corrupting brace depth;
    blanking ``#if 0`` regions removes code the compiler never sees, which
    otherwise leaves unbalanced braces behind.
    """
    lines = masked.split("\n")
    directives: dict[int, str] = {}
    active: list[bool] = []          # one entry per open conditional
    i = 0
    while i < len(lines):
        stripped = lines[i].lstrip()
        if stripped.startswith("#"):
            start = i
            collected = [lines[i].strip()]
            while lines[i].rstrip().endswith("\\") and i + 1 < len(lines):
                i += 1
                collected.append(lines[i].strip())
            directive = " ".join(collected)
            directives[start + 1] = directive
            body = directive[1:].split(None, 1)
            key = body[0].lower() if body else ""
            rest = body[1].strip() if len(body) > 1 else ""
            in_else = key in {"else", "elif"}
            # a directive is itself inside an inactive region when any enclosing
            # conditional is inactive
            enclosing_active = all(active) if active else True
            if key in {"if", "ifdef", "ifndef"}:
                active.append(rest not in {"0"})
            elif key == "endif":
                if active:
                    active.pop()
            elif in_else and active:
                if active[-1] is False or rest in {"0", "1"}:
                    active[-1] = not active[-1]
            blank = not enclosing_active or (not all(active) if active else False)
            for k in range(start, i + 1):
                lines[k] = ""
            if blank:
                pass
            i += 1
            continue
        if active and not all(active):
            lines[i] = ""
        i += 1
    return "\n".join(lines), directives


def preprocessor_conditions(directives: dict[int, str]) -> dict[int, list[str]]:
    """Map line number to the stack of ``#if`` conditions enclosing it."""
    stack: list[str] = []
    per_line: dict[int, list[str]] = {}
    for line in sorted(directives):
        directive = directives[line]
        word = directive[1:].split(None, 1)
        key = word[0].lower() if word else ""
        rest = word[1].strip() if len(word) > 1 else ""
        if key in {"if", "ifdef", "ifndef"}:
            stack.append("%s %s" % (key, rest) if rest else key)
        elif key in {"else", "elif"}:
            if stack:
                stack[-1] = "else(%s)" % stack[-1]
        elif key == "endif":
            if stack:
                stack.pop()
        per_line[line] = list(stack)
    return per_line


# ---------------------------------------------------------------------------
# Heuristic scanner
# ---------------------------------------------------------------------------


@dataclass
class RawDefinition:
    name: str
    header: str
    start_line: int
    name_line: int
    end_line: int
    params_text: str
    storage: str
    source: str = "heuristic"

    def to_dict(self) -> dict:
        return {
            "name": self.name,
            "header": self.header,
            "start_line": self.start_line,
            "name_line": self.name_line,
            "end_line": self.end_line,
            "params_text": self.params_text,
            "storage": self.storage,
            "source": self.source,
        }


def _line_starts(text: str) -> list[int]:
    starts = [0]
    for idx, ch in enumerate(text):
        if ch == "\n":
            starts.append(idx + 1)
    return starts


class _LineIndex:
    def __init__(self, text: str):
        self.text = text
        self.starts = _line_starts(text)
        self.count = len(self.starts)

    def line_of(self, offset: int) -> int:
        lo, hi = 0, len(self.starts) - 1
        while lo < hi:
            mid = (lo + hi + 1) // 2
            if self.starts[mid] <= offset:
                lo = mid
            else:
                hi = mid - 1
        return lo + 1

    def line_text(self, line: int) -> str:
        if line < 1 or line > self.count:
            return ""
        start = self.starts[line - 1]
        end = self.starts[line] - 1 if line < self.count else len(self.text)
        return self.text[start:end]


def _find_matching_open_paren(text: str, close_idx: int) -> int:
    depth = 0
    i = close_idx
    while i >= 0:
        ch = text[i]
        if ch == ")":
            depth += 1
        elif ch == "(":
            depth -= 1
            if depth == 0:
                return i
        elif ch in ";{}":
            return -1
        i -= 1
    return -1


def _find_matching_close_brace(text: str, open_idx: int) -> int:
    depth = 0
    i = open_idx
    n = len(text)
    while i < n:
        ch = text[i]
        if ch == "{":
            depth += 1
        elif ch == "}":
            depth -= 1
            if depth == 0:
                return i
        i += 1
    return n - 1


def _identifier_before(text: str, end_idx: int) -> tuple[str, int]:
    """Return (identifier, index of its first character)."""
    i = end_idx
    while i >= 0 and text[i] in " \t\n":
        i -= 1
    if i < 0 or not (text[i].isalnum() or text[i] in "_$?@~"):
        return "", -1
    end = i
    while i >= 0 and (text[i].isalnum() or text[i] in "_$?@~"):
        i -= 1
    return text[i + 1:end + 1], i + 1


# One K&R parameter declaration: a type-ish word, then comma-separated
# declarators ("int nfc, flm;", "CHAR *pch;", "unsigned pgn, cchMax;").
DECL_LINE_RE = re.compile(
    r"^[ \t]*(register[ \t]+)?"
    r"[A-Za-z_][A-Za-z0-9_ \t\*\[\]]*"
    r"(,[ \t]*[A-Za-z_][A-Za-z0-9_ \t\*\[\]]*)*"
    r";?[ \t]*$"
)


def _kr_params_end(text: str, brace_idx: int, index: _LineIndex) -> int:
    """For K&R definitions, walk back over declarations to the ``)`` line."""
    line = index.line_of(brace_idx)
    for _ in range(30):
        line -= 1
        if line < 1:
            return -1
        content = index.line_text(line).rstrip()
        if not content.strip():
            continue          # blank lines may separate header and declarations
        if content.rstrip().endswith(")"):
            return line
        if not DECL_LINE_RE.match(content):
            return -1
    return -1


def scan_definitions(masked: str, recover: bool = True) -> list[RawDefinition]:
    """Brace-first scan of already masked text for function definitions.

    When ``recover`` is set and the file turns out to have unbalanced braces (a
    comment or macro the masker could not follow), a second pass classifies every
    remaining brace, so a function is never lost to one broken brace elsewhere.
    """
    index = _LineIndex(masked)
    depth = 0
    defs: list[RawDefinition] = []
    i = 0
    n = len(masked)
    while i < n:
        ch = masked[i]
        if ch == "{":
            if depth == 0:
                found = _classify(masked, i, index)
                if found:
                    defs.append(found)
            depth += 1
        elif ch == "}":
            depth = max(0, depth - 1)
        i += 1
    if recover and depth != 0:
        known = {(d.name, d.start_line) for d in defs}
        names_at = {(d.name, d.name_line) for d in defs}
        i = 0
        while i < n:
            if masked[i] == "{":
                found = _classify(masked, i, index)
                if found and (found.name, found.start_line) not in known \
                        and (found.name, found.name_line) not in names_at:
                    found.source = "heuristic-recovered"
                    known.add((found.name, found.start_line))
                    names_at.add((found.name, found.name_line))
                    defs.append(found)
            i += 1
    return defs


def _classify(text: str, brace_idx: int, index: _LineIndex) -> RawDefinition | None:
    i = brace_idx - 1
    while i >= 0 and text[i] in " \t\n":
        i -= 1
    if i < 0:
        return None

    paren_open = -1
    if text[i] == ")":
        paren_open = _find_matching_open_paren(text, i)
        if paren_open < 0:
            return None
        name, name_start = _identifier_before(text, paren_open - 1)
        if not name:
            return None
        params_text = text[paren_open + 1: i]
        kr = False
    else:
        # possible K&R definition: "name(a, b) int a; char *b; {"
        close_line = _kr_params_end(text, brace_idx, index)
        if close_line < 1:
            return None
        line_end = index.starts[close_line - 1] + len(index.line_text(close_line).rstrip())
        close_idx = line_end - 1
        paren_open = _find_matching_open_paren(text, close_idx)
        if paren_open < 0:
            return None
        name, name_start = _identifier_before(text, paren_open - 1)
        if not name:
            return None
        params_text = text[paren_open + 1: close_idx]
        kr = True

    if name in C_KEYWORDS or not IDENT.fullmatch(name):
        return None

    # Reject calls and initialisers: "x = f(...)", "a.b(...)", "p->f(...)".
    # Only the same logical line is considered, because a definition may follow a
    # comment block whose characters are blanked to spaces.
    line_start = text.rfind("\n", 0, name_start) + 1
    prefix_on_line = text[line_start:name_start].strip()
    if prefix_on_line and prefix_on_line[-1] in ".=,([{;:":
        return None
    if prefix_on_line.endswith("->"):
        return None

    name_line = index.line_of(name_start)
    start_line = _header_start(text, name_line, index)
    header = "\n".join(
        index.line_text(line) for line in range(start_line, name_line + 1)
    ).strip()

    lowered = header.lower()
    if lowered.startswith("typedef"):
        return None
    if "extern \"c\"" in lowered:
        return None
    if re.match(r"^(struct|union|enum)\b[^(]*$", header, re.S) and paren_open < 0:
        return None
    # "struct FOO x = { ... }" initialisers are rejected by the '=' check above.

    end_idx = _find_matching_close_brace(text, brace_idx)
    end_line = index.line_of(end_idx)
    storage = ""
    match = STORAGE_RE.search(header)
    if match:
        storage = match.group(1)
    return RawDefinition(
        name=name,
        header=header,
        start_line=start_line,
        name_line=name_line,
        end_line=end_line,
        params_text=params_text,
        storage=storage,
    )


def _header_start(text: str, name_line: int, index: _LineIndex) -> int:
    """Find the first line of the declaration header.

    In this codebase a declaration starts in column 0 and continuations are
    indented, so walk back while the previous line also starts in column 0 and
    is not a preprocessor line, blank line, or the end of another declaration.
    """
    start = name_line
    line = name_line - 1
    while line >= 1:
        content = index.line_text(line)
        stripped = content.strip()
        if not stripped:
            break
        if content[:1] in (" ", "\t"):
            break
        if stripped.endswith((";", "{", "}", ":")):
            break
        if not re.match(r"^[A-Za-z_]", stripped):
            break
        start = line
        line -= 1
    return start


# ---------------------------------------------------------------------------
# tree-sitter pass
# ---------------------------------------------------------------------------

_NO_TS = object()


def _load_tree_sitter():
    """Import tree-sitter lazily so the heuristic pass works without it."""
    try:
        from tree_sitter import Language, Parser  # type: ignore

        import tree_sitter_c  # type: ignore
        import tree_sitter_cpp  # type: ignore
    except Exception:  # pragma: no cover - optional dependency
        return None
    try:
        c_lang = Language(tree_sitter_c.language())
        cpp_lang = Language(tree_sitter_cpp.language())
        return {"c": Parser(c_lang), "cpp": Parser(cpp_lang)}
    except Exception:  # pragma: no cover
        return None


_PARSERS = {}

TS_FUNC_NODES = {"function_definition"}


def get_parsers():
    global _PARSERS
    if not _PARSERS:
        _PARSERS = _load_tree_sitter() or {"missing": True}
    if _PARSERS.get("missing"):
        return None
    return _PARSERS


def ts_available() -> bool:
    return get_parsers() is not None


def _node_text(src: bytes, node) -> str:
    return src[node.start_byte: node.end_byte].decode("utf-8", "replace")


def _ts_name(node, src: bytes) -> tuple[str, str, list[dict]]:
    """Return (name, qualified class path, parameters) for a definition node."""
    name = ""
    params: list[dict] = []
    class_path = ""
    declarator = node.child_by_field_name("declarator")
    if declarator is None:
        return "", "", []
    cursor = declarator
    while cursor is not None:
        if cursor.type in {"function_declarator", "pointer_declarator",
                           "reference_declarator", "array_declarator"}:
            inner = cursor.child_by_field_name("declarator")
            if inner is None:
                break
            cursor = inner
        elif cursor.type in {"identifier", "field_identifier", "qualified_identifier",
                             "destructor_name", "operator_name", "operator_cast"}:
            name = _node_text(src, cursor)
            break
        else:
            break
    # parameters from the function_declarator within the declarator chain
    stack = [declarator]
    while stack:
        cur = stack.pop()
        if cur.type == "function_declarator":
            plist = cur.child_by_field_name("parameters")
            if plist is not None:
                for child in plist.children:
                    if child.type in {"parameter_declaration", "optional_parameter_declaration"}:
                        params.append(
                            {
                                "decl": _node_text(src, child).strip(),
                                "type": "",
                                "name": "",
                            }
                        )
                break
        stack.extend(reversed(cur.children))

    parent = node.parent
    names: list[str] = []
    while parent is not None:
        if parent.type in {"class_specifier", "struct_specifier", "namespace_definition"}:
            ident = parent.child_by_field_name("name")
            if ident is not None:
                names.append(_node_text(src, ident))
        parent = parent.parent
    class_path = "::".join(reversed(names))
    if "::" in name and not class_path:
        # out-of-line definition such as "Widget::Widget" or "ns::Widget::Width"
        parts = name.split("::")
        name = parts[-1]
        class_path = "::".join(parts[:-1])
    elif "::" in name and class_path:
        parts = name.split("::")
        name = parts[-1]
        class_path = "::".join([class_path] + parts[:-1])
    return name, class_path, params


def tree_sitter_pass(text: str, language: str) -> tuple[list[dict], int]:
    """Parse with tree-sitter; return raw definitions and an error-node count."""
    parsers = get_parsers()
    if parsers is None:
        return [], -1
    parser = parsers["cpp" if language == "cpp" else "c"]
    src = text.encode("utf-8", "replace")
    tree = parser.parse(src)
    defs: list[dict] = []
    errors = 0
    stack = [tree.root_node]
    while stack:
        node = stack.pop()
        if node.type == "ERROR" or node.is_missing:
            errors += 1
        if node.type in TS_FUNC_NODES:
            name, class_path, params = _ts_name(node, src)
            if name:
                body = node.child_by_field_name("body")
                defs.append(
                    {
                        "name": name,
                        "class_path": class_path,
                        "params": params,
                        "start_line": node.start_point[0] + 1,
                        "name_line": node.start_point[0] + 1,
                        "end_line": (body.end_point[0] + 1) if body is not None
                        else node.end_point[0] + 1,
                        "source": "tree-sitter",
                    }
                )
        stack.extend(reversed(node.children))
    return defs, errors


# ---------------------------------------------------------------------------
# Signature helpers
# ---------------------------------------------------------------------------


def parse_params(params_text: str, kr: bool = False) -> list[dict]:
    """Split a parameter list into ``{type, name, decl}`` records."""
    text = params_text.strip()
    if not text or text == "void":
        return []
    parts: list[str] = []
    depth = 0
    current = []
    for ch in text:
        if ch in "([":
            depth += 1
        elif ch in ")]":
            depth -= 1
        if ch == "," and depth == 0:
            parts.append("".join(current))
            current = []
        else:
            current.append(ch)
    if current:
        parts.append("".join(current))

    params: list[dict] = []
    for part in parts:
        decl = " ".join(part.split())
        if not decl or decl == "...":
            continue
        if kr:
            name = decl.strip()
            if not IDENT.fullmatch(name):
                params.append({"type": "", "name": "", "decl": decl})
            else:
                params.append({"type": "", "name": name, "decl": decl})
            continue
        identifiers = IDENT.findall(decl)
        name = ""
        ptype = decl
        func_ptr = re.search(r"\(\s*[^()]*?\*\s*([A-Za-z_]\w*)\s*\)", decl)
        if func_ptr:  # function pointer parameter, e.g. "void (FAR PASCAL *pfn)(WORD)"
            name = func_ptr.group(1)
            ptype = decl.replace(func_ptr.group(0), "(*)").strip()
        elif identifiers:
            candidate = identifiers[-1]
            # "int" alone is a type, not a name
            if candidate.lower() not in TYPE_WORDS and len(identifiers) > 1:
                name = candidate
                ptype = decl[: decl.rfind(candidate)].strip()
        params.append({"type": " ".join(ptype.split()), "name": name, "decl": decl})
    return params


def detect_linkage(storage: str, header: str) -> str:
    lowered = header.lower()
    if re.search(r"\bstatic\b", lowered):
        return "internal (static)"
    if re.search(r"\bextern\b", lowered):
        return "external (extern)"
    if "pascal" in lowered or "winapi" in lowered:
        return "external (WINAPI/_pascal)"
    if storage:
        return storage
    return "externally visible by default"
