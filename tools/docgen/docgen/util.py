"""Small, dependency-free helpers shared by every pipeline stage."""
from __future__ import annotations

import hashlib
import os
import re
from pathlib import Path

# DOS-era sources are not UTF-8.  latin-1 is a byte-for-byte lossless codec,
# which keeps reading deterministic and never raises on stray high bytes.
SOURCE_ENCODING = "latin-1"


def read_source(path: str | Path) -> str:
    """Read a source file losslessly (DOS code pages preserved)."""
    with open(path, "rb") as fh:
        return fh.read().decode(SOURCE_ENCODING)


def read_bytes(path: str | Path) -> bytes:
    with open(path, "rb") as fh:
        return fh.read()


def sha1_hex(data: str | bytes) -> str:
    if isinstance(data, str):
        data = data.encode(SOURCE_ENCODING, "replace")
    return hashlib.sha1(data).hexdigest()


def short_hash(data: str | bytes, n: int = 12) -> str:
    return sha1_hex(data)[:n]


def source_hash(text: str) -> str:
    """Hash of a symbol's exact source text (used for description staleness)."""
    return short_hash(text, 16)


def slugify(value: str, max_len: int = 48) -> str:
    value = value.strip().lower()
    value = value.replace("::", "-")
    value = re.sub(r"[^a-z0-9]+", "-", value)
    value = re.sub(r"-{2,}", "-", value).strip("-")
    if len(value) > max_len:
        value = value[:max_len].rstrip("-")
    return value or "item"


def posix(path: str | Path) -> str:
    """Normalised repository-relative POSIX path."""
    p = str(path).replace(os.sep, "/")
    return p[2:] if p.startswith("./") else p


def relpath(path: str | Path, root: str | Path) -> str:
    return posix(os.path.relpath(str(path), str(root)))


def clamp_text(text: str, low: int, high: int) -> str:
    """Trim `text` to a sentence-ish window inside [low, high] characters."""
    text = re.sub(r"\s+", " ", text).strip()
    if len(text) < low:
        return text
    if len(text) <= high:
        return text
    window = text[: high + 1]
    cut = max(window.rfind(". "), window.rfind("; "), window.rfind(", "))
    if cut >= low:
        return window[: cut + 1].strip()
    return window[:high].rsplit(" ", 1)[0].strip()


def one_line(text: str, limit: int = 0) -> str:
    flat = re.sub(r"\s+", " ", str(text)).strip()
    if limit and len(flat) > limit:
        flat = flat[: limit - 1].rstrip() + "\u2026"
    return flat


# --------------------------------------------------------------------------
# MDX safety
# --------------------------------------------------------------------------

_MDX_ENTITY = {
    "\\": "&#92;",
    "<": "&lt;",
    ">": "&gt;",
    "{": "&#123;",
    "}": "&#125;",
}


def mdx_escape(text: str) -> str:
    """Escape characters that MDX would otherwise interpret as JSX/JS syntax."""
    if not text:
        return ""
    return "".join(_MDX_ENTITY.get(ch, ch) for ch in str(text))


def mdx_escape_attr(text: str) -> str:
    """Escape for use inside a double-quoted JSX/HTML attribute value."""
    out = mdx_escape(text)
    return out.replace('"', "&quot;")


def code_fence(code: str, lang: str = "c") -> str:
    """Build a fence that is longer than any backtick run inside `code`."""
    longest = 0
    run = 0
    for ch in code:
        if ch == "`":
            run += 1
            longest = max(longest, run)
        else:
            run = 0
    fence = "`" * max(3, longest + 1)
    body = code if code.endswith("\n") else code + "\n"
    return f"{fence}{lang}\n{body}{fence}\n"


def js_string_literal(text: str) -> str:
    """A single-quoted JS string literal, safe to inline in a JSX expression."""
    out = (
        str(text)
        .replace("\\", "\\\\")
        .replace("'", "\\'")
        .replace('"', '\\"')
        .replace("\n", "\\n")
        .replace("\r", "\\r")
        .replace("\u2028", " ").replace("\u2029", " ")
    )
    return "'" + out + "'"


def indented(code: str, prefix: str = "    ") -> str:
    return "\n".join(prefix + line if line.strip() else line for line in code.splitlines())


def plural(n: int, singular: str, plural_form: str | None = None) -> str:
    return f"{n} {singular if n == 1 else (plural_form or singular + 's')}"


def natural_key(value: str):
    """Sort key that keeps `foo2` before `foo10` and is fully deterministic."""
    return [(0, int(p), "") if p.isdigit() else (1, 0, p.lower()) for p in re.split(r"(\d+)", value)]
