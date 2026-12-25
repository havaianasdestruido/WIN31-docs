"""Deterministic, dependency-free C/C++ declaration scanner.

The scanner intentionally favours source fidelity over a full C grammar. It
lexes comments, literals and preprocessor directives, tracks brace scopes, and
recognises declarators only where a declaration can legally occur.  This is
important for old K&R sources: calls inside a function must never be mistaken
for prototypes, and K&R parameter declarations belong to the definition.

The output contains raw source slices and offsets are converted back to line
numbers, so generated pages never contain retyped source.
"""
from __future__ import annotations

import ast
import re
from dataclasses import dataclass

try:  # Package imports and the small direct-script test harness are both supported.
    from .common import Language, Parameter, Symbol, SymbolKind, short_hash, stable_symbol_id
except ImportError:  # pragma: no cover - used by direct parser tests
    from common import Language, Parameter, Symbol, SymbolKind, short_hash, stable_symbol_id


_CONTROL_KEYWORDS = {
    "if", "for", "while", "switch", "do", "else", "return", "goto",
    "catch", "try", "throw", "sizeof", "typeof", "_Alignof", "alignof",
    "case", "default", "break", "continue", "defined", "asm", "__asm__",
}
_TYPE_WORDS = {
    "void", "char", "short", "int", "long", "float", "double", "signed",
    "unsigned", "bool", "_Bool", "wchar_t", "struct", "union", "enum",
    "class", "namespace", "const", "volatile", "restrict", "static",
    "inline", "extern", "virtual", "typedef", "register", "auto", "mutable",
    "constexpr", "explicit", "friend", "typename", "template", "public",
    "private", "protected", "using", "near", "far", "pascal", "cdecl",
    "stdcall", "callable", "callback", "__near", "__far", "__pascal",
    "__cdecl", "__stdcall", "__loadds", "_loadds", "__export", "_export",
}
_STORAGE = {"static", "inline", "__inline", "__inline__", "extern", "virtual",
            "constexpr", "explicit", "register", "auto", "mutable", "__forceinline"}


@dataclass
class Token:
    value: str
    kind: str
    line: int
    col: int
    start: int
    end: int
    cond: tuple = ()


def _advance(text: str, start: int, end: int, line: int, col: int):
    """Advance line/column while consuming [start, end)."""
    segment = text[start:end]
    count = segment.count("\n")
    if count:
        line += count
        col = len(segment.rsplit("\n", 1)[-1])
    else:
        col += len(segment)
    return line, col


def _character_literal_end(text: str, start: int) -> int | None:
    """Return the end of a plausible same-line character literal.

    Invalid legacy source sometimes contains prose such as ``won't``. Treating
    that apostrophe as the start of a literal would hide every later declaration,
    so an apostrophe without a nearby closing quote is left as ordinary text.
    """
    if start >= len(text) or text[start] != "'":
        return None
    line_end = text.find("\n", start)
    if line_end < 0:
        line_end = len(text)
    i = start + 1
    if i >= line_end:
        return None
    if text[i] == "\\":
        i += 1
        if i >= line_end:
            return None
        if text[i] == "x":
            i += 1
            while i < line_end and i < start + 8 and text[i] in "0123456789abcdefABCDEF":
                i += 1
        elif text[i] in "01234567":
            for _ in range(3):
                if i < line_end and text[i] in "01234567":
                    i += 1
                else:
                    break
        else:
            i += 1
    else:
        i += 1
    close = text.find("'", i, line_end)
    if close < 0 or close - i > 8:
        return None
    return close + 1


def _mask_c_source(text: str) -> str:
    """Blank comments and literals without changing offsets or newlines.

    In particular, a block comment may start on a preprocessor line and end on
    a later physical line. Masking first prevents those continuation lines from
    being mistaken for C tokens.
    """
    chars = list(text)
    n = len(chars)
    i = 0

    # Inline MASM uses semicolon comments. These are recognized during the
    # main pass, after C block comments and strings have been consumed, so a
    # line such as ``; ---*/`` inside a C comment cannot hide that terminator.
    assembly_comment = re.compile(
        r"^\s*(?:;|(?!(?:return|if|for|while|switch)\b)"
        r"(?:mov|int|or|xor|and|test|push|pop|call|jmp|jz|jnz|je|jne|"
        r"ret|pushf|popf|cli|sti|cld|std|lds|les|in|out|lodsb|stosb|rep)\b[^;\r\n]*;)",
        re.IGNORECASE,
    )

    def blank(start: int, end: int):
        for k in range(start, end):
            if chars[k] not in "\r\n":
                chars[k] = " "

    while i < n:
        if i == 0 or text[i - 1] == "\n":
            line_end = text.find("\n", i)
            line_end = n if line_end < 0 else line_end
            physical = text[i:line_end]
            match = assembly_comment.match(physical)
            if match:
                trailing = physical[match.end():].strip()
                starts_assembly_comment = physical.lstrip().startswith(";")
                # ``int scale(int value) { return value; }`` is a C
                # definition, not a MASM ``int`` instruction with a comment.
                # More generally, do not let an instruction-like prefix hide
                # a declaration when the line contains a declarator.
                c_declarator = re.match(
                    r"^\s*(?:[A-Za-z_]\w*\s+|\*\s*)+[A-Za-z_]\w*\s*\(", physical)
                if not c_declarator and (
                        starts_assembly_comment or
                        (trailing and not trailing.startswith(("//", "/*")))):
                    blank(i, line_end)
                    i = line_end
                    continue
        if text.startswith("//", i):
            end = text.find("\n", i)
            end = n if end < 0 else end
            blank(i, end)
            i = end
            continue
        if text.startswith("/*", i):
            close = text.find("*/", i + 2)
            end = n if close < 0 else close + 2
            blank(i, end)
            i = end
            continue
        if text[i] == "'":
            end = _character_literal_end(text, i)
            if end is not None:
                blank(i, end)
                i = end
                continue
            # An apostrophe in invalid legacy prose is not a literal start.
            i += 1
            continue
        if text[i] == '"':
            quote = text[i]
            start = i
            i += 1
            while i < n:
                if text[i] == "\\" and i + 1 < n:
                    i += 2
                    continue
                if text[i] == quote:
                    i += 1
                    break
                i += 1
            blank(start, i)
            continue
        i += 1
    return "".join(chars)


