"""C/C++ parsing.

Primary: tree-sitter (C and, when installed, C++ grammars) — parses inactive
``#ifdef`` branches textually and handles K&R definitions. Fallback: a stdlib
regex/brace-matching parser used when tree-sitter is unavailable. Both fill
the same Symbol/FileFacts model. Note the historic sources are 16-bit MS C
(``FAR PASCAL`` etc.); tree-sitter tolerates these spellings.
"""
from __future__ import annotations

import re
from pathlib import Path

from .models import FileFacts, Parameter, Symbol
from .util import clean_comment, read_source

KEYWORDS_NOT_FUNCTIONS = {
    "if", "for", "while", "switch", "return", "sizeof", "do", "else",
    "catch", "new", "delete", "case",
}


def preproc_at(lines: list[str], target_line: int) -> list[str]:
    """Preprocessor condition stack enclosing a 1-based line number."""
    stack: list[str] = []
    result: list[str] = []
    for idx, line in enumerate(lines, start=1):
        if idx == target_line:
            result = list(stack)
            break
        m = re.match(r"\s*#\s*(ifdef|ifndef|if|elif|else|endif)\b\s*(.*)", line)
        if not m:
            continue
        directive, rest = m.group(1), m.group(2).strip()
        if directive in ("ifdef", "ifndef", "if"):
            stack.append(f"#{directive} {rest}".strip())
        elif directive in ("elif", "else"):
            if stack:
                stack[-1] = f"{stack[-1]} / #{directive} {rest}".strip()
        elif directive == "endif":
            if stack:
                stack.pop()
    return result


def module_for(rel_path: str, base: str) -> str:
    rel = Path(rel_path)
    parts = rel.parts
    if base:
        base_parts = Path(base).parts
        # rel == base/.../file : module is the component after the base path
        if parts[:len(base_parts)] == base_parts and len(parts) > len(base_parts):
            return parts[len(base_parts)].lower() if len(parts) > len(base_parts) + 1 else base_parts[-1].lower()
        if len(parts) == len(base_parts):
            return base_parts[-1].lower()
        # base given as a bare name (e.g. in tests): component after it
        if base_parts[-1] in parts:
            idx = parts.index(base_parts[-1])
            if idx + 1 < len(parts) - 0 and idx + 2 <= len(parts):
                return parts[idx + 1].lower() if idx + 1 < len(parts) else base_parts[-1].lower()
        return base_parts[-1].lower()
    if len(parts) > 1:
        return parts[0].lower()
    return "root"


# --------------------------------------------------------------------------
# tree-sitter pass
# --------------------------------------------------------------------------

def _ts_language(ext: str):
    try:
        from tree_sitter import Language
    except ImportError:
        return None
    if ext in {".cpp", ".cc", ".cxx", ".hpp", ".hh", ".hxx", ".inl", ".ipp"}:
        try:
            import tree_sitter_cpp

            return Language(tree_sitter_cpp.language())
        except ImportError:
            pass
    try:
        import tree_sitter_c

        return Language(tree_sitter_c.language())
    except ImportError:
        return None


def _node_text(src: str, node) -> str:
    return src.encode("latin-1")[node.start_byte:node.end_byte].decode("latin-1")


def _flatten(text: str) -> str:
    return " ".join(text.split())


def _declarator_name(node):
    """Deepest identifier/qualified name of a declarator subtree."""
    if node is None:
        return "", None, ""
    if node.type in ("identifier", "destructor_name", "field_identifier"):
        return _node_text_cached(node), node, ""
    if node.type == "qualified_identifier":
        name_node = node.child_by_field_name("name")
        scope = node.child_by_field_name("scope")
        name = _declarator_name(name_node)[0] if name_node else ""
        cls = _node_text_cached(scope) if scope else ""
        return name, name_node, cls
    # walk children left-to-right preferring declarator-shaped children
    for child in node.children:
        if child.type in ("function_declarator", "pointer_declarator",
                          "parenthesized_declarator", "array_declarator",
                          "reference_declarator", "init_declarator"):
            name, name_node, cls = _declarator_name(child)
            if name:
                return name, name_node, cls
    for child in node.children:
        name, name_node, cls = _declarator_name(child)
        if name and child.type in ("identifier", "qualified_identifier", "template_identifier", "field_identifier"):
            return name or _node_text_cached(child), name_node, cls
    return "", None, ""


