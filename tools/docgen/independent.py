"""Independent, deliberately conservative function-count fallback.

This module does not import the main C or assembly parsers. It uses bounded
regular expressions over a separately masked source stream and only reports
high-confidence definitions. Native tree-sitter/ctags are used when available;
otherwise this fallback is reported as the independent counter. Optional native
packages are detected for reporting only; they are not used to claim independent
coverage.
"""
from __future__ import annotations

import ast
import re
import shutil
import subprocess
from collections import Counter
from pathlib import Path


_CONTROL = {
    "if", "for", "while", "switch", "return", "sizeof", "do", "else",
    "case", "goto", "defined", "asm", "__asm__",
}
_TYPE = {
    "void", "char", "short", "int", "long", "float", "double", "signed",
    "unsigned", "const", "volatile", "static", "extern", "inline", "struct",
    "union", "enum", "class", "namespace", "register", "far", "near",
    "pascal", "cdecl", "stdcall", "callback", "public", "private",
}
# The fallback is intentionally conservative: parameter lists do not contain
# nested parentheses. Annotation macros such as CALLBACK(VOID) are accepted as
# prefixes, while the actual declarator name remains the candidate name.
_IDENT = r"[A-Za-z_]\w*"
_ANNOTATION = rf"(?:{_IDENT}[ \t]*\([^;{{}}()]*\)[ \t\n]+)"
_PREFIX = rf"[ \t]*(?:(?:{_IDENT}[ \t\n\*]+)|{_ANNOTATION}){{0,12}}"
_MODERN = re.compile(
    rf"(?m)^{_PREFIX}(?P<name>{_IDENT})[ \t\n]*\((?P<params>[^;{{}}()]{{0,1800}})\)[ \t\n]*\{{")
_KR = re.compile(
    rf"(?m)^{_PREFIX}(?P<name>{_IDENT})[ \t\n]*\((?P<params>[^;{{}}()]{{0,1200}})\)[ \t\n]*\n"
    rf"(?P<decls>(?:[ \t]*[A-Za-z_][^;\n]*;[ \t]*(?:\n|$)){{1,25}})[ \t\n]*\{{")


def _mask(text: str) -> str:
    """Independent comment/literal masker (not the main parser's masker)."""
    out = list(text)
    i = 0
    while i < len(out):
        if text.startswith("//", i):
            j = text.find("\n", i)
            j = len(out) if j < 0 else j
            for k in range(i, j):
                out[k] = " "
            i = j
        elif text.startswith("/*", i):
            j = text.find("*/", i + 2)
            j = len(out) if j < 0 else j + 2
            for k in range(i, j):
                if out[k] not in "\r\n":
                    out[k] = " "
            i = j
        elif text[i] in "\"'":
            quote = text[i]
            start = i
            i += 1
            while i < len(out):
                if text[i] == "\\" and i + 1 < len(out):
                    i += 2
                    continue
                if text[i] == quote:
                    i += 1
                    break
                i += 1
            for k in range(start, i):
                if out[k] not in "\r\n":
                    out[k] = " "
        else:
            i += 1
    return "".join(out)


def _constant_expression(expression: str) -> bool | None:
    """Evaluate numeric-only preprocessor expressions without executing names."""
    expression = re.sub(r"\\\r?\n", " ", expression)
    expression = re.sub(r"\\[ \t]*$", "", expression)
    expression = re.sub(r"\b(0[xX][0-9a-fA-F]+|[0-9]+)[uUlL]+\b", r"\1", expression)
    expression = re.sub(r"!(?!=)", " not ", expression)
    expression = expression.replace("&&", " and ").replace("||", " or ")
    try:
        tree = ast.parse(expression.strip(), mode="eval")
    except (SyntaxError, ValueError):
        return None
    allowed = (ast.Expression, ast.Constant, ast.UnaryOp, ast.BinOp, ast.BoolOp,
               ast.Compare, ast.operator, ast.unaryop, ast.boolop, ast.cmpop)
    if any(not isinstance(node, allowed) for node in ast.walk(tree)):
        return None
    if any(isinstance(node, ast.Constant) and not isinstance(node.value, (int, bool))
           for node in ast.walk(tree)):
        return None
    try:
        value = eval(compile(tree, "<preprocessor>", "eval"), {"__builtins__": {}}, {})
    except (ValueError, TypeError, ZeroDivisionError, OverflowError, SyntaxError):
        return None
    return bool(value) if isinstance(value, (int, bool)) else None


def _is_zero_expression(expression: str) -> bool:
    return _constant_expression(expression) is False


def _is_nonzero_expression(expression: str) -> bool:
    return _constant_expression(expression) is True