def _constant_conditional(expression: str) -> bool | None:
    """Evaluate a small, side-effect-free preprocessor integer expression.

    Only numeric constants and operators are accepted. Names, calls and other
    C expressions return ``None`` so an unknown condition never causes active
    source to be discarded. Backslash-newline pairs are part of the directive,
    not a new physical directive.
    """
    expression = re.sub(r"\\\r?\n", " ", expression)
    expression = re.sub(r"\\[ \t]*$", "", expression)
    expression = re.sub(r"\b(0[xX][0-9a-fA-F]+|[0-9]+)[uUlL]+\b", r"\1", expression)
    expression = re.sub(r"!(?!=)", " not ", expression)
    expression = expression.replace("&&", " and ").replace("||", " or ")
    try:
        tree = ast.parse(expression.strip(), mode="eval")
    except (SyntaxError, ValueError):
        return None

    def evaluate(node):
        if isinstance(node, ast.Expression):
            return evaluate(node.body)
        if isinstance(node, ast.Constant) and isinstance(node.value, (int, bool)):
            return node.value
        if isinstance(node, ast.UnaryOp):
            value = evaluate(node.operand)
            if isinstance(node.op, ast.UAdd):
                return +value
            if isinstance(node.op, ast.USub):
                return -value
            if isinstance(node.op, ast.Invert):
                return ~value
            if isinstance(node.op, ast.Not):
                return not value
        if isinstance(node, ast.BinOp):
            left, right = evaluate(node.left), evaluate(node.right)
            if isinstance(node.op, ast.Add):
                return left + right
            if isinstance(node.op, ast.Sub):
                return left - right
            if isinstance(node.op, ast.Mult):
                return left * right
            if isinstance(node.op, (ast.Div, ast.FloorDiv)):
                return left // right
            if isinstance(node.op, ast.Mod):
                return left % right
            if isinstance(node.op, ast.LShift):
                return left << right
            if isinstance(node.op, ast.RShift):
                return left >> right
            if isinstance(node.op, ast.BitOr):
                return left | right
            if isinstance(node.op, ast.BitAnd):
                return left & right
            if isinstance(node.op, ast.BitXor):
                return left ^ right
        if isinstance(node, ast.BoolOp):
            values = [evaluate(value) for value in node.values]
            return all(values) if isinstance(node.op, ast.And) else any(values)
        if isinstance(node, ast.Compare):
            left = evaluate(node.left)
            for op, comparator in zip(node.ops, node.comparators):
                right = evaluate(comparator)
                if isinstance(op, ast.Eq):
                    outcome = left == right
                elif isinstance(op, ast.NotEq):
                    outcome = left != right
                elif isinstance(op, ast.Lt):
                    outcome = left < right
                elif isinstance(op, ast.LtE):
                    outcome = left <= right
                elif isinstance(op, ast.Gt):
                    outcome = left > right
                elif isinstance(op, ast.GtE):
                    outcome = left >= right
                else:
                    raise ValueError("unsupported comparison")
                if not outcome:
                    return False
                left = right
            return True
        raise ValueError("not a constant expression")

    try:
        value = evaluate(tree)
    except (ValueError, TypeError, ZeroDivisionError, OverflowError):
        return None
    return bool(value) if isinstance(value, (int, bool)) else None


def _is_zero_conditional(expression: str) -> bool:
    """Whether a preprocessor expression is a known literal zero."""
    return _constant_conditional(expression) is False


def _is_nonzero_conditional(expression: str) -> bool:
    """Whether a preprocessor expression is a known nonzero constant."""
    return _constant_conditional(expression) is True


def _mask_zero_branches(text: str, masked: str | None = None,
                        target: str | None = None) -> str:
    """Blank known-literal-zero branches without changing character offsets.

    Unknown conditions retain both sides for source coverage. A frame records
    whether an earlier branch was definitely active, which is important for
    ``#if 1 ... #else`` as well as the common ``#if 0 ... #else`` case.
    Directives and their continuations remain visible as token boundaries.
    """
    if masked is None:
        masked = _mask_c_source(text)
    output = list(masked if target is None else target)
    physical: list[tuple[int, int, str]] = []
    start = 0
    while start < len(masked):
        end = masked.find("\n", start)
        end = len(masked) if end < 0 else end
        physical.append((start, end, masked[start:end].rstrip("\r")))
        start = end + 1 if end < len(masked) else len(masked)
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
                directive = match.group(1).lower()
                expression = match.group(2).strip()
                if directive in ("if", "ifdef", "ifndef"):
                    zero = directive == "if" and _is_zero_conditional(expression)
                    nonzero = directive == "if" and _is_nonzero_conditional(expression)
                    frame = {"parent_disabled": disabled, "branch_taken": nonzero,
                             "disabled": disabled or zero}
                    stack.append(frame)
                    disabled = frame["disabled"]
                elif directive in ("elif", "else") and stack:
                    frame = stack[-1]
                    if directive == "else":
                        frame["disabled"] = frame["parent_disabled"] or frame["branch_taken"]
                    elif not frame["parent_disabled"]:
                        zero = _is_zero_conditional(expression)
                        nonzero = _is_nonzero_conditional(expression)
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
                if output[k] not in "\r\n":
                    output[k] = " "
        index += 1
    return "".join(output)


def structural_c_source(text: str) -> str:
    """Return source with literal-zero branches blanked for native parsers."""
    return _mask_zero_branches(text, target=text)