_SRC_CACHE: dict = {}


def _node_text_cached(node) -> str:
    return _SRC_CACHE["src"].encode("latin-1")[node.start_byte:node.end_byte].decode("latin-1")


def _function_declarator(node):
    """Find direct function_declarator under a declarator node."""
    if node is None:
        return None
    if node.type == "function_declarator":
        return node
    if node.type in ("pointer_declarator", "reference_declarator", "parenthesized_declarator"):
        inner = node.child_by_field_name("declarator") or (node.children[-1] if node.children else None)
        found = _function_declarator(inner)
        return found
    return None


def _params_from_list(param_list, src: str, kr_types: dict) -> list[Parameter]:
    params: list[Parameter] = []
    if param_list is None:
        return params
    for child in param_list.children:
        if child.type == "parameter_declaration":
            type_node = child.child_by_field_name("type")
            decl = child.child_by_field_name("declarator")
            ptype = _node_text_cached(type_node) if type_node else ""
            name = _declarator_name(decl)[0] if decl else ""
            raw = _flatten(_node_text_cached(child))
            if not name and ptype:
                # e.g. unnamed parameter: type only
                params.append(Parameter(name="", type=ptype.strip(), raw=raw))
            else:
                params.append(Parameter(name=name, type=ptype.strip(), raw=raw))
        elif child.type in ("identifier", "qualified_identifier"):
            name = _node_text_cached(child)
            params.append(Parameter(name=name, type=kr_types.get(name, ""), raw=name))
        elif child.type in ("variadic_parameter", "..."):
            params.append(Parameter(name="...", type="", raw="..."))
    return params


def _preceding_comment(parent, index: int) -> str:
    parts = []
    j = index - 1
    while j >= 0 and parent.children[j].type == "comment":
        parts.append(_node_text_cached(parent.children[j]))
        j -= 1
    parts.reverse()
    return clean_comment("\n".join(parts)) if parts else ""


