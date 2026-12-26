"""Shared helpers: file reading, hashing, slugification, source snippets."""
from __future__ import annotations

import hashlib
import os
import re
from typing import Dict, List, Tuple

_CPMAP = {0x80: "€", 0x82: "‚", 0x83: "ƒ", 0x84: "„", 0x85: "…", 0x86: "†", 0x87: "‡", 0x88: "ˆ", 0x89: "‰",
          0x8A: "Š", 0x8B: "‹", 0x8C: "Œ", 0x8E: "Ž", 0x91: "‘", 0x92: "’", 0x93: "“", 0x94: "”", 0x95: "•",
          0x96: "–", 0x97: "—", 0x98: "˜", 0x99: "™", 0x9A: "š", 0x9B: "›", 0x9C: "œ", 0x9E: "ž", 0x9F: "Ÿ",
          0xA0: " ", 0xA9: "©", 0xAE: "®", 0xB0: "°", 0xB1: "±", 0xB5: "µ", 0xB7: "·", 0xD7: "×", 0xE0: "à", 0xE1: "á",
          0xE2: "â", 0xE3: "ã", 0xE4: "ä", 0xE7: "ç", 0xE8: "è", 0xE9: "é", 0xEA: "ê", 0xED: "í", 0xF1: "ñ",
          0xF3: "ó", 0xF4: "ô", 0xF5: "õ", 0xFA: "ú", 0xFC: "ü"}


def decode_source(data: bytes) -> Tuple[str, str]:
    """Decode a legacy source file. Returns (text, encoding label). Deterministic."""
    # CP/M / DOS end-of-file marker: everything from the first Ctrl-Z is not compiled.
    z = data.find(b"\x1a")
    eof_trunc = z != -1
    body = data[:z] if eof_trunc else data
    nul_trunc = False
    n = body.find(b"\x00")
    if n != -1:
        # Some files on the disk images are padded with NULs or contain a NUL before junk.
        nul_trunc = True
        body = body[:n]
    try:
        text = body.decode("utf-8")
        enc = "utf-8"
    except UnicodeDecodeError:
        text = body.decode("latin-1")
        enc = "cp437/cp1252"
    # normalize newlines
    text = text.replace("\r\n", "\n").replace("\r", "\n")
    # map control characters that are not tab/newline into spaces so that MDX never sees them
    out = []
    for ch in text:
        o = ord(ch)
        if o < 32 and ch not in "\n\t":
            out.append(" ")
        elif o == 0x7F:
            out.append(" ")
        else:
            out.append(ch)
    text = "".join(out)
    labels = [enc]
    if eof_trunc:
        labels.append("truncated-at-0x1A")
    if nul_trunc:
        labels.append("truncated-at-NUL")
    return text, ",".join(labels)


def read_source(path: str) -> Tuple[str, str, str]:
    """Return (text, encoding label, sha1 of the raw bytes)."""
    with open(path, "rb") as fh:
        data = fh.read()
    text, enc = decode_source(data)
    return text, enc, hashlib.sha1(data).hexdigest()


def split_lines(text: str) -> List[str]:
    return text.split("\n")


def slugify(s: str) -> str:
    s = s.lower()
    s = re.sub(r"[^a-z0-9]+", "-", s)
    return s.strip("-") or "x"


def code_fence(text: str) -> str:
    """Return a fence marker longer than any backtick run in text."""
    runs = re.findall(r"`+", text)
    n = max([len(r) for r in runs], default=0)
    return "`" * max(3, n + 1)


def snippet(lines: List[str], first: int, last: int) -> str:
    """Lines first..last (1-based inclusive), exactly as on disk (trailing CR already removed)."""
    return "\n".join(lines[first - 1:last])


def context_snippet(lines: List[str], line: int, before: int = 2, after: int = 3) -> Tuple[int, str]:
    """Return (first_line, text) for a use site: ~5 lines of context centred on `line`."""
    n = len(lines)
    # skip leading blank lines
    first = max(1, line - before)
    last = min(n, line + after)
    while first < line and not lines[first - 1].strip() and line - first > 0:
        first += 1
    # keep 5 lines where possible
    while last - first + 1 < 5 and first > 1 and (line - before) == first:
        first -= 1
    while last - first + 1 < 5 and last < n:
        last += 1
    while last > line and not lines[last - 1].strip():
        last -= 1
    return first, "\n".join(lines[first - 1:last])


def mdx_escape(s: str) -> str:
    """Escape characters that MDX would interpret outside code fences."""
    s = str(s or "")
    s = s.replace("&", "&amp;")
    s = s.replace("<", "&lt;").replace(">", "&gt;")
    s = s.replace("{", "&#123;").replace("}", "&#125;")
    # Source comments can contain Markdown-looking text such as [SI](at least one).
    # Entity-escape brackets so it remains prose rather than becoming a broken link in MDX.
    s = s.replace("[", "&#91;").replace("]", "&#93;")
    return s


def html_escape(s: str) -> str:
    return s.replace("&", "&amp;").replace("<", "&lt;").replace(">", "&gt;").replace("{", "&#123;").replace("}", "&#125;")


def yaml_str(s: str) -> str:
    import json
    return json.dumps(s, ensure_ascii=False)