def tokenize_c(text: str) -> list[Token]:
    """Lex C/C++ source without evaluating preprocessor conditions.

    Preprocessor directives (including backslash continuations) are emitted as
    single ``preproc`` tokens. Their braces and identifiers therefore cannot
    confuse the declaration scanner. Inactive branches are still lexed and are
    annotated with their condition stack.
    """
    masked = _mask_c_source(text)
    text = _mask_zero_branches(text, masked)
    tokens: list[Token] = []
    i = 0
    n = len(text)
    line = 1
    col = 0
    cond_stack: list[str] = []
    at_line_start = True

    while i < n:
        # A directive is recognised only at the beginning of a physical line.
        if at_line_start:
            line_end = text.find("\n", i)
            if line_end < 0:
                line_end = n
            physical = text[i:line_end]
            if physical.lstrip().startswith("#"):
                start = i
                start_line = line
                start_col = col
                # Consume all backslash-continued physical lines.
                while True:
                    nl = text.find("\n", i)
                    if nl < 0:
                        i = n
                        break
                    physical_line = text[i:nl].rstrip("\r")
                    i = nl + 1
                    if physical_line.endswith("\\"):
                        continue
                    break
                raw = text[start:i]
                logical = re.sub(r"\\\r?\n", " ", raw)
                m = re.match(r"\s*#\s*(\w+)(.*)$", logical)
                directive = m.group(1).lower() if m else ""
                rest = m.group(2).strip() if m else ""
                if directive in ("if", "ifdef", "ifndef"):
                    cond_stack.append(f"{directive} {rest}".strip())
                elif directive in ("elif", "else") and cond_stack:
                    cond_stack[-1] = f"{directive} {rest}".strip()
                elif directive == "endif" and cond_stack:
                    cond_stack.pop()
                tokens.append(Token(raw, "preproc", start_line, start_col,
                                    start, i, tuple(cond_stack)))
                # Recompute the position from the consumed raw text.
                line, col = _advance(text, start, i, start_line, start_col)
                at_line_start = True
                continue
            at_line_start = False

        c = text[i]
        if c == "\n":
            i += 1
            line += 1
            col = 0
            at_line_start = True
            continue
        if c in " \t\r\f\v":
            i += 1
            col += 1
            continue

        start = i
        start_line = line
        start_col = col
        # Comments.
        if text.startswith("//", i):
            nl = text.find("\n", i)
            i = n if nl < 0 else nl
            line, col = _advance(text, start, i, line, col)
            continue
        if text.startswith("/*", i):
            close = text.find("*/", i + 2)
            i = n if close < 0 else close + 2
            line, col = _advance(text, start, i, line, col)
            at_line_start = False
            continue
        # String and character literals are tokens, but their contents are not
        # inspected for declarators or braces.
        if c in "\"'":
            if c == "'":
                end = _character_literal_end(text, i)
                if end is None:
                    # Keep invalid legacy prose lexically visible instead of
                    # hiding all subsequent declarations behind an apostrophe.
                    i += 1
                    line, col = _advance(text, start, i, line, col)
                    at_line_start = False
                    continue
                i = end
            else:
                quote = c
                i += 1
                while i < n:
                    if text[i] == "\\" and i + 1 < n:
                        i += 2
                        continue
                    if text[i] == quote:
                        i += 1
                        break
                    i += 1
            line, col = _advance(text, start, i, line, col)
            tokens.append(Token(text[start:i], "string", start_line, start_col,
                                start, i, tuple(cond_stack)))
            at_line_start = False
            continue
        # Identifiers. '$', '?' and '@' occur in some vendor extensions.
        if c.isalpha() or c in "_$?@":
            i += 1
            while i < n and (text[i].isalnum() or text[i] in "_$?@"):
                i += 1
            line, col = _advance(text, start, i, line, col)
            tokens.append(Token(text[start:i], "identifier", start_line, start_col,
                                start, i, tuple(cond_stack)))
            at_line_start = False
            continue
        # Numbers, including old C hexadecimal and suffix forms.
        if c.isdigit() or (c == "." and i + 1 < n and text[i + 1].isdigit()):
            i += 1
            while i < n and (text[i].isalnum() or text[i] in "._"):
                i += 1
            line, col = _advance(text, start, i, line, col)
            tokens.append(Token(text[start:i], "number", start_line, start_col,
                                start, i, tuple(cond_stack)))
            at_line_start = False
            continue
        # Multi-character operators needed for qualified names and declarators.
        op = next((op for op in ("::", "->", "...", "<<", ">>", "<=", ">=", "==",
                                 "!=", "&&", "||", "++", "--", "+=", "-=", "*=", "/=")
                   if text.startswith(op, i)), c)
        i += len(op)
        line, col = _advance(text, start, i, line, col)
        tokens.append(Token(op, "op", start_line, start_col, start, i,
                            tuple(cond_stack)))
        at_line_start = False

    return tokens


def _matching(tokens: list[Token], index: int, opening: str, closing: str) -> int:
    depth = 0
    for k in range(index, len(tokens)):
        value = tokens[k].value
        if value == opening:
            depth += 1
        elif value == closing:
            depth -= 1
            if depth == 0:
                return k
    return -1