def parse_with_tree_sitter(path: Path, rel: str, module: str, language: str):
    lang = _ts_language(path.suffix.lower())
    if lang is None:
        return None
    from tree_sitter import Parser

    src = read_source(path)
    _SRC_CACHE.clear()
    _SRC_CACHE["src"] = src
    lines = src.splitlines()
    parser = Parser(lang)
    tree = parser.parse(src.encode("latin-1"))
    symbols: list[Symbol] = []
    facts = FileFacts(path=rel, language=language, parse_method="tree-sitter")
    is_header = path.suffix.lower() in {".h", ".hh", ".hpp", ".hxx", ".inl", ".ipp"}

    def facts_walk(node, inside_function=False):
        if node.type in ("struct_specifier", "union_specifier", "enum_specifier"):
            name_node = node.child_by_field_name("name")
            if name_node:
                target = {"enum_specifier": facts.enums, "struct_specifier": facts.structs}.get(node.type, facts.structs)
                nm = _node_text_cached(name_node)
                if nm and nm not in target:
                    target.append(nm)
        for c in node.children:
            facts_walk(c, inside_function or node.type == "function_definition")

    facts_walk(tree.root_node)

    def walk(node, class_chain=(), namespace=""):
        for idx, child in enumerate(node.children):
            ctype = child.type
            if ctype == "comment":
                continue
            if ctype in ("class_specifier", "struct_specifier") and node.type != "declaration":
                nm = child.child_by_field_name("name")
                cname = _node_text_cached(nm) if nm else ""
                walk(child, class_chain + ((cname,) if cname else ()), namespace)
                continue
            if ctype == "namespace_definition":
                nm = child.child_by_field_name("name")
                walk(child, class_chain, _node_text_cached(nm) if nm else namespace)
                continue
            if ctype == "template_declaration":
                walk(child, class_chain, namespace)
                continue
            if ctype == "function_definition":
                handle_function(child, node, idx, class_chain, namespace)
                continue
            if ctype == "declaration" and not is_in_function(node):
                handle_declaration(child, node, idx, class_chain, namespace)
                continue
            if ctype == "lambda_expression":
                handle_lambda(child)
                continue
            walk(child, class_chain, namespace)

    def is_in_function(node) -> bool:
        return node.type == "compound_statement"

    def handle_lambda(node):
        start = node.start_point[0] + 1
        end = node.end_point[0] + 1
        symbols.append(Symbol(
            name="<lambda>", qualified_name="<lambda>",
            signature=_flatten(_node_text_cached(node))[:200],
            file=rel, start_line=start, end_line=end, language=language,
            module=module, kind="lambda",
            definition=_node_text_cached(node),
            preproc=preproc_at(lines, start),
        ))

    def handle_function(node, parent, idx, class_chain, namespace):
        declarator = node.child_by_field_name("declarator")
        fndecl = _function_declarator(declarator)
        name, name_node, cls = _declarator_name(declarator)
        if not name:
            return
        type_node = node.child_by_field_name("type")
        ret = _flatten(_node_text_cached(type_node)) if type_node else ""
        # K&R parameter declarations sit between declarator and body.
        kr_types = {}
        for ch in node.children:
            if ch.type == "parameter_declaration":
                dn = ch.child_by_field_name("declarator")
                tn = ch.child_by_field_name("type")
                nm = _declarator_name(dn)[0] if dn else ""
                if nm and tn:
                    kr_types[nm] = _flatten(_node_text_cached(tn))
        plist = fndecl.child_by_field_name("parameters") if fndecl else None
        params = _params_from_list(plist, src, kr_types)
        body = node.child_by_field_name("body")
        sig_end = body.start_byte if body else node.end_byte
        src_bytes = src.encode("latin-1")
        # Error-recovery quirk: with spellings like "VOID PASCAL far Foo(...)"
        # the grammar starts function_definition at "PASCAL" (the leading
        # return type becomes a stray preceding declaration and "far" lands
        # in an ERROR child). If only type-like tokens precede the node on
        # its starting line, extend the effective start to the first token
        # so the definition, signature and return type stay verbatim.
        eff_start = node.start_byte
        line_start = src_bytes.rfind(b"\n", 0, node.start_byte) + 1
        prefix = src_bytes[line_start:node.start_byte].decode("latin-1")
        if prefix.strip() and re.fullmatch(r"[\w\s\*]*", prefix):
            eff_start = line_start + (len(prefix) - len(prefix.lstrip()))
            if name_node is not None and name_node.start_byte > eff_start:
                ret = _flatten(src_bytes[eff_start:name_node.start_byte].decode("latin-1"))
        full = src_bytes[eff_start:node.end_byte].decode("latin-1")
        signature = _flatten(src_bytes[eff_start:sig_end].decode("latin-1"))
        prefix = signature
        linkage = "static (internal linkage)" if re.search(r"\bstatic\b", prefix.split("(")[0]) else "external linkage"
        if re.search(r"\binline\b", prefix.split("(")[0]):
            linkage += ", inline"
        class_name = "::".join(cls.split("::")) if cls else (class_chain[-1] if class_chain else "")
        qual = name
        if class_name:
            qual = f"{class_name}::{name}"
        if namespace:
            qual = f"{namespace}::{qual}"
        symbols.append(Symbol(
            name=name, qualified_name=qual, signature=signature,
            file=rel, start_line=node.start_point[0] + 1,
            end_line=node.end_point[0] + 1, language=language, module=module,
            kind="method" if class_name else "function",
            return_type=ret, linkage=linkage, namespace=namespace,
            class_name=class_name, params=params, definition=full,
            comment=_preceding_comment(parent, idx),
            preproc=preproc_at(lines, node.start_point[0] + 1),
        ))
        # lambdas inside this body
        def inner(n):
            for c in n.children:
                if c.type == "lambda_expression":
                    handle_lambda(c)
                else:
                    inner(c)
        if body:
            inner(body)

    def handle_declaration(node, parent, idx, class_chain, namespace):
        declarator = node.child_by_field_name("declarator")
        if declarator is None:
            # could be a struct/class definition: recurse for methods/protos.
            walk(node, class_chain, namespace)
            return
        fndecl = _function_declarator(declarator)
        if fndecl is not None and declarator.type == "function_declarator":
            name, _nn, cls = _declarator_name(declarator)
            if not name or name in KEYWORDS_NOT_FUNCTIONS:
                return
            type_node = node.child_by_field_name("type")
            ret = _flatten(_node_text_cached(type_node)) if type_node else ""
            plist = fndecl.child_by_field_name("parameters") if fndecl else None
            params = _params_from_list(plist, src, {})
            signature = _flatten(_node_text_cached(node)).rstrip(";").strip()
            class_name = cls or (class_chain[-1] if class_chain else "")
            qual = f"{class_name}::{name}" if class_name else name
            if namespace:
                qual = f"{namespace}::{qual}"
            symbols.append(Symbol(
                name=name, qualified_name=qual, signature=signature,
                file=rel, start_line=node.start_point[0] + 1,
                end_line=node.end_point[0] + 1, language=language, module=module,
                kind="prototype", return_type=ret,
                linkage="external (prototype, no definition in this file)",
                namespace=namespace, class_name=class_name, params=params,
                definition=_node_text_cached(node),
                comment=_preceding_comment(parent, idx),
                preproc=preproc_at(lines, node.start_point[0] + 1),
            ))
            return
        # non-function declaration: record a global name when plausible
        nm, _nn, _cls = _declarator_name(declarator)
        if nm:
            entry = {"name": nm, "line": node.start_point[0] + 1,
                     "declaration": _flatten(_node_text_cached(node))[:160]}
            if not any(g["name"] == nm and g["line"] == entry["line"] for g in facts.globals):
                facts.globals.append(entry)
        walk(node, class_chain, namespace)

    walk(tree.root_node)
    # macros from raw lines (tree-sitter has preproc nodes; regex is simpler)
    facts.macros = _extract_macros(lines)
    # file header comment: first comment block in file
    facts.comments_header = _first_comment(lines)
    symbols.sort(key=lambda s: (s.start_line, s.name))
    return symbols, facts


