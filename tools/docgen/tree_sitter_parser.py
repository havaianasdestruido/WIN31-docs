"""Optional tree-sitter second pass for C and C++ source.

The legacy scanner remains the portable fallback. When the pinned Python
 tree-sitter wheels are installed, this module recovers definitions that the
legacy scanner misses in old K&R and error-recovery syntax. Every recovered
symbol is based on a tree-sitter declarator and an explicit body; no behavioral
claims are made by this module.
"""
from __future__ import annotations

import re
from pathlib import Path

try:
    from .common import Language, Symbol, SymbolKind, short_hash, stable_symbol_id
    from .c_parser import (_CONTROL_KEYWORDS, _TYPE_WORDS, _extract_params,
                           _matching, _normalise, _split_params, tokenize_c,
                           structural_c_source)
except ImportError:  # pragma: no cover
    from common import Language, Symbol, SymbolKind, short_hash, stable_symbol_id
    from c_parser import (_CONTROL_KEYWORDS, _TYPE_WORDS, _extract_params,
                          _matching, _normalise, _split_params, tokenize_c,
                          structural_c_source)


try:  # Optional native dependency; absence is reported by the pipeline.
    from tree_sitter import Language as TSLanguage, Parser
    import tree_sitter_c
    import tree_sitter_cpp
except ImportError:  # pragma: no cover
    TSLanguage = Parser = None
    tree_sitter_c = tree_sitter_cpp = None


# These occur as annotation macros in the corpus. Tree-sitter sometimes places
# the annotation in the declarator's identifier field after an unknown macro.
_ANNOTATION_WORDS = {
    "public", "private", "protected", "local", "global", "internal",
    "farinternal", "pascal", "cdecl", "cdelc", "near", "far", "export",
    "callback", "loadds", "_loadds", "_export", "_pascal", "_cdecl",
    "_fastcall", "_based", "register", "const", "volatile", "static",
    "extern", "inline", "void", "char", "short", "int", "long", "float",
    "double", "signed", "unsigned", "struct", "union", "enum", "class",
}
_CONTROL = _CONTROL_KEYWORDS | _TYPE_WORDS | _ANNOTATION_WORDS | {
    "if", "for", "while", "switch", "catch", "sizeof", "return",
}


def available() -> bool:
    return Parser is not None and tree_sitter_c is not None


def _language_for(language: Language):
    if not available():
        return None
    try:
        capsule = tree_sitter_cpp.language() if language == Language.CPP else tree_sitter_c.language()
        return TSLanguage(capsule)
    except Exception:
        return None


def _tree_name(node) -> str:
    if node is None:
        return ""
    if node.type in ("identifier", "field_identifier", "destructor_name", "operator_name"):
        return node.text.decode("utf-8", "replace")
    if node.type == "qualified_identifier":
        qualified = _normalise(node.text.decode("utf-8", "replace"))
        return re.sub(r"\s*::\s*", "::", qualified)
    if node.type in ("pointer_declarator", "parenthesized_declarator", "reference_declarator"):
        child = node.child_by_field_name("declarator")
        if child is not None:
            return _tree_name(child)
    return ""


def _function_declarator(node):
    """Unwrap pointer/reference declarators to the function declarator."""
    if node is None:
        return None
    if node.type == "function_declarator":
        return node
    if node.type in ("pointer_declarator", "parenthesized_declarator", "reference_declarator"):
        return _function_declarator(node.child_by_field_name("declarator"))
    return None


def _parameter_list(node):
    function_node = _function_declarator(node)
    if function_node is not None:
        node = function_node
    for child in node.children:
        if child.type == "parameter_list":
            return child
    return node.child_by_field_name("parameters")


class _SourceMap:
    """Translate tree-sitter UTF-8 byte offsets to Python character offsets."""

    def __init__(self, text: str, parse_text: str | None = None):
        # ``parse_text`` can have literal-zero branches blanked. Blanking is
        # one-for-one in Python characters, so the resulting character index
        # still addresses the original source even when UTF-8 byte widths differ.
        parse_text = text if parse_text is None else parse_text
        if len(parse_text) != len(text):
            raise ValueError("structural source must preserve character offsets")
        self.data = parse_text.encode("utf-8", "replace")
        self.offsets = [0] * (len(self.data) + 1)
        byte = 0
        for index, char in enumerate(parse_text):
            self.offsets[byte] = index
            byte += len(char.encode("utf-8", "replace"))
            self.offsets[byte] = index + 1

    def char(self, byte: int) -> int:
        return self.offsets[max(0, min(byte, len(self.data)))]


def _token_at(tokens, offset: int):
    for i, tok in enumerate(tokens):
        if tok.end > offset:
            return i
    return len(tokens)