def _mask_literal_zero(text: str) -> str:
    """Apply the same active-source policy without importing the main parser."""
    out = list(text)
    physical: list[tuple[int, int, str]] = []
    start = 0
    while start < len(text):
        end = text.find("\n", start)
        end = len(text) if end < 0 else end
        physical.append((start, end, text[start:end].rstrip("\r")))
        start = end + 1 if end < len(text) else len(text)
    stack: list[dict] = []
    disabled = False
    index = 0
    while index < len(physical):
        line_start, line_end, line = physical[index]
        if re.match(r"\s*#\s*\w+", line):
            last = index
            parts = [line]
            while parts[-1].rstrip().endswith("\\") and last + 1 < len(physical):
                last += 1
                parts.append(physical[last][2])
            logical = "\n".join(parts)
            match = re.match(r"\s*#\s*(\w+)(.*)$", logical, re.DOTALL)
            if match:
                directive, expression = match.group(1).lower(), match.group(2).strip()
                if directive in ("if", "ifdef", "ifndef"):
                    zero = directive == "if" and _is_zero_expression(expression)
                    nonzero = directive == "if" and _is_nonzero_expression(expression)
                    frame = {"parent": disabled, "branch_taken": nonzero,
                             "disabled": disabled or zero}
                    stack.append(frame)
                    disabled = frame["disabled"]
                elif directive in ("elif", "else") and stack:
                    frame = stack[-1]
                    if directive == "else":
                        frame["disabled"] = frame["parent"] or frame["branch_taken"]
                    elif not frame["parent"]:
                        zero = _is_zero_expression(expression)
                        nonzero = _is_nonzero_expression(expression)
                        frame["disabled"] = frame["branch_taken"] or zero
                        frame["branch_taken"] = frame["branch_taken"] or nonzero
                    else:
                        frame["disabled"] = True
                    disabled = frame["disabled"]
                elif directive == "endif" and stack:
                    stack.pop()
                    disabled = stack[-1]["disabled"] if stack else False
            index = last + 1
            continue
        if disabled:
            for k in range(line_start, line_end):
                if out[k] not in "\r\n":
                    out[k] = " "
        index += 1
    return "".join(out)


def _mask_directives(text: str) -> str:
    lines = text.splitlines(keepends=True)
    out: list[str] = []
    continuation = False
    for line in lines:
        stripped = line.lstrip(" \t")
        if continuation or stripped.startswith("#"):
            out.append("".join(c if c in "\r\n" else " " for c in line))
            continuation = line.rstrip("\r\n").rstrip().endswith("\\")
        else:
            out.append(line)
            continuation = False
    return "".join(out)


def _depths(text: str) -> list[int]:
    result: list[int] = []
    depth = 0
    for char in text:
        result.append(depth)
        if char == "{":
            depth += 1
        elif char == "}":
            depth = max(0, depth - 1)
    return result


def _c_candidates(path: Path, rel: str, text: str) -> list[dict]:
    code = _mask_directives(_mask_literal_zero(_mask(text)))
    depths = _depths(code)
    found: list[dict] = []
    for pattern in (_MODERN, _KR):
        for match in pattern.finditer(code):
            name = match.group("name")
            if name in _CONTROL or name in _TYPE:
                continue
            name_pos = match.start("name")
            if name_pos >= len(depths) or depths[name_pos] != 0:
                continue
            line = code.count("\n", 0, name_pos) + 1
            found.append({"file": rel, "name": name, "line": line,
                          "language": "C", "counter": "independent-regex"})
    # De-duplicate modern/K&R matches at the same declarator.
    unique: dict[tuple, dict] = {}
    for item in found:
        unique.setdefault((item["file"], item["name"], item["line"]), item)
    return list(unique.values())


def _asm_candidates(rel: str, text: str) -> list[dict]:
    lines = text.splitlines()
    macro_depth = 0
    found: list[dict] = []
    for i, line in enumerate(lines, 1):
        code = line.split(";", 1)[0].strip()
        if re.match(r"^\w+\s+macro\b", code, re.IGNORECASE):
            macro_depth += 1
            continue
        if re.match(r"^endm\b", code, re.IGNORECASE):
            macro_depth = max(0, macro_depth - 1)
            continue
        if macro_depth:
            continue
        match = re.match(r"^([A-Za-z_@][\w@]*)\s+(?:proc|cProc)\b", code, re.IGNORECASE)
        if match:
            found.append({"file": rel, "name": match.group(1), "line": i,
                          "language": "Assembly", "counter": "independent-regex"})
    return found


def _python_tree_sitter_available() -> bool:
    try:
        import tree_sitter  # noqa: F401
        import tree_sitter_c  # noqa: F401
        import tree_sitter_cpp  # noqa: F401
    except ImportError:
        return False
    return True


def independent_functions(root: Path, entries) -> tuple[list[dict], dict]:
    tools = {
        "tree_sitter": bool(shutil.which("tree-sitter")),
        "python_tree_sitter": _python_tree_sitter_available(),
        "ctags": bool(shutil.which("ctags") or shutil.which("universal-ctags")),
        "counter": "independent-regex-fallback",
    }
    result: list[dict] = []
    for entry in entries:
        try:
            text = entry.abs_path.read_text(encoding="utf-8", errors="replace")
        except Exception:
            continue
        if entry.language.value in ("C", "C++"):
            result.extend(_c_candidates(entry.abs_path, entry.rel_path, text))
        elif entry.language.value in ("Assembly", "Assembly include"):
            result.extend(_asm_candidates(entry.rel_path, text))
    return result, tools


def coverage_differences(candidates: list[dict], symbols: list[dict]) -> list[str]:
    """Return independent definitions without a corresponding indexed page."""
    expected = Counter((s["file"], s["name"].split("::")[-1].lstrip("~"))
                       for s in symbols if s.get("is_definition"))
    actual = Counter((c["file"], c["name"].lstrip("~")) for c in candidates)
    differences: list[str] = []
    for key, count in sorted(actual.items()):
        missing = count - expected.get(key, 0)
        if missing > 0:
            differences.append(f"{key[0]}: {key[1]} ({missing} independent definition(s) without a page)")
    return differences