def _first_comment(lines: list[str]) -> str:
    joined = "\n".join(lines[:60])
    m = re.search(r"/\*.*?\*/", joined, re.S)
    if m:
        return clean_comment(m.group(0))[:500]
    m = re.search(r"^\s*;(.*)$", joined, re.M)
    return clean_comment(m.group(1))[:500] if m else ""


def _extract_macros(lines: list[str]) -> list[dict]:
    out = []
    for i, line in enumerate(lines, start=1):
        m = re.match(r"\s*#\s*define\s+([A-Za-z_]\w*)(\([^)]*\))?\s+(.*\S)\s*$", line)
        if m:
            out.append({"name": m.group(1), "line": i, "replacement": m.group(3).strip()[:200]})
    return out


# --------------------------------------------------------------------------
# regex / brace-matching fallback parser
# --------------------------------------------------------------------------

def _mask_comments_strings(text: str) -> str:
    out = list(text)
    i, n = 0, len(text)
    state = None  # None | 'line' | 'block' | 'str' | 'chr'
    while i < n:
        ch = text[i]
        nxt = text[i + 1] if i + 1 < n else ""
        if state is None:
            if ch == "/" and nxt == "/":
                state = "line"; out[i] = out[i + 1] = " "; i += 2; continue
            if ch == "/" and nxt == "*":
                state = "block"; out[i] = out[i + 1] = " "; i += 2; continue
            if ch == '"':
                state = "str"; out[i] = " "; i += 1; continue
            if ch == "'":
                state = "chr"; out[i] = " "; i += 1; continue
            i += 1
        elif state == "line":
            if ch == "\n":
                state = None
            else:
                out[i] = " "
            i += 1
        elif state == "block":
            if ch == "*" and nxt == "/":
                out[i] = out[i + 1] = " "; i += 2; state = None; continue
            if ch != "\n":
                out[i] = " "
            i += 1
        elif state in ("str", "chr"):
            quote = '"' if state == "str" else "'"
            if ch == "\\":
                out[i] = " "
                if i + 1 < n and text[i + 1] != "\n":
                    out[i + 1] = " "
                i += 2; continue
            if ch == quote:
                out[i] = " "; state = None; i += 1; continue
            if ch != "\n":
                out[i] = " "
            i += 1
    return "".join(out)