def _raw_declarator_name(tokens, declarator, source_map: _SourceMap | None = None) -> str:
    """Read the identifier immediately before the parameter list.

    This is deliberately independent of tree-sitter's sometimes misleading
    identifier field in an ERROR node (for example ``PUBLIC hread(...)``).
    """
    function_node = _function_declarator(declarator) or declarator
    tree_name = _tree_name(function_node.child_by_field_name("declarator") or function_node)
    if tree_name and ("operator" in tree_name or tree_name.startswith("~")):
        # Operator and destructor tokens are not ordinary identifiers immediately
        # before the parameter list.
        return tree_name
    params = _parameter_list(function_node)
    if params is None:
        return ""
    params_start = source_map.char(params.start_byte) if source_map else params.start_byte
    open_idx = _token_at(tokens, params_start)
    while open_idx < len(tokens) and tokens[open_idx].value != "(":
        open_idx += 1
    if open_idx <= 0 or open_idx >= len(tokens):
        return ""
    name_idx = open_idx - 1
    while name_idx >= 0 and tokens[name_idx].kind == "preproc":
        name_idx -= 1
    if name_idx < 0 or tokens[name_idx].kind != "identifier":
        return ""
    raw = tokens[name_idx].value
    if raw in _CONTROL or raw.casefold() in _ANNOTATION_WORDS:
        return ""
    # Preserve a C++ qualified name only when its final component agrees with
    # the source token; otherwise use the source token itself.
    if tree_name and tree_name.split("::")[-1].lstrip("~") == raw.lstrip("~"):
        return tree_name
    return raw


def _nested_declarator(node) -> bool:
    parent = node.parent
    if parent is not None and parent.type == "function_definition":
        return False  # direct declarator of this function
    while parent is not None:
        if parent.type in ("compound_statement", "parameter_list", "argument_list",
                           "call_expression", "initializer", "array_declarator",
                           "function_definition"):
            return True
        parent = parent.parent
    return False


def _previous_declaration_start(tokens, name_idx: int) -> int:
    i = name_idx - 1
    while i >= 0:
        tok = tokens[i]
        if tok.kind == "preproc":
            i -= 1
            continue
        if tok.value in (";", "{", "}"):
            return i + 1
        i -= 1
    return 0


def _existing_definition(existing: list[Symbol], rel_path: str, name: str,
                         line: int) -> bool:
    # ``line_start`` includes a return type on a preceding physical line;
    # ``line`` here is the declarator name's line. Compare the complete source
    # range so split K&R declarations are not emitted once by each parser.
    return any(sym.file == rel_path and sym.name == name and sym.is_definition
               and sym.line_start <= line <= sym.line_end for sym in existing)