def _matching_conditional_braces(tokens: list[Token], index: int) -> int:
    """Match a body brace without adding mutually exclusive branches together.

    Preprocessor branches are alternatives, not nested C scopes.  At ``#else``
    and ``#elif`` each branch resumes at the depth with which its conditional
    was entered; at ``#endif`` the possible depths are reunited.  The first
    return to the entry depth is the body boundary.  This is intentionally a
    structural recovery aid for legacy source, not macro evaluation.
    """
    if index >= len(tokens) or tokens[index].value != "{":
        return -1
    depths = {1}
    conditional_stack: list[dict] = []
    for k in range(index + 1, len(tokens)):
        tok = tokens[k]
        if tok.kind == "preproc":
            match = re.match(r"\s*#\s*(\w+)", tok.value)
            directive = match.group(1).lower() if match else ""
            if directive in ("if", "ifdef", "ifndef"):
                conditional_stack.append({"entry": set(depths), "branches": []})
            elif directive in ("elif", "else") and conditional_stack:
                state = conditional_stack[-1]
                state["branches"].append(set(depths))
                depths = set(state["entry"])
            elif directive == "endif" and conditional_stack:
                state = conditional_stack.pop()
                state["branches"].append(set(depths))
                depths = set().union(*state["branches"]) if state["branches"] else set(depths)
            continue
        if tok.value == "{":
            depths = {depth + 1 for depth in depths}
        elif tok.value == "}":
            depths = {depth - 1 for depth in depths if depth > 0}
            if 0 in depths:
                return k
            if not depths:
                return -1
        # Malformed input can produce many alternatives. Bounding the set keeps
        # recovery deterministic and prevents pathological source from causing
        # exponential work.
        if len(depths) > 64:
            depths = set(sorted(depths)[:64])
    return -1


def _previous_boundary(tokens: list[Token], index: int) -> int:
    """Return the first token of the declaration containing *index*."""
    k = index - 1
    while k >= 0:
        value = tokens[k].value
        if value in (";", "{", "}"):
            return k + 1
        if tokens[k].kind == "preproc":
            return k + 1
        k -= 1
    return 0


def _normalise(text: str) -> str:
    return re.sub(r"\s+", " ", text).strip()


def _paren_depths(tokens: list[Token]) -> list[int]:
    """Return parenthesis depth relative to the current declaration.

    Legacy C files occasionally contain an unmatched parenthesis in an earlier
    statement. A corpus-wide running depth would then reject every subsequent
    declarator. Semicolons and brace boundaries end the current declaration;
    nested parentheses within that declaration are still counted normally.
    """
    depths: list[int] = []
    depth = 0
    for tok in tokens:
        if tok.value in (";", "{", "}"):
            depth = 0
        depths.append(depth)
        if tok.value == "(":
            depth += 1
        elif tok.value == ")":
            depth = max(0, depth - 1)
    return depths


def _top_level_values(tokens: list[Token]) -> list[str]:
    """Values outside parameter/array nesting in a declaration statement."""
    values: list[str] = []
    round_depth = square_depth = 0
    for tok in tokens:
        value = tok.value
        if value == "(":
            round_depth += 1
            continue
        if value == ")":
            round_depth = max(0, round_depth - 1)
            continue
        if value == "[":
            square_depth += 1
            continue
        if value == "]":
            square_depth = max(0, square_depth - 1)
            continue
        if not round_depth and not square_depth:
            values.append(value)
    return values


def _split_params(text: str) -> list[str]:
    """Split a parameter list without being fooled by legacy source text.

    Comments and literals are skipped structurally, while the original slices
    are retained for the parameter parser. In particular, an apostrophe in
    prose or a C++ digit separator is not an opening character literal.
    """
    parts: list[str] = []
    start = 0
    round_depth = square_depth = brace_depth = 0
    i = 0
    n = len(text)
    while i < n:
        if text.startswith("//", i):
            end = text.find("\n", i)
            i = n if end < 0 else end
            continue
        if text.startswith("/*", i):
            end = text.find("*/", i + 2)
            i = n if end < 0 else end + 2
            continue
        c = text[i]
        if c == '"':
            i += 1
            while i < n:
                if text[i] == "\\" and i + 1 < n:
                    i += 2
                    continue
                if text[i] == '"':
                    i += 1
                    break
                if text[i] == "\n":
                    # An unterminated legacy string must not hide the rest of
                    # the parameter list.
                    break
                i += 1
            continue
        if c == "'":
            previous = text[i - 1] if i else ""
            following = text[i + 1] if i + 1 < n else ""
            prose_apostrophe = previous.isalpha() and following.isalpha()
            digit_separator = previous.isdigit() and following.isdigit()
            end = None if prose_apostrophe or digit_separator else _character_literal_end(text, i)
            if end is not None:
                i = end
                continue
            i += 1
            continue
        if c == "(":
            round_depth += 1
        elif c == ")":
            round_depth = max(0, round_depth - 1)
        elif c == "[":
            square_depth += 1
        elif c == "]":
            square_depth = max(0, square_depth - 1)
        elif c == "{":
            brace_depth += 1
        elif c == "}":
            brace_depth = max(0, brace_depth - 1)
        elif c == "," and not (round_depth or square_depth or brace_depth):
            parts.append(text[start:i])
            start = i + 1
        i += 1
    if text[start:].strip():
        parts.append(text[start:])
    return parts


def _extract_params(param_text: str, knr: bool = False) -> list[Parameter]:
    """Best-effort parameter names and types, including unnamed parameters."""
    if not param_text.strip() or param_text.strip() == "void":
        return []
    result: list[Parameter] = []
    for raw in _split_params(param_text):
        p = _normalise(raw)
        if not p:
            continue
        if p == "...":
            result.append(Parameter(name="...", type="..."))
            continue
        # Function-pointer parameter: void (*callback)(int).
        fp = re.search(r"\(\s*\*\s*([A-Za-z_]\w*)\s*\)", p)
        if fp:
            name = fp.group(1)
            result.append(Parameter(name=name, type=_normalise(p[:fp.start()] + p[fp.end():])))
            continue
        # K&R parameter lists contain bare names.
        if knr and re.fullmatch(r"[A-Za-z_]\w*", p):
            result.append(Parameter(name=p))
            continue
        # A single bare identifier in a modern prototype is a type, not a name.
        if re.fullmatch(r"[A-Za-z_]\w*", p) and not knr:
            result.append(Parameter(name="<anon>", type=p))
            continue
        # Remove array suffixes while looking for the declarator name.
        base = re.sub(r"\[[^\]]*\]", "", p).strip()
        m = re.search(r"([A-Za-z_]\w*)\s*$", base)
        name = m.group(1) if m else "<anon>"
        if name in _TYPE_WORDS and base == name:
            name = "<anon>"
        if name == "<anon>":
            type_text = p
        else:
            # Remove only the final declarator identifier, not a type with the
            # same spelling elsewhere in the parameter.
            pos = base.rfind(name)
            type_text = _normalise((base[:pos] + base[pos + len(name):]).strip())
            if not type_text:
                type_text = p
        result.append(Parameter(name=name, type=type_text))
    return result