def _balanced(text: str, open_idx: int, oc: str, cc: str) -> int:
    depth = 0
    for i in range(open_idx, len(text)):
        if text[i] == oc:
            depth += 1
        elif text[i] == cc:
            depth -= 1
            if depth == 0:
                return i
    return -1


def _parse_params_fallback(param_text: str) -> list[Parameter]:
    text = param_text.strip()
    if not text or text == "void":
        return [Parameter(name="", type="void", raw="void")] if text == "void" else []
    parts, depth, cur = [], 0, ""
    for ch in text:
        if ch in "([{":
            depth += 1
        elif ch in ")]}":
            depth -= 1
        if ch == "," and depth == 0:
            parts.append(cur); cur = ""
        else:
            cur += ch
    if cur.strip():
        parts.append(cur)
    params = []
    for part in parts:
        raw = " ".join(part.split())
        idents = re.findall(r"[A-Za-z_]\w*", raw)
        name = idents[-1] if idents and len(idents) > 1 else (raw if re.fullmatch(r"[A-Za-z_]\w*", raw) else "")
        ptype = raw[: raw.rfind(name)].strip(" *") if name and name in raw else ""
        params.append(Parameter(name=name, type=ptype, raw=raw))
    return params


def parse_fallback(path: Path, rel: str, module: str, language: str):
    src = read_source(path)
    lines = src.splitlines()
    masked = _mask_comments_strings(src)
    # byte-offset per line for 1-based lookups
    line_starts = [0]
    for i, ch in enumerate(src):
        if ch == "\n":
            line_starts.append(i + 1)

    def line_of(pos: int) -> int:
        lo, hi = 0, len(line_starts) - 1
        while lo <= hi:
            mid = (lo + hi) // 2
            if line_starts[mid] <= pos:
                if mid + 1 >= len(line_starts) or line_starts[mid + 1] > pos:
                    return mid + 1
                lo = mid + 1
            else:
                hi = mid - 1
        return 1

    def depth_at(pos: int) -> int:
        depth = 0
        for ch in masked[:pos]:
            if ch == "{":
                depth += 1
            elif ch == "}":
                depth -= 1
        return depth

    symbols: list[Symbol] = []
    seen_brace_ranges = []
    ident_re = re.compile(r"\b([A-Za-z_~]\w*)\s*\(")
    for m in ident_re.finditer(masked):
        name = m.group(1)
        if name in KEYWORDS_NOT_FUNCTIONS:
            continue
        if depth_at(m.start()) != 0:
            continue
        open_paren = masked.index("(", m.start())
        close_paren = _balanced(masked, open_paren, "(", ")")
        if close_paren < 0:
            continue
        # scan ahead: skip whitespace and ';'-terminated K&R declarations
        j = close_paren + 1
        is_def = False
        while j < len(masked) and j - close_paren < 800:
            while j < len(masked) and masked[j] in " \t\r\n":
                j += 1
            if j < len(masked) and masked[j] == "{":
                is_def = True
                break
            semi = masked.find(";", j, close_paren + 801)
            brace = masked.find("{", j, close_paren + 801)
            if semi >= 0 and (brace < 0 or semi < brace) and "(" not in masked[j:semi]:
                j = semi + 1
                continue
            break
        if not is_def:
            continue
        end_brace = _balanced(masked, j, "{", "}")
        if end_brace < 0:
            continue
        if any(s <= m.start() <= e for s, e in seen_brace_ranges):
            continue
        seen_brace_ranges.append((m.start(), end_brace))
        # Declaration start: the name's line, extended upward over up to 5
        # genuine declarator-continuation lines (return type / storage class
        # on earlier lines). Blank lines, comment lines and preprocessor
        # directives stop the extension — a definition following an
        # "#ifdef" therefore starts at its own first line, while a macro
        # definition ("#define F(x) {") is rejected by the '#' check below.
        name_line = line_of(m.start())
        start_line_idx = name_line
        extended = 0
        for ln in range(name_line - 2, -1, -1):
            txt = lines[ln].strip()
            if (not txt or txt.startswith(("#", "/*", "*", "//"))
                    or txt.endswith(("*/", ";", "}"))):
                break
            start_line_idx = ln + 1
            extended += 1
            if extended >= 5:
                break
        first_line = lines[start_line_idx - 1]
        start = line_starts[start_line_idx - 1] + (len(first_line) - len(first_line.lstrip()))
        if "=" in masked[start:m.start()] or "#" in masked[start:m.start()]:
            continue
        sl, el = start_line_idx, line_of(end_brace)
        definition = src[start:end_brace + 1]
        signature = _flatten(src[start:j])
        params = _parse_params_fallback(src[open_paren + 1:close_paren])
        comment = ""
        for back in range(sl - 2, max(-1, sl - 12), -1):
            txt = lines[back].strip() if back < len(lines) else ""
            if txt.startswith(("/*", "*", "//")) or txt.endswith("*/"):
                comment = clean_comment("\n".join(lines[max(0, back - 0):sl - 1]))
                break
            if txt:
                break
        linkage = "static (internal linkage)" if re.search(r"\bstatic\b", signature.split("(")[0]) else "external linkage"
        symbols.append(Symbol(
            name=name, qualified_name=name, signature=signature, file=rel,
            start_line=sl, end_line=el, language=language, module=module,
            kind="function", linkage=linkage, params=params,
            definition=definition, comment=comment,
            preproc=preproc_at(lines, sl),
            return_type=_flatten(src[start:m.start()]).strip(),
        ))
    # prototypes (headers or .c) at depth 0 ending with ';', no body following
    is_header = path.suffix.lower() in {".h", ".hh", ".hpp", ".hxx"}
    if is_header:
        for m in ident_re.finditer(masked):
            name = m.group(1)
            if name in KEYWORDS_NOT_FUNCTIONS:
                continue
            if depth_at(m.start()) != 0:
                continue
            if any(s <= m.start() <= e for s, e in seen_brace_ranges):
                continue
            open_paren = masked.index("(", m.start())
            close_paren = _balanced(masked, open_paren, "(", ")")
            if close_paren < 0:
                continue
            rest = masked[close_paren + 1:close_paren + 40]
            if not re.match(r"\s*;", rest):
                continue
            prefix = src[max(0, m.start() - 200):m.start()]
            if "(*" in prefix.split(";")[-1]:
                continue
            k = m.start() - 1
            while k >= 0 and masked[k] not in ";}":
                k -= 1
            start = k + 1
            while start < m.start() and src[start] in " \t\r\n":
                start += 1
            sl, el = line_of(start), line_of(close_paren)
            if any(s.name == name and s.file == rel and abs(s.start_line - sl) < 3 for s in symbols):
                continue
            semi = masked.find(";", close_paren)
            decl_end = semi + 1 if semi > 0 else close_paren + 1
            symbols.append(Symbol(
                name=name, qualified_name=name,
                signature=_flatten(src[start:close_paren + 1]),
                file=rel, start_line=sl, end_line=line_of(decl_end - 1),
                language=language, module=module, kind="prototype",
                linkage="external (prototype, no definition in this file)",
                params=_parse_params_fallback(src[open_paren + 1:close_paren]),
                definition=src[start:decl_end],
                preproc=preproc_at(lines, sl),
                return_type=_flatten(src[start:m.start()]).strip(),
            ))
    facts = FileFacts(path=rel, language=language, parse_method="regex-fallback")
    facts.macros = _extract_macros(lines)
    facts.comments_header = _first_comment(lines)
    for mm in re.finditer(r"\b(?:struct|class)\s+([A-Za-z_]\w*)\s*(?::[^{;]*)?\{", src):
        if mm.group(1) not in facts.structs:
            facts.structs.append(mm.group(1))
    for mm in re.finditer(r"\benum\s+([A-Za-z_]\w*)\s*\{", src):
        if mm.group(1) not in facts.enums:
            facts.enums.append(mm.group(1))
    for i, line in enumerate(lines[:], start=1):
        gm = re.match(r"\s*(?:extern\s+)?[A-Za-z_][\w\s\*]*?\b([A-Za-z_]\w*)\s*(?:\[[^\]]*\]\s*)?(?:=|;)", line)
        if gm and depth_at(line_starts[i - 1]) == 0 and "(" not in line:
            facts.globals.append({"name": gm.group(1), "line": i,
                                  "declaration": line.strip()[:160]})
    symbols.sort(key=lambda s: (s.start_line, s.name))
    return symbols, facts