def _make_symbol(rel_path: str, text: str, language: Language, tokens,
                 declarator, name: str, start_idx: int, body_open_idx: int,
                 body_close_idx: int, definition_end: int, line_end: int,
                 existing: list[Symbol], degraded: bool = False,
                 source_map: _SourceMap | None = None) -> Symbol | None:
    if not name or name in _CONTROL or name.casefold() in _ANNOTATION_WORDS:
        return None
    if language == Language.C and name == "function":
        # A common word in legacy specification prose, not a C identifier
        # worth promoting from an error-recovery tree.
        return None
    if language == Language.C and re.search(
            rf"(?m)^\s*#\s*define\s+{re.escape(name)}\s*\(", text):
        # Function-like macro invocations in declarations (for example
        # BASED_ON_LP(x)) are not function definitions.
        return None
    if language == Language.C and not re.fullmatch(r"[A-Za-z_@][\w@]*", name):
        return None
    # Find the actual name token again for conditions and qualified names.
    function_node = _function_declarator(declarator) or declarator
    params = _parameter_list(function_node)
    params_start = source_map.char(params.start_byte) if params is not None and source_map else (params.start_byte if params is not None else body_open_idx)
    params_end = source_map.char(params.end_byte) if params is not None and source_map else (params.end_byte if params is not None else body_open_idx)
    open_idx = _token_at(tokens, params_start) if params is not None else body_open_idx
    while open_idx < len(tokens) and tokens[open_idx].value != "(":
        open_idx += 1
    name_idx = open_idx - 1
    while name_idx >= 0 and tokens[name_idx].kind == "preproc":
        name_idx -= 1
    if name_idx < 0:
        return None
    name_node = function_node.child_by_field_name("declarator")
    if name_node is not None and ("operator" in name or "::" in name or name.startswith("~")):
        name_start = source_map.char(name_node.start_byte) if source_map else name_node.start_byte
    else:
        name_start = tokens[name_idx].start
    line = tokens[name_idx].line
    if _existing_definition(existing, rel_path, name.split("::")[-1].lstrip("~"), line):
        return None

    while start_idx < name_idx and tokens[start_idx].kind == "preproc":
        start_idx += 1
    if start_idx >= name_idx:
        start_idx = name_idx
    start = tokens[start_idx].start
    # Conventional tree-sitter parents provide a reliable declaration start,
    # including a return type on the preceding physical line.
    if declarator.parent is not None and declarator.parent.type == "function_definition":
        parent_start = source_map.char(declarator.parent.start_byte) if source_map else declarator.parent.start_byte
        if parent_start <= name_start and parent_start >= 0:
            start = parent_start
            start_line = declarator.parent.start_point.row + 1
        else:
            start_line = tokens[start_idx].line
    else:
        start_line = tokens[start_idx].line
    signature_end = params_end if params is not None else (source_map.char(declarator.end_byte) if source_map else declarator.end_byte)
    signature = _normalise(text[start:signature_end])
    definition = text[start:definition_end]
    param_text = text[params_start + 1:params_end - 1] if params is not None else ""
    raw_params = _split_params(param_text)
    knr = any(re.fullmatch(r"[A-Za-z_]\w*", p.strip()) and p.strip() not in _TYPE_WORDS
              for p in raw_params)
    params_parsed = _extract_params(param_text, knr=knr)
    prefix = _normalise(text[start:name_start])
    prefix_values = [t.value for t in tokens[start_idx:name_idx + 1] if t.start < name_start]
    linkage = "static" if "static" in prefix_values else "global"
    if "inline" in prefix_values or "__inline" in prefix_values:
        kind = SymbolKind.INLINE_FUNCTION
    elif linkage == "static":
        kind = SymbolKind.STATIC_FUNCTION
    else:
        kind = SymbolKind.FUNCTION
    if name.startswith("~"):
        kind = SymbolKind.DESTRUCTOR
    elif "operator" in name:
        kind = SymbolKind.OPERATOR
    elif "::" in name:
        kind = SymbolKind.METHOD
    sid = stable_symbol_id(name, rel_path, signature)
    return Symbol(
        id=sid, name=name.split("::")[-1].lstrip("~"), kind=kind, language=language,
        file=rel_path, line_start=start_line, line_end=line_end,
        dialect="tree-sitter degraded recovery" if degraded else "tree-sitter",
        signature=signature, definition=definition,
        namespace=name.rsplit("::", 1)[0] if "::" in name else "",
        linkage=linkage, params=params_parsed, return_type=prefix, comments="",
        conditions=list(tokens[name_idx].cond), source_hash=short_hash(definition),
        qualified_name=name, is_definition=True, external=False,
    )