def _top_level_function_bodies(tokens: list[Token]):
    """Find top-level definition bodies before recovering lexical scopes.

    This pre-pass is deliberately independent of class/struct scope recovery.
    Once a K&R or modern definition is found, its complete body is skipped, so
    calls in that body can never become top-level declarations in the second
    pass. The returned ranges are also used as a hard guard in the main pass.
    """
    opens: set[int] = set()
    ranges: list[tuple[int, int]] = []
    depth = 0
    i = 0
    n = len(tokens)
    while i < n:
        tok = tokens[i]
        if tok.value == "{":
            depth += 1
            i += 1
            continue
        if tok.value == "}":
            depth = max(0, depth - 1)
            i += 1
            continue
        if depth == 0 and tok.kind == "identifier" and i + 1 < n and tokens[i + 1].value == "(":
            if tok.value not in _CONTROL_KEYWORDS and tok.value not in _TYPE_WORDS:
                close = _matching(tokens, i + 1, "(", ")")
                if close >= 0:
                    body_open, body_close, is_def, end_idx = _find_body(tokens, close)
                    if is_def and body_open >= 0 and body_close >= 0:
                        opens.add(body_open)
                        ranges.append((body_open, body_close))
                        i = body_close + 1
                        continue
                    if not is_def and end_idx > close and tokens[end_idx].value == ";":
                        i = end_idx + 1
                        continue
        i += 1
    return opens, ranges


def _classify_open_brace(tokens: list[Token], index: int, stack: list[tuple],
                         function_opens: set[int]) -> str:
    """Classify a brace without allowing struct keywords to hide a function."""
    if index in function_opens or any(kind == "function" for kind, _ in stack):
        return "function"
    # A direct declarator body follows ')'. Check this before looking for a
    # struct/class keyword because old C often returns `struct TYPE`.
    if index > 0 and tokens[index - 1].value == ")":
        return "function"
    k = index - 1
    context: list[Token] = []
    while k >= 0 and tokens[k].value not in (";", "{", "}"):
        context.insert(0, tokens[k])
        k -= 1
    values = [t.value for t in context]
    if "=" in values:
        return "other"
    if "extern" in values or "namespace" in values:
        return "transparent"
    if any(v in values for v in ("class", "struct", "union")):
        return "class"
    if "enum" in values:
        return "other"
    return "other"


def _scope_info(tokens: list[Token], function_opens: set[int] | None = None):
    """Return enclosing scope kinds and class names for every token."""
    function_opens = function_opens or set()
    info: list[tuple] = []
    stack: list[tuple] = []
    for i, tok in enumerate(tokens):
        info.append(tuple(stack))
        if tok.value == "{":
            kind = _classify_open_brace(tokens, i, stack, function_opens)
            name = ""
            # Recover a class/namespace name from the opening statement.
            for j in range(i - 1, max(-1, i - 20), -1):
                if tokens[j].value in ("class", "struct", "union", "namespace"):
                    if j + 1 < i and tokens[j + 1].kind == "identifier":
                        name = tokens[j + 1].value
                    break
            stack.append((kind, name))
        elif tok.value == "}" and stack:
            stack.pop()
    return info


def _allowed_scope(scope: tuple) -> bool:
    return all(kind in ("class", "transparent") for kind, _ in scope)


def _enclosing_class(scope: tuple) -> str:
    for kind, name in reversed(scope):
        if kind == "class" and name:
            return name
    return ""


def _find_body(tokens: list[Token], close_idx: int):
    """Return ``(body_open, body_close, is_definition, end_token)``.

    A semicolon immediately after the parameter list is a prototype. K&R
    parameter declarations may be interspersed with preprocessor directives,
    and conditional branches can contain another declarator for the same
    function. Directives are therefore transparent here, but an otherwise
    unconditional call followed by a brace is still rejected.
    """
    n = len(tokens)
    next_idx = close_idx + 1
    if next_idx >= n:
        return -1, -1, False, close_idx

    # A comma-separated declarator list is not a K&R definition. Keep this
    # separate so its semicolon cannot be mistaken for a parameter declaration.
    first = next_idx
    while first < n and tokens[first].kind == "preproc":
        first += 1
    if first < n and tokens[first].value == ",":
        paren = square = brace = 0
        for k in range(first, n):
            if tokens[k].kind == "preproc":
                return -1, -1, False, k
            value = tokens[k].value
            if value == "(":
                paren += 1
            elif value == ")":
                paren = max(0, paren - 1)
            elif value == "[":
                square += 1
            elif value == "]":
                square = max(0, square - 1)
            elif value == "{":
                brace += 1
            elif value == "}":
                if brace == 0 and not paren and not square:
                    return -1, -1, False, k
                brace = max(0, brace - 1)
            elif value == ";" and not paren and not square and not brace:
                return -1, -1, False, k
        return -1, -1, False, close_idx

    saw_semicolon = False
    saw_declaration = False
    saw_conditional = False
    allow_alternate = False
    paren = square = 0
    skip_until = -1
    # K&R declarations are normally short. The larger bound accommodates
    # conditional variants without permitting an unbounded scan of the file.
    for k in range(next_idx, min(n, next_idx + 600)):
        if k < skip_until:
            continue
        tok = tokens[k]
        if tok.kind == "preproc":
            directive_match = re.match(r"\s*#\s*(\w+)", tok.value)
            directive = directive_match.group(1).lower() if directive_match else ""
            if directive in ("if", "ifdef", "ifndef", "elif", "else", "endif"):
                saw_conditional = True
            if directive in ("elif", "else"):
                allow_alternate = True
            continue

        value = tok.value
        if paren or square:
            if value == "(":
                paren += 1
            elif value == ")":
                paren = max(0, paren - 1)
            elif value == "[":
                square += 1
            elif value == "]":
                square = max(0, square - 1)
            continue

        if value == "{":
            if saw_semicolon or saw_conditional or not saw_declaration:
                close = _matching_conditional_braces(tokens, k)
                return k, close, close >= 0, close if close >= 0 else k
            return -1, -1, False, k
        if value == ";":
            if not saw_declaration and not saw_semicolon:
                # The first non-directive token was a semicolon: prototype.
                return -1, -1, False, k
            saw_semicolon = True
            saw_declaration = True
            allow_alternate = False
            continue
        if value in ("}", "="):
            return -1, -1, False, k

        if tok.kind == "identifier" and k + 1 < n and tokens[k + 1].value == "(":
            # A second declarator is meaningful only across a conditional
            # branch (the old ``#ifdef ... foo() #else foo(x) ... #endif``
            # idiom). Without that evidence this is a call, not a K&R body.
            if not allow_alternate:
                return -1, -1, False, k
            alternate_close = _matching(tokens, k + 1, "(", ")")
            if alternate_close < 0:
                return -1, -1, False, k
            skip_until = alternate_close + 1
            saw_semicolon = False
            saw_declaration = False
            allow_alternate = False
            continue

        saw_declaration = True
        if value == "(":
            paren += 1
        elif value == ")":
            paren = max(0, paren - 1)
        elif value == "[":
            square += 1
        elif value == "]":
            square = max(0, square - 1)

    return -1, -1, False, close_idx


