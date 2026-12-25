"""Helpers for pulling the comment blocks and module headers out of DOS sources."""
from __future__ import annotations

import re

_MASM_ROUTINE_LINE = re.compile(r"^[;!\s]*([A-Za-z_][\w:]*)\s+(?:API|NEAR|FAR|PASCAL|WINAPI|\w+)?\s*\(")
_C_ROUTINE_LINE = re.compile(r"^\s*(?:[A-Za-z_][\w\s\*]*\s)?([A-Za-z_]\w*)\s*\([^;]*\)\s*;?\s*$")


def strip_comment_markers(line: str) -> str:
    s = line.strip()
    while s[:1] in (";", "*", "/", "\\") and s:
        if s.startswith("/*") or s.startswith("//") or s.startswith("*/"):
            s = s[2:].strip()
        elif s[:1] in (";", "*", "\\"):
            s = s[1:].strip()
        else:
            break
    return s.rstrip("*/").strip() if s.endswith("*/") else s


_DECORATIVE = set("-=*_/\\|+~# \t")

_COMMENT_START_C = ("//", "/*", "*", "*/")
_COMMENT_START_ASM = (";",)


def _is_comment_line(stripped: str, style: str) -> bool:
    if style == "asm":
        return stripped.startswith(";")
    return stripped.startswith(_COMMENT_START_C) or stripped.endswith("*/")


def _is_decorative(text: str) -> bool:
    body = text.strip()
    if not body:
        return True
    return all(ch in _DECORATIVE for ch in body)


def leading_comment(lines: list[str], start_row: int, max_lines: int = 40,
                    style: str = "c") -> str:
    """Comment block directly above `start_row` (0-based).

    Only contiguous comment lines are collected: the scan stops at the first
    line that is not a comment, so code above a procedure can never leak into
    its documentation.
    """
    i = start_row - 1
    collected: list[str] = []
    while i >= 0 and len(collected) < max_lines:
        s = lines[i].strip()
        if not s:
            if collected:
                break
            i -= 1
            continue
        if not _is_comment_line(s, style):
            break
        collected.append(s)
        i -= 1
    if not collected:
        return ""
    collected = _drop_leading_prototype(list(reversed(collected)))
    cleaned: list[str] = []
    for raw in collected:
        text = strip_comment_markers(raw)
        if _is_decorative(text):
            continue
        if _BANNER_RE.search(text) and len(re.sub(r"[^A-Za-z]", "", text)) <= 24:
            continue
        cleaned.append(text)
    return "\n".join(cleaned).strip()


_BANNER_RE = re.compile(r"[-=*_#~]{4,}")
_FIELD_LABELS = (
    ("error returns", "error_returns"), ("error return", "error_returns"),
    ("registers preserved", "registers_preserved"), ("register preserved", "registers_preserved"),
    ("registers destroyed", "registers_destroyed"), ("register destroyed", "registers_destroyed"),
    ("arguments", "arguments"), ("argument", "arguments"), ("parameters", "arguments"),
    ("returns", "returns"), ("return", "returns"), ("side effects", "side_effects"),
    ("side effect", "side_effects"), ("calls", "calls"), ("call", "calls"),
    ("effects", "side_effects"), ("warnings", "warning"), ("warning", "warning"),
    ("linkage", "linkage"),
    ("entry", "linkage"), ("exit", "linkage"), ("history", "history"),
    ("notes", "notes"), ("note", "notes"), ("bugs", "notes"),
)


_DECL_LINE_RE = re.compile(r"^[A-Za-z_][\w\s\*\[\]]*\(")


def _drop_leading_prototype(lines: list[str]) -> list[str]:
    """Remove a K&R/C prototype preamble from the top of a comment block."""
    if not lines:
        return lines
    while lines:
        text = strip_comment_markers(lines[0])
        if _is_decorative(text) or _BANNER_RE.search(lines[0]):
            lines = lines[1:]
            continue
        break
    if not lines:
        return []
    head: list[str] = []
    idx = 0
    for i, raw in enumerate(lines):
        text = strip_comment_markers(raw)
        if not text:
            idx = i + 1
            break
        head.append(text)
    else:
        idx = len(lines)
    if not head or not _DECL_LINE_RE.match(head[0]):
        return lines
    joined = " ".join(head)
    if "(" not in joined:
        return lines
    if not re.search(r"(\);|\}|;)\s*$", joined):
        return lines
    return lines[idx:]


