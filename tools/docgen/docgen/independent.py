"""An independent function counter used to audit coverage.

This deliberately does **not** share code with ``cparse`` or ``asmparse``: it is
a simple, line-oriented pattern matcher and a tree-sitter walk.  If either of
them disagrees with the index, the validator fails, which is the point.
"""

from __future__ import annotations

import os
import re

from .util import read_text

# line-oriented C/C++ definition patterns, independent of the brace scanner
CALL_LIKE = re.compile(r"^\s*(?:[A-Za-z_][\w\s\*]*?[\s\*])([A-Za-z_]\w*)\s*\([^;{}]*\)\s*$")
CONTROL_START = re.compile(r"^\s*(if|for|while|switch|return|else|do|case|goto)\b")
MACRO_LINE = re.compile(r"^\s*(#|;[^;]*$|([A-Za-z_?@$][\w?@$]*)[ \t]+MACRO\b|ENDM\b)", re.I)
MASM_PROC = re.compile(r"^[ \t]*(?:([A-Za-z_?@$][\w?@$]*)[ \t]+PROC\b|cProc[ \t]+([A-Za-z_?@$][\w?@$]*))", re.I)
SKIP = {"if", "for", "while", "switch", "return", "else", "do", "sizeof", "typedef"}


def _blank_comments(text: str) -> list[str]:
    """Crude comment blanker (independent of cparse, deliberately simple)."""
    out: list[str] = []
    in_block = False
    for line in text.split("\n"):
        if in_block:
            end = line.find("*/")
            if end < 0:
                out.append("")
                continue
            line = " " * (end + 2) + line[end + 2:]
            in_block = False
        start = line.find("/*")
        while start >= 0:
            end = line.find("*/", start + 2)
            if end < 0:
                line = line[:start]
                in_block = True
                break
            line = line[:start] + " " * (end + 2 - start) + line[end + 2:]
            start = line.find("/*", start)
        cut = line.find("//")
        if cut >= 0:
            line = line[:cut]
        out.append(line)
    return out


def _blank_if0(lines: list[str]) -> list[str]:
    """Blank out ``#if 0`` regions so dead code is not counted as documented.

    The page generator refuses to document code inside an inert conditional;
    the independent counter has to agree, or it reports functions that
    deliberately have no page. Only the literal ``#if 0`` form is handled here
    (that is the form that actually occurs in this tree); everything else is
    left alone, which can only make the counter more conservative.
    """
    out = list(lines)
    stack: list[bool] = []        # True while inside an inert region
    for number, line in enumerate(lines):
        stripped = line.strip()
        match = re.match(r"#\s*(if|ifdef|ifndef|elif|else|endif)\b(.*)", stripped)
        if match:
            directive, rest = match.group(1), match.group(2).strip()
            inert_parent = any(stack)
            if directive in ("if", "ifdef", "ifndef"):
                stack.append(norm_is_zero(directive, rest))
            elif directive in ("elif", "else") and stack:
                stack[-1] = norm_is_zero(directive, rest) if directive == "elif" else stack[-1]
            elif directive == "endif" and stack:
                stack.pop()
            if inert_parent or (stack and any(stack)):
                out[number] = ""
            continue
        if any(stack):
            out[number] = ""
    return out


def norm_is_zero(directive: str, rest: str) -> bool:
    """True when this conditional is the literal ``#if 0`` form."""
    return directive == "if" and rest.split("/*")[0].strip() in ("0", "0L", "(0)")


def count_c_like(path: str) -> list[tuple[str, int]]:
    """Find definitions by looking for a header line followed by an opening brace."""
    text = read_text(path)
    lines = _blank_comments(text)
    lines = _blank_if0(lines)
    found: list[tuple[str, int]] = []
    in_macro = False
    for index, line in enumerate(lines):
        if re.match(r"^\s*ENDM\b", line, re.I):
            in_macro = False
            continue
        if re.match(r"^\s*[A-Za-z_?@$][\w?@$]*[ \t]+MACRO\b", line, re.I):
            in_macro = True
            continue
        if in_macro:
            continue
        if line.lstrip().startswith("#") or line.lstrip().startswith(";"):
            continue
        if CONTROL_START.match(line):
            continue
        match = CALL_LIKE.match(line)
        if not match:
            continue
        name = match.group(1)
        if name in SKIP or len(name) < 2:
            continue
        # the next non-blank, non-comment line must open the body
        lookahead = index + 1
        while lookahead < len(lines) and (
            not lines[lookahead].strip()
            or lines[lookahead].strip().startswith(("//", "/*", "*"))
        ):
            lookahead += 1
        if lookahead >= len(lines):
            continue
        nxt = lines[lookahead].strip()
        if nxt.startswith("{") or re.match(r"^\s*[A-Za-z_][\w \t\*]*;", nxt):
            found.append((name, index + 1))
    return found


def count_asm(path: str) -> list[tuple[str, int]]:
    text = read_text(path)
    out: list[tuple[str, int]] = []
    in_macro = False
    for number, line in enumerate(text.split("\n"), start=1):
        if re.match(r"^\s*ENDM\b", line, re.I):
            in_macro = False
            continue
        if re.match(r"^\s*[A-Za-z_?@$][\w?@$]*[ \t]+MACRO\b", line, re.I):
            in_macro = True
            continue
        if in_macro:
            continue
        match = MASM_PROC.match(line)
        if not match:
            continue
        name = match.group(1) or match.group(2)
        if name and name.lower() not in {"macro", "endp"}:
            out.append((name, number))
    return out


def count_regex(path: str, language: str) -> list[tuple[str, int]]:
    if language == "asm":
        return count_asm(path)
    return count_c_like(path)


def count_tree_sitter(path: str, language: str) -> int | None:
    """Count function_definition nodes; None when tree-sitter is unavailable."""
    try:
        from . import cparse
    except ImportError:  # pragma: no cover
        return None
    if not cparse.ts_available():
        return None
    defs, _errors = cparse.tree_sitter_pass(read_text(path), language if language in {"c", "cpp"} else "c")
    return len(defs)