def _trim_annotation_prefix(tokens: list[Token], start: int, end: int) -> int:
    """Move past completed annotation macro invocations before a declarator."""
    depth = 0
    last_close = -1
    for k in range(start, end):
        value = tokens[k].value
        if value == "(":
            depth += 1
        elif value == ")" and depth:
            depth -= 1
            if depth == 0:
                last_close = k
    if last_close >= 0 and last_close + 1 <= end:
        return last_close + 1
    return start


def _qualified_name(tokens: list[Token], name_idx: int) -> tuple[str, int]:
    """Return qualified name and the first token of the qualified declarator."""
    name = tokens[name_idx].value
    first = name_idx
    if name_idx > 0 and tokens[name_idx - 1].value == "~":
        name = "~" + name
        first = name_idx - 1
    k = name_idx - 1
    while k >= 1 and tokens[k].value == "::" and tokens[k - 1].kind == "identifier":
        name = tokens[k - 1].value + "::" + name
        first = k - 1
        k -= 2
    return name, first


_CPP_OPERATOR_WORDS = {"new", "delete", "co_await"}
_CPP_OPERATOR_SYMBOLS = {
    "+", "-", "*", "/", "%", "&", "|", "^", "!", "~", "=", "<", ">",
    "<<", ">>", "<=", ">=", "==", "!=", "&&", "||", "+=", "-=", "*=",
    "/=", "%=", "&=", "|=", "^=", "<<=", ">>=", "++", "--", "->", "->*", ",", "()", "[]",
}


def _cpp_operator_at(tokens: list[Token], operator_idx: int):
    """Return ``(spelling, parameter_open, qualified_prefix)`` or ``None``."""
    if operator_idx + 1 >= len(tokens):
        return None
    first = operator_idx + 1
    value = tokens[first].value
    parameter_open = first + 1
    if value in ("(", "[") and first + 1 < len(tokens):
        closing = ")" if value == "(" else "]"
        if tokens[first + 1].value != closing:
            return None
        spelling = value + closing
        parameter_open = first + 2
    elif value in _CPP_OPERATOR_WORDS:
        spelling = value
        parameter_open = first + 1
        if parameter_open + 1 < len(tokens) and tokens[parameter_open].value == "[":
            if tokens[parameter_open + 1].value != "]":
                return None
            spelling += "[]"
            parameter_open += 2
    else:
        spelling = value
        if spelling == "->" and parameter_open < len(tokens) and tokens[parameter_open].value == "*":
            spelling += "*"
            parameter_open += 1
        elif spelling == "<<" and parameter_open < len(tokens) and tokens[parameter_open].value == "=":
            spelling += "="
            parameter_open += 1
        elif spelling == ">>" and parameter_open < len(tokens) and tokens[parameter_open].value == "=":
            spelling += "="
            parameter_open += 1
        elif (spelling in {"+", "-", "*", "/", "%", "&", "|", "^"}
              and parameter_open < len(tokens) and tokens[parameter_open].value == "="):
            spelling += "="
            parameter_open += 1
    if spelling not in _CPP_OPERATOR_SYMBOLS and spelling not in {
            "new", "delete", "new[]", "delete[]", "co_await"}:
        return None
    if parameter_open >= len(tokens) or tokens[parameter_open].value != "(":
        return None
    qualified_prefix = ""
    first_name = operator_idx
    k = operator_idx - 1
    while k >= 1 and tokens[k].value == "::" and tokens[k - 1].kind == "identifier":
        qualified_prefix = tokens[k - 1].value + ("::" + qualified_prefix if qualified_prefix else "")
        first_name = k - 1
        k -= 2
    return spelling, parameter_open, qualified_prefix, first_name