def recover_c_symbols(rel_path: str, text: str, language: Language,
                      existing: list[Symbol]) -> list[Symbol]:
    """Recover explicit definitions from tree-sitter's error-tolerant tree."""
    ts_language = _language_for(language)
    if ts_language is None:
        return []
    structural_text = structural_c_source(text)
    try:
        parser = Parser()
        parser.language = ts_language
        root = parser.parse(structural_text.encode("utf-8", "replace")).root_node
    except Exception:
        return []
    tokens = tokenize_c(text)
    source_map = _SourceMap(text, structural_text)
    # Keep recovery side-effect free. The indexer adds the returned symbols to
    # its own list; mutating ``existing`` here would duplicate every recovery.
    known = list(existing)
    # Use the independent, conservative declarator candidate set as a guard.
    # This prevents error-recovery nodes for calls/macros inside a function from
    # becoming top-level documentation pages. The import is local to avoid a
    # module cycle when the independent counter gains native backends.
    try:
        from .independent import _c_candidates
    except ImportError:  # pragma: no cover
        from independent import _c_candidates
    allowed = _c_candidates(Path(rel_path), rel_path, text)
    candidates = []
    function_starts: list[int] = []

    def collect(node):
        if node.type == "function_definition":
            function_starts.append(node.start_byte)
            declarator = node.child_by_field_name("declarator")
            body = node.child_by_field_name("body")
            if declarator is not None and body is not None and body.type == "compound_statement":
                candidates.append((declarator, body, True))
        elif node.type == "function_declarator" and node.parent is not None and node.parent.type == "ERROR":
            for sibling in node.parent.children:
                if sibling.type == "{" and sibling.start_byte >= node.end_byte:
                    candidates.append((node, sibling, False))
                    break
        for child in node.children:
            collect(child)

    collect(root)
    function_starts.sort()
    result: list[Symbol] = []
    seen: set[tuple] = set()
    for declarator, body, conventional in candidates:
        if _nested_declarator(declarator):
            continue
        name = _raw_declarator_name(tokens, declarator, source_map)
        if not name:
            continue
        params = _parameter_list(declarator)
        if params is None:
            continue
        params_start = source_map.char(params.start_byte)
        name_line = tokens[max(0, _token_at(tokens, params_start) - 1)].line
        if not conventional and not any(
                c["name"] == name.split("::")[-1].lstrip("~")
                and abs(c["line"] - name_line) <= 2 for c in allowed):
            # Error-recovery nodes are much less reliable than explicit
            # function_definition nodes. Require the independent declarator
            # evidence for those, but do not reject valid definitions merely
            # because an earlier malformed body skewed lexical brace depths.
            continue
        body_start = source_map.char(body.start_byte)
        body_end = source_map.char(body.end_byte)
        open_idx = _token_at(tokens, body_start)
        while open_idx < len(tokens) and tokens[open_idx].value != "{":
            open_idx += 1
        if open_idx >= len(tokens):
            continue
        close_idx = -1
        definition_end = body_end if conventional else -1
        line_end = body.end_point.row + 1 if conventional else 0
        degraded = False
        if conventional:
            # The tree-sitter body node is authoritative even when another
            # lexical brace elsewhere in a legacy file is unbalanced.  Error
            # recovery can include a trailing preprocessor directive in the
            # node, so ``end_byte - 1`` is not necessarily the closing brace.
            # Use the last closing brace inside the authoritative body range.
            body_start_char = source_map.char(body.start_byte)
            body_end_char = source_map.char(body.end_byte)
            body_closes = [i for i, tok in enumerate(tokens)
                           if tok.value == "}" and tok.start >= body_start_char
                           and tok.end <= body_end_char]
            if body_closes:
                close_idx = body_closes[-1]
                definition_end = tokens[close_idx].end
                line_end = tokens[close_idx].line
            else:
                close_idx = _matching(tokens, open_idx, "{", "}")
                if close_idx < 0:
                    continue
                definition_end = tokens[close_idx].end
                line_end = tokens[close_idx].line
        else:
            close_idx = _matching(tokens, open_idx, "{", "}")
            if close_idx < 0:
                # Bound an unterminated error node at the next explicit
                # function definition; never silently consume the whole corpus.
                later = [x for x in function_starts if x > body.start_byte]
                boundary = min(later) if later else len(source_map.data)
                boundary_char = source_map.char(boundary)
                # Use the last closing brace before that boundary as the
                # definition end. This excludes the next function's header and
                # avoids including unrelated trailing source in the page.
                preceding_closes = [i for i, tok in enumerate(tokens)
                                    if tok.value == "}" and tok.start < boundary_char
                                    and tok.start > body_start]
                if preceding_closes:
                    close_idx = preceding_closes[-1]
                    definition_end = tokens[close_idx].end
                    line_end = tokens[close_idx].line
                else:
                    definition_end = boundary_char
                    line_end = text.count("\n", 0, definition_end) + 1
                degraded = True
            else:
                definition_end = tokens[close_idx].end
                line_end = tokens[close_idx].line
        name_idx = max(0, _token_at(tokens, params_start) - 1)
        start_idx = _previous_declaration_start(tokens, name_idx)
        key = (name, start_idx, open_idx, definition_end)
        if key in seen:
            continue
        seen.add(key)
        sym = _make_symbol(rel_path, text, language, tokens, declarator, name,
                           start_idx, open_idx, close_idx, definition_end,
                           line_end, known, degraded, source_map)
        if sym is not None:
            result.append(sym)
            known.append(sym)
    return result


def independent_tree_sitter_definitions(rel_path: str, text: str,
                                        language: Language) -> list[dict]:
    """Return conventional tree-sitter definitions for independent validation."""
    ts_language = _language_for(language)
    if ts_language is None:
        return []
    structural_text = structural_c_source(text)
    parser = Parser()
    parser.language = ts_language
    root = parser.parse(structural_text.encode("utf-8", "replace")).root_node
    source_map = _SourceMap(text, structural_text)
    tokens = tokenize_c(text)
    result: list[dict] = []

    def walk(node):
        if node.type == "function_definition":
            declarator = node.child_by_field_name("declarator")
            name = _raw_declarator_name(tokens, declarator, source_map) if declarator else ""
            if name and name.casefold() not in _CONTROL:
                result.append({"file": rel_path, "name": name,
                               "line": node.start_point.row + 1,
                               "language": language.value,
                               "counter": "tree-sitter"})
        for child in node.children:
            walk(child)

    walk(root)
    return result