def parse_c_file(path: Path, rel: str, base: str):
    """Tree-sitter primary pass, regex fallback as a merging second pass.

    Tree-sitter occasionally loses synchronisation on historic macro-heavy
    files (everything after the error point vanishes); the brace-matching
    fallback still finds those definitions. Symbols only the fallback saw
    are kept and the file is marked degraded, never silently dropped. For
    C++ the fallback cannot see inside class bodies reliably, so the merge
    only adds fallback symbols whose name is entirely absent from the
    tree-sitter result for that file.
    """
    ext = path.suffix.lower()
    language = "C++" if ext in {".cpp", ".cc", ".cxx", ".hpp", ".hh", ".hxx", ".inl", ".ipp"} else "C"
    module = module_for(rel, base)
    result = parse_with_tree_sitter(path, rel, module, language)
    if result is None:
        return parse_fallback(path, rel, module, language)
    symbols, facts = result
    try:
        fb_symbols, fb_facts = parse_fallback(path, rel, module, language)
    except Exception:
        return symbols, facts
    added = []
    ts_names = {s.name.lower() for s in symbols}
    for fb in fb_symbols:
        if fb.kind == "lambda":
            continue
        matched = any(s.name.lower() == fb.name.lower()
                      and abs(s.start_line - fb.start_line) <= 4 for s in symbols)
        if matched:
            continue
        if language == "C++" and fb.name.lower() in ts_names:
            continue
        fb.degraded = True
        added.append(fb)
    if added:
        symbols = sorted(symbols + added, key=lambda s: (s.start_line, s.name))
        facts.degraded = True
        facts.parse_method = "tree-sitter+regex-fallback (merged)"
    # union of file facts
    seen_glob = {(g.get("name"), g.get("line")) for g in facts.globals}
    for g in fb_facts.globals:
        if (g.get("name"), g.get("line")) not in seen_glob:
            facts.globals.append(g)
            seen_glob.add((g.get("name"), g.get("line")))
    for s in fb_facts.structs:
        if s not in facts.structs:
            facts.structs.append(s)
    for s in fb_facts.enums:
        if s not in facts.enums:
            facts.enums.append(s)
    return symbols, facts