def _parse_cpp_operators(rel_path: str, text: str, tokens: list[Token], scopes: list[tuple],
                         function_ranges: list[tuple[int, int]], degraded: bool) -> list[Symbol]:
    """Extract C++ operator declarations without relying on native parsers."""
    result: list[Symbol] = []
    seen: set[tuple] = set()
    for operator_idx, tok in enumerate(tokens):
        if tok.kind != "identifier" or tok.value != "operator":
            continue
        parsed = _cpp_operator_at(tokens, operator_idx)
        if parsed is None:
            continue
        spelling, open_idx, qualified_prefix, first_name = parsed
        if any(start < operator_idx < end for start, end in function_ranges):
            continue
        scope_allowed = _allowed_scope(scopes[operator_idx])
        close_idx = _matching(tokens, open_idx, "(", ")")
        if close_idx < 0:
            continue
        body_open, body_close, is_def, end_idx = _find_body(tokens, close_idx)
        start_idx = _previous_boundary(tokens, operator_idx)
        while start_idx < operator_idx and tokens[start_idx].kind == "preproc":
            start_idx += 1
        if first_name < start_idx:
            start_idx = first_name
        if not scope_allowed:
            if not is_def:
                continue
            boundary_idx = start_idx - 1
            while boundary_idx >= 0 and tokens[boundary_idx].kind == "preproc":
                boundary_idx -= 1
            if boundary_idx >= 0 and tokens[boundary_idx].value not in (";", "{", "}"):
                continue
        statement_values = _top_level_values(tokens[start_idx:operator_idx])
        if any(v in _CONTROL_KEYWORDS or v in ("=", "typedef") for v in statement_values):
            continue
        if any(v in (".", "->") for v in statement_values):
            continue
        if not is_def and (end_idx >= len(tokens) or tokens[end_idx].value != ";"):
            continue
        if is_def and body_close < 0:
            continue
        enclosing_class = _enclosing_class(scopes[operator_idx])
        if enclosing_class and not qualified_prefix and "friend" not in statement_values:
            qualified_prefix = enclosing_class
        qualified = (qualified_prefix + "::" if qualified_prefix else "") + "operator " + spelling
        name = qualified.split("::")[-1]
        raw_start = tokens[start_idx].start
        signature_end = tokens[close_idx].end
        raw_end = tokens[body_close if is_def else end_idx].end
        signature = _normalise(text[raw_start:signature_end])
        definition = text[raw_start:raw_end]
        identity = (qualified, raw_start, end_idx)
        if identity in seen:
            continue
        seen.add(identity)
        param_text = text[tokens[open_idx].end:tokens[close_idx].start]
        knr = is_def and body_open != close_idx + 1
        prefix = _normalise(text[raw_start:tokens[first_name].start])
        prefix_values = [t.value for t in tokens[start_idx:first_name]]
        linkage = "static" if "static" in prefix_values else ("extern" if "extern" in prefix_values else "global")
        result.append(Symbol(
            id=stable_symbol_id(qualified, rel_path, signature), name=name,
            kind=SymbolKind.OPERATOR, language=Language.CPP, file=rel_path,
            line_start=tokens[start_idx].line,
            line_end=tokens[body_close if is_def else end_idx].line,
            dialect="tree-sitter degraded recovery" if degraded else "lexical C++",
            signature=signature, definition=definition,
            namespace=qualified_prefix, linkage=linkage,
            params=_extract_params(param_text, knr=knr), return_type=prefix,
            comments="", conditions=list(tok.cond), source_hash=short_hash(definition),
            qualified_name=qualified, is_definition=is_def, external=not is_def,
        ))
    return result


def c_file_degraded(text: str) -> bool:
    """Whether lexical brace recovery is unreliable for this source file."""
    significant = [t for t in tokenize_c(text) if t.kind != "preproc"]
    depth = 0
    minimum = 0
    for tok in significant:
        if tok.value == "{":
            depth += 1
        elif tok.value == "}":
            depth -= 1
            minimum = min(minimum, depth)
    return depth != 0 or minimum < 0


