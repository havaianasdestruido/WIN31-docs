"""Shared helpers: text IO, hashing, slugs, source extraction and MDX escaping.

Every helper here is deterministic: the same input produces the same output on
every run, which is what makes the generated site byte-identical between runs.
"""

from __future__ import annotations

import hashlib
import os
import re
from functools import lru_cache

TEXT_ENCODINGS = ("utf-8", "cp1252", "latin-1")

# ---------------------------------------------------------------------------
# Reading text
# ---------------------------------------------------------------------------


@lru_cache(maxsize=16384)
def read_text(path: str) -> str:
    """Decode a source file.

    The Windows 3.1 tree is mostly CP-1252 with DOS line endings; some files are
    plain ASCII.  We try UTF-8 first, then CP-1252, then fall back to Latin-1
    (which cannot fail) so that no file is ever skipped because of encoding.
    """
    with open(path, "rb") as fh:
        raw = fh.read()
    for enc in TEXT_ENCODINGS:
        try:
            text = raw.decode(enc)
        except UnicodeDecodeError:
            continue
        return text.replace("\r\n", "\n").replace("\r", "\n")
    return raw.decode("latin-1", "replace").replace("\r\n", "\n").replace("\r", "\n")


def read_lines(path: str) -> list[str]:
    """Return the file as a list of lines without line terminators."""
    return read_text(path).split("\n")


def line_range(path: str, start: int, end: int) -> list[str]:
    """Extract lines ``start``..``end`` (1-based, inclusive) from ``path``."""
    lines = read_lines(path)
    start = max(1, start)
    end = min(len(lines), end)
    if end < start:
        return []
    return lines[start - 1:end]


# ---------------------------------------------------------------------------
# Hashing
# ---------------------------------------------------------------------------


def norm_text(text: str) -> str:
    """Normalise text before hashing (line endings, trailing whitespace)."""
    return "\n".join(line.rstrip() for line in text.replace("\r\n", "\n").split("\n"))


def sha1(text: str) -> str:
    return hashlib.sha1(text.encode("utf-8", "replace")).hexdigest()


def source_hash(text: str) -> str:
    """Content hash of a source fragment, stable across whitespace noise."""
    return sha1(norm_text(text))[:16]


def symbol_id(relpath: str, kind: str, qualified_name: str, signature: str) -> str:
    """Stable symbol identifier: qualified name + signature + path hash."""
    return sha1("%s|%s|%s|%s" % (relpath, kind, qualified_name, norm_text(signature)))[:16]


# ---------------------------------------------------------------------------
# Slugs
# ---------------------------------------------------------------------------

_SLUG_STRIP = re.compile(r"[^A-Za-z0-9]+")


def slugify(text: str, max_len: int = 60) -> str:
    """Readable, URL-safe slug fragment."""
    text = text.replace("::", "-").replace("~", "dtor-")
    slug = _SLUG_STRIP.sub("-", text).strip("-").lower()
    if not slug:
        slug = "x"
    if len(slug) > max_len:
        slug = slug[:max_len].rstrip("-")
    return slug


def unique_slug(base: str, ident: str, length: int = 8) -> str:
    """Append a short, stable hash so slugs never collide."""
    return "%s-%s" % (slugify(base), ident[:length].lower())


# ---------------------------------------------------------------------------
# Paths
# ---------------------------------------------------------------------------


def relpath(path: str, root: str) -> str:
    """Repository-relative path with forward slashes."""
    return os.path.relpath(path, root).replace(os.sep, "/")


def posix_join(*parts: str) -> str:
    return "/".join(p.strip("/") for p in parts if p)


# ---------------------------------------------------------------------------
# MDX safety
# ---------------------------------------------------------------------------


def escape_mdx(text: str) -> str:
    """Escape text so MDX compiles outside code fences.

    ``<``, ``>``, ``{`` and ``}`` are MDX syntax; ``&`` must be escaped first so
    that entities are not double-escaped.
    """
    text = text.replace("&", "&amp;")
    text = text.replace("<", "&lt;").replace(">", "&gt;")
    text = text.replace("{", "&#123;").replace("}", "&#125;")
    return text


def escape_table(text: str) -> str:
    """Escape a markdown table cell."""
    return escape_mdx(text).replace("|", "\\|").replace("\n", " ")


def fence_for(code: str) -> str:
    """Return a backtick fence longer than any backtick run inside ``code``."""
    longest = 0
    for match in re.finditer(r"`+", code):
        longest = max(longest, len(match.group(0)))
    return "`" * max(3, longest + 1)


def code_block(code: str, lang: str = "c") -> str:
    """Fence ``code`` safely; never retypes code, only wraps it."""
    fence = fence_for(code)
    body = code if code.endswith("\n") else code + "\n"
    return "%s%s\n%s%s" % (fence, lang or "", body, fence)


def truncate(text: str, limit: int) -> str:
    """Trim to ``limit`` characters on a word boundary."""
    if len(text) <= limit:
        return text
    cut = text[: limit - 1].rsplit(" ", 1)[0]
    return cut.rstrip(",;:.") + "\u2026"


def first_sentence(text: str, limit: int = 240) -> str:
    """First sentence of a comment block, used for page descriptions."""
    flat = " ".join(part.strip() for part in text.split("\n") if part.strip())
    flat = re.sub(r"\s+", " ", flat).strip()
    if not flat:
        return ""
    match = re.search(r"(.+?[.!?])(\s|$)", flat)
    sentence = match.group(1) if match else flat
    return truncate(sentence, limit)


def comment_sentences(text: str) -> str:
    """Collapse a comment block into a single readable paragraph."""
    flat = " ".join(part.strip() for part in text.split("\n") if part.strip())
    return re.sub(r"\s+", " ", flat).strip()


def indent_of(line: str) -> int:
    return len(line) - len(line.lstrip(" \t"))