def asm_header_block(lines: list[str], start_row: int, limit: int = 120) -> list[str]:
    """The `Begin*Proc*Header ... End*Proc*Header` comment block above a proc.

    Falls back to the contiguous `;` comments when the banner is absent.
    """
    end = -1
    for i in range(start_row - 1, max(-1, start_row - limit), -1):
        s = lines[i].strip()
        if not s.startswith(";"):
            if s:
                break
            continue
        if "end*proc*header" in s.lower() or "end*module*header" in s.lower():
            end = i
            break
    if end < 0:
        text = leading_comment(lines, start_row, style="asm")
        return [text] if text else []
    begin = -1
    for i in range(end - 1, max(-1, end - limit), -1):
        s = lines[i].strip()
        if not s.startswith(";"):
            if s:
                begin = i + 1
                break
            continue
        if "begin*proc*header" in s.lower():
            begin = i
            break
    if begin < 0:
        begin = max(0, end - limit)
    return [strip_comment_markers(l) for l in lines[begin + 1:end]]


def clean_block(raw_lines: list[str]) -> str:
    """Drop banners and a leading C prototype from a comment block."""
    kept: list[str] = []
    for raw in raw_lines:
        if _BANNER_RE.search(raw) and len(re.sub(r"[^A-Za-z]", "", raw)) <= 24:
            continue
        kept.append(raw.rstrip())
    # a leading C prototype / body sketch is not prose
    i = 0
    chunk: list[str] = []
    while i < len(kept):
        line = kept[i]
        if not line.strip():
            i += 1
            continue
        chunk.append(line)
        i += 1
        if len(chunk) >= 12:
            break
        joined = " ".join(chunk)
        if line.strip().endswith(("}", ");")) and "(" in joined:
            break
    while kept and kept[0].strip() in ("}", "{", "};"):
        kept.pop(0)
    if chunk and "(" in " ".join(chunk) and not re.search(r"[a-z]{4,}\s+[a-z]{3,}\s+[a-z]{3,}", " ".join(chunk)):
        while i < len(kept) and not kept[i].strip():
            i += 1
        rest = kept[i:]
        if rest:
            kept = rest
    while kept and kept[0].strip() in ("}", "{", "};", ");", ")", "*"):
        kept.pop(0)
    return "\n".join(l for l in kept).strip()


def parse_comment_fields(text: str) -> dict[str, str]:
    """Split a DOS-style comment block into `Arguments:`/`Returns:` fields."""
    fields: dict[str, str] = {"description": ""}
    current = "description"
    for raw in (text or "").splitlines():
        line = re.sub(r"[ \t]+", " ", raw.strip())
        low = line.lower().lstrip(";* ").rstrip()
        matched = None
        for label, key in _FIELD_LABELS:
            if low.startswith(label) and re.match(rf"^{label}\s*:", low):
                matched = key
                original = line.lstrip(";* ").rstrip()
                rest = re.sub(rf"^{label}\s*:", "", original, flags=re.I).strip()
                break
        if matched:
            current = matched
            fields[current] = (fields.get(current, "") + " " + rest).strip()
            continue
        if not line:
            continue
        fields[current] = (fields.get(current, "") + "\n" + line).strip()
    return {k: v.strip() for k, v in fields.items() if v.strip()}


def is_prototype_note(text: str) -> bool:
    """True when a header `Routines:` line is just a prototype, not prose."""
    if "(" not in text or ")" not in text:
        return False
    tail = text.rstrip()
    return tail.endswith(";") or tail.endswith(")") or text.startswith(("BOOL", "int", "void",
                                                                       "short", "long", "WORD",
                                                                       "DWORD", "HRGN", "HDC",
                                                                       "LONG", "UINT", "LPSTR"))


def module_header(lines: list[str], limit: int = 120) -> dict[str, str]:
    """Parse a DOS `Module Name:` / `Routines:` header into {routine: note}."""
    notes: dict[str, str] = {}
    module_title = ""
    in_routines = False
    current = ""
    for raw in lines[:limit]:
        stripped = raw.strip()
        text = strip_comment_markers(raw)
        low = text.lower()
        if "module name" in low and ":" in text:
            module_title = text.split(":", 1)[1].strip()
            continue
        if low.startswith("routines") or low.startswith("contents") or low.startswith("functions"):
            if "(" in low:
                continue
            in_routines = True
            continue
        if in_routines:
            if not text:
                if current and notes.get(current):
                    continue
                continue
            if re.match(r"^(created|author|history|notes?|copyright|description|environment|revision)\b", low):
                break
            m = _C_ROUTINE_LINE.match(text) or _MASM_ROUTINE_LINE.match(text)
            if m:
                current = m.group(1)
                notes[current] = text
            elif current:
                notes[current] = (notes[current] + " " + text).strip()
    out = {k: v for k, v in notes.items() if v}
    if module_title:
        out["__module__"] = module_title
    return out