def parse_c_file(rel_path: str, text: str, language: Language,
                 degraded: bool | None = None) -> list[Symbol]:
    """Extract C/C++ function definitions and prototypes from *text*."""
    tokens = tokenize_c(text)
    # Preprocessor tokens are retained as hard declaration boundaries. Their
    # values are whole directives, so they cannot contribute braces or parens.
    significant = list(tokens)
    if not significant:
        return []
    if degraded is None:
        degraded = c_file_degraded(text)
    paren_depths = _paren_depths(significant)
    function_opens, function_ranges = _top_level_function_bodies(significant)
    scopes = _scope_info(significant, function_opens)
    symbols: list[Symbol] = []
    seen: set[tuple] = set()
    n = len(significant)

    for idx, tok in enumerate(significant):
        if tok.kind != "identifier" or idx + 1 >= n:
            continue
        if significant[idx + 1].value != "(":
            continue
        scope_allowed = _allowed_scope(scopes[idx])
        # Function names in a declarator are at parenthesis depth zero. A
        # nonzero depth identifies a function-pointer declarator or an
        # expression nested inside another call.
        if paren_depths[idx] != 0:
            continue
        # A known top-level body is an absolute guard, even if this old source
        # contains an unmatched brace or an unusual preprocessor conditional.
        if any(start < idx < end for start, end in function_ranges):
            continue
        name_tok = tok
        if tok.value in _CONTROL_KEYWORDS or tok.value in _TYPE_WORDS:
            continue
        if language == Language.CPP and tok.value == "operator":
            continue
        open_idx = idx + 1
        close_idx = _matching(significant, open_idx, "(", ")")
        if close_idx < 0:
            continue
        # A second parameter list after a parenthesised declarator denotes a
        # function-pointer variable/typedef, not a function definition.
        if close_idx + 1 < n and significant[close_idx + 1].value == "(":
            continue
        parameter_preview = text[significant[open_idx].end:significant[close_idx].start].strip()
        if parameter_preview.startswith(("*", "(")):
            continue
        body_open, body_close, is_def, end_idx = _find_body(significant, close_idx)
        # A prototype is only accepted at a declaration boundary. This rejects
        # global initialisers such as `int x = callback(value);`.
        start_idx = _previous_boundary(significant, idx)
        while start_idx < idx and significant[start_idx].kind == "preproc":
            start_idx += 1
        if not scope_allowed:
            # An earlier malformed body can leave a stale function scope even
            # though this declarator follows a real top-level boundary. Recover
            # only explicit definitions; calls and prototypes remain excluded.
            if not is_def:
                continue
            boundary_idx = start_idx - 1
            while boundary_idx >= 0 and significant[boundary_idx].kind == "preproc":
                boundary_idx -= 1
            if boundary_idx >= 0 and significant[boundary_idx].value not in (";", "{", "}"):
                continue
        statement_values = _top_level_values(significant[start_idx:idx])
        # Check the whole declaration, not just the text after a comma. This
        # rejects `int x = callback(value);` and function-pointer typedefs while
        # allowing default arguments inside a real parameter list.
        if any(v in _CONTROL_KEYWORDS or v in ("=", "typedef") for v in statement_values):
            continue
        declaration_start_idx = start_idx
        trimmed_start_idx = _trim_annotation_prefix(significant, start_idx, idx)
        annotation_trimmed = trimmed_start_idx != declaration_start_idx
        start_idx = trimmed_start_idx
        comma_adjusted = False
        prefix_tokens = significant[start_idx:idx]
        prefix_values = [t.value for t in prefix_tokens]
        if any(v in (".", "->") for v in prefix_values):
            continue
        # A comma means this is a later declarator in a comma-separated
        # declaration. Handle the common case by starting after the last comma.
        if "," in prefix_values:
            last_comma = len(prefix_values) - 1 - prefix_values[::-1].index(",")
            start_idx += last_comma + 1
            comma_adjusted = True
            prefix_tokens = significant[start_idx:idx]
            prefix_values = [t.value for t in prefix_tokens]
        if degraded and not is_def and not prefix_values:
            # In an unbalanced file, a bare call is not enough evidence for a
            # prototype. Comma-separated declarations retain their earlier
            # return type and are the explicit exception.
            if not statement_values or "," not in statement_values:
                continue
        qualified, qual_first = _qualified_name(significant, idx)
        if qual_first < start_idx:
            start_idx = qual_first
            prefix_tokens = significant[start_idx:idx]
        output_start_idx = (declaration_start_idx
                            if annotation_trimmed and not comma_adjusted else start_idx)
        if qual_first < output_start_idx:
            output_start_idx = qual_first
        # Constructors and destructors can have an empty return-type prefix.
        class_name = _enclosing_class(scopes[idx])
        last_name = qualified.split("::")[-1]
        is_ctor = (last_name == class_name and class_name) or (
            "::" in qualified and qualified.split("::")[-2] == last_name)
        is_dtor = last_name.startswith("~")
        if not prefix_values and not is_def and not is_ctor and not is_dtor:
            # Implicit-int prototypes are valid in K&R C, so retain them, but
            # reject obvious expression-like declarations with punctuation.
            if any(v in ("+", "-", "/", "%", "&", "|") for v in prefix_values):
                continue
        if not is_def and (end_idx >= n or significant[end_idx].value != ";"):
            continue
        if is_def and body_close < 0:
            continue

        # Avoid duplicate extraction when a qualified name was revisited.
        identity = (qualified, significant[output_start_idx].start, end_idx)
        if identity in seen:
            continue
        seen.add(identity)

        if is_def:
            raw_end = significant[body_close].end
            signature_end = significant[close_idx].end
            knr = body_open != close_idx + 1
        else:
            raw_end = significant[end_idx].end
            signature_end = significant[close_idx].end
            knr = False
        raw_start = significant[output_start_idx].start
        signature = _normalise(text[raw_start:signature_end])
        definition = text[raw_start:raw_end]
        param_text = text[significant[open_idx].end:significant[close_idx].start]
        params = _extract_params(param_text, knr=knr)
        prefix_raw = text[significant[output_start_idx].start:name_tok.start]
        return_type = _normalise(prefix_raw)
        # Remove the qualified-name portion from an out-of-class method prefix.
        if "::" in qualified:
            return_type = _normalise(text[significant[output_start_idx].start:significant[qual_first].start])
        linkage = "static" if "static" in prefix_values else ("extern" if "extern" in prefix_values else "global")
        if is_dtor:
            kind = SymbolKind.DESTRUCTOR
        elif is_ctor:
            kind = SymbolKind.CONSTRUCTOR
        elif "::" in qualified or class_name:
            kind = SymbolKind.METHOD
        elif "inline" in prefix_values or "__inline" in prefix_values:
            kind = SymbolKind.INLINE_FUNCTION
        elif linkage == "static":
            kind = SymbolKind.STATIC_FUNCTION
        else:
            kind = SymbolKind.FUNCTION
        if not is_def:
            kind = SymbolKind.PROTOTYPE
        sid = stable_symbol_id(qualified, rel_path, signature)
        sym = Symbol(
            id=sid, name=last_name, kind=kind, language=language, file=rel_path,
            line_start=significant[output_start_idx].line, line_end=significant[end_idx if not is_def else body_close].line,
            signature=signature, definition=definition,
            namespace="::".join(qualified.split("::")[:-1]) if "::" in qualified else class_name,
            linkage=linkage, params=params, return_type=return_type, comments="",
            conditions=list(tok.cond), source_hash=short_hash(definition),
            qualified_name=qualified, is_definition=is_def, external=not is_def,
        )
        symbols.append(sym)
        # Definitions are consumed as a unit; scope information has already
        # been computed, so this is safe and avoids nested declarator noise.
        if is_def:
            # Do not skip here: class methods and inactive conditional branches
            # need to be visited independently. The scope stack excludes bodies.
            pass
    if language == Language.CPP:
        symbols += _parse_cpp_operators(rel_path, text, significant, scopes,
                                        function_ranges, degraded)
    return symbols
