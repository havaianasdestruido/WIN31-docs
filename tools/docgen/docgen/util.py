"""Shared helpers: source reading, hashing, slugs, MDX/text escaping."""
from __future__ import annotations

import hashlib
import re

# Historic 16-bit sources are cp1252/latin-1 (and not valid UTF-8). latin-1
# decodes every byte, so line numbers and byte slices stay exact; output is
# re-encoded as UTF-8 when pages are written.
ENCODING = "latin-1"


def read_source(path) -> str:
    with open(path, "rb") as fh:
        return fh.read().decode(ENCODING)


def read_lines(path) -> list[str]:
    return read_source(path).splitlines()


def sha256_text(text: str) -> str:
    return hashlib.sha256(text.encode(ENCODING)).hexdigest()


def short_hash(text: str, length: int = 8) -> str:
    return hashlib.sha1(text.encode(ENCODING)).hexdigest()[:length]


def slugify(name: str) -> str:
    slug = re.sub(r"[^0-9A-Za-z]+", "-", name.strip().lower()).strip("-")
    slug = re.sub(r"-{2,}", "-", slug)
    return slug or "unnamed"


def fence_for(code: str) -> str:
    """Backtick fence strictly longer than any backtick run inside code."""
    runs = re.findall(r"`+", code)
    longest = max((len(r) for r in runs), default=0)
    return "`" * max(3, longest + 1)


def escape_mdx_text(text: str) -> str:
    """Escape MDX-significant characters in prose (never applied inside fences)."""
    text = text.replace("\\", "\\\\")
    for ch in ("<", ">", "{", "}"):
        text = text.replace(ch, "\\" + ch)
    # A leading '#' or '-' etc. only matters at line start; generated prose is
    # controlled, and comment excerpts are single-paragraph flattened text.
    return text


def clean_comment(raw: str) -> str:
    """Turn a raw C/ASM comment block into flattened prose."""
    lines = []
    for line in raw.splitlines():
        line = line.strip()
        line = re.sub(r"^(/\*+|\*\*/|\*|//|;)\s?", "", line).strip()
        if line and set(line) != {"/"} and set(line) != {"*"}:
            lines.append(line)
    text = " ".join(lines)
    return re.sub(r"\s{2,}", " ", text).strip()


def first_sentence(text: str, limit: int = 220) -> str:
    text = " ".join(text.split())
    if not text:
        return ""
    m = re.search(r"[.!?](\s|$)", text)
    sentence = text[: m.start() + 1] if m else text
    if len(sentence) > limit:
        cut = sentence[:limit].rsplit(" ", 1)[0].rstrip(" ,;:")
        sentence = cut + "…"
    return sentence


_SECRET_RE = re.compile(
    r"(?i)\b(password|passwd|pwd|secret|api[_-]?key|access[_-]?token)\b\s*[:=]\s*\S+"
)


def redact_secrets(text: str) -> str:
    return _SECRET_RE.sub(lambda m: m.group(1) + "=[REDACTED]", text)


def count_secret_mentions(text: str) -> int:
    return len(_SECRET_RE.findall(text))


def truncate_words(text: str, limit: int) -> str:
    text = " ".join(text.split())
    if len(text) <= limit:
        return text
    cut = text[:limit].rsplit(" ", 1)[0]
    return cut.rstrip(" ,;:—-")


def line_comment_prefix(language: str) -> str:
    if language.startswith("Assembly"):
        return ";"
    return "//"
