"""tree-sitter front-end for C and C++.

Authoritative structural parse for every file: tree-sitter keeps parsing code
inside both branches of `#if`/`#ifdef`, so definitions hidden from the real
preprocessor still get indexed.  Produces `Symbol` records plus raw call sites.
"""
from __future__ import annotations

import re
from typing import Any

import tree_sitter_c
import tree_sitter_cpp
from tree_sitter import Language, Parser

from ..model import (
    CALLABLE_KINDS, CLASS, CONSTANT, CTOR, DTOR, ENUM, FUNCTION, GLOBAL, LAMBDA,
    MACRO, METHOD, OPERATOR, PROTOTYPE, STRUCT, TEMPLATE, TYPEDEF, UNION,
    AsmInfo, FileInfo, Param, Symbol,
)
from ..util import short_hash, source_hash
from .comments import leading_comment, module_header

_LANGS: dict[str, Language] = {
    "c": Language(tree_sitter_c.language()),
    "cpp": Language(tree_sitter_cpp.language()),
}
_PARSERS: dict[str, Parser] = {}

_STORAGE_KEYWORDS = {"static", "extern", "inline", "register", "_cdecl", "__cdecl", "far",
                     "near", "_far", "_near", "pascal", "PASCAL", "cdecl", "interrupt"}

_ASM_NODE_TYPES = {"gnu_asm_expression", "asm_statement", "gnu_asm_statement", "gnu_asm_output_operand_list"}


def _parser(lang: str) -> Parser:
    if lang not in _PARSERS:
        _PARSERS[lang] = Parser(_LANGS[lang])
    return _PARSERS[lang]


class TsResult:
    def __init__(self) -> None:
        self.symbols: list[Symbol] = []
        self.calls: list[dict[str, Any]] = []
        self.includes: list[str] = []
        self.error_nodes = 0
        self.has_error = False
        self.routine_notes: dict[str, str] = {}
        self.macros_used: dict[str, set[str]] = {}
        self.lambdas: list[dict[str, Any]] = []
        self.definitions: dict[str, Symbol] = {}


def _txt(src: bytes, node) -> str:
    return src[node.start_byte:node.end_byte].decode("latin-1")


_WRAPPERS = ("pointer_declarator", "parenthesized_declarator", "reference_declarator",
             "abstract_pointer_declarator", "attributed_declarator", "function_declarator",
             "array_declarator", "init_declarator")


def _inner_declarator(node):
    inner = node.child_by_field_name("declarator")
    if inner is not None:
        return inner
    for child in node.children:
        if child.type not in ("(", ")", "&", "*", "&&", ",", "const", "volatile"):
            if child.is_named:
                return child
    return None


def _find_name_node(node):
    """Descend a declarator chain to the identifier that names the symbol."""
    if node is None:
        return None
    t = node.type
    if t in ("identifier", "field_identifier", "type_identifier", "destructor_name",
             "operator_name", "qualified_identifier", "scoped_identifier", "statement_identifier"):
        return node
    if t in _WRAPPERS:
        inner = _inner_declarator(node)
        return _find_name_node(inner) if inner is not None else None
    for child in node.children:
        found = _find_name_node(child)
        if found is not None:
            return found
    return None


def _declarator_chain(node) -> list:
    """Return [outermost..innermost] declarator nodes."""
    chain = []
    cur = node
    while cur is not None:
        chain.append(cur)
        if cur.type in _WRAPPERS:
            cur = _inner_declarator(cur)
        else:
            break
    return chain


def _split_qualified(name: str) -> tuple[str, str]:
    if "::" in name:
        owner, _, base = name.rpartition("::")
        return owner, base
    return "", name


def _params_from_list(src: bytes, params_node) -> list[Param]:
    params: list[Param] = []
    if params_node is None:
        return params
    idx = 0
    for child in params_node.children:
        if child.type in (",", "(", ")"):
            continue
        if child.type == "comment":
            continue
        if child.type == "...":
            params.append(Param(name="...", type="variadic", index=idx))
            idx += 1
            continue
        if child.type in ("parameter_declaration", "optional_parameter_declaration"):
            type_node = child.child_by_field_name("type")
            decl = child.child_by_field_name("declarator")
            name = _txt(src, decl) if decl is not None else ""
            ptype = _txt(src, type_node) if type_node is not None else ""
            if decl is not None and not ptype:
                ptype = ""
            params.append(Param(name=name.strip() or f"arg{idx}", type=re.sub(r"\s+", " ", ptype).strip(), index=idx))
            idx += 1
            continue
        if child.type == "identifier":  # K&R style parameter name list
            params.append(Param(name=_txt(src, child), type="", index=idx))
            idx += 1
            continue
        # anything else (e.g. macro-ish junk) is kept verbatim
        params.append(Param(name=f"arg{idx}", type=_txt(src, child).strip(), index=idx))
        idx += 1
    return params


def _conditions(node) -> list[str]:
    conds: list[str] = []
    cur = node.parent
    while cur is not None:
        if cur.type in ("preproc_ifdef", "preproc_if", "preproc_elif", "preproc_else"):
            head = cur.children[0] if cur.children else None
            if cur.type == "preproc_else":
                conds.append("else branch")
            elif cur.type == "preproc_elif":
                conds.append(_txt_node(cur).strip())
            elif head is not None:
                conds.append(_txt_node(cur).strip())
        cur = cur.parent
    return list(reversed([c for c in conds if c]))


_SRC_FOR_COND: bytes = b""


def _txt_node(node) -> str:
    return _SRC_FOR_COND[node.start_byte:node.end_byte].decode("latin-1").split("\n")[0].strip()


def _lines_of(src: bytes, node) -> int:
    return node.end_point[0] - node.start_point[0] + 1


def _walk(node, depth=0):
    yield node, depth
    for child in node.children:
        yield from _walk(child, depth + 1)


_ASM_START_RE = re.compile(r"(?m)^[ \t]*(?:_asm|__asm|asm)\b[^\n{;]*\{")


def _mask_inline_asm(text: str) -> tuple[str, list[tuple[int, int]]]:
    """Blank out MS C inline-assembly blocks so the C grammar stays in sync.

    `_asm { push ds ... }` is not C; leaving it in place makes tree-sitter turn
    every instruction into a phantom declaration.  The block interior is
    replaced by spaces (newlines kept) so byte offsets, and therefore every
    line number, stay identical; the ranges are returned for reporting.
    """
    out = list(text)
    ranges: list[tuple[int, int]] = []
    for m in _ASM_START_RE.finditer(text):
        depth = 0
        i = m.end() - 1
        end = None
        while i < len(text):
            ch = text[i]
            if ch == "{":
                depth += 1
            elif ch == "}":
                depth -= 1
                if depth == 0:
                    end = i
                    break
            i += 1
        if end is None:
            continue
        for k in range(m.end(), end):
            if out[k] != "\n":
                out[k] = " "
        ranges.append((text.count("\n", 0, m.start()) + 1, text.count("\n", 0, end) + 1))
    return "".join(out), ranges


def parse(path: str, text: str, lang: str, module: str) -> tuple[TsResult, FileInfo]:
    """Parse one file; returns symbols/calls plus its FileInfo record."""
    global _SRC_FOR_COND
    res = TsResult()
    lines = text.splitlines()
    masked, asm_ranges = _mask_inline_asm(text) if lang == "c" else (text, [])
    src = masked.encode("latin-1", "replace")
    _SRC_FOR_COND = src
    info = FileInfo(path=path, lang=lang, module=module, module_slug="",
                    lines=len(lines), bytes=len(src), hash=short_hash(text, 16))
    res.routine_notes = module_header(lines)

    tree = _parser(lang).parse(src)
    root = tree.root_node
    res.has_error = root.has_error
    if root.has_error:
        res.error_nodes = sum(1 for n, _ in _walk(root) if n.type == "ERROR")

    # includes -----------------------------------------------------------
    for node, _ in _walk(root):
        if node.type == "preproc_include":
            path_node = node.child_by_field_name("path")
            if path_node is not None:
                res.includes.append(_txt(src, path_node).strip('"<>"'))

    # enclosing-symbol stack walk ---------------------------------------
    def enclosing_symbols(node) -> list[Symbol]:
        chain: list[Symbol] = []
        cur = node.parent
        while cur is not None:
            sid = id(cur)
            if sid in node_map:
                chain.append(node_map[sid])
            cur = cur.parent
        return chain

    node_map: dict[int, Symbol] = {}

    def make_id(kind: str, name: str, signature: str, p: str) -> str:
        return short_hash(f"{p}|{kind}|{name}|{signature}")

    def register(sym: Symbol, node) -> None:
        node_map[id(node)] = sym
        res.symbols.append(sym)
        if sym.defined:
            res.definitions[f"{sym.qualified}|{sym.signature}"] = sym

    def add_calls(node, owner: Symbol, macro: str = "") -> None:
        for sub, _ in _walk(node):
            if sub.type in _ASM_NODE_TYPES or "asm" in sub.type:
                owner.has_inline_asm = True
            if sub.type not in ("call_expression", "new_expression"):
                continue
            fn = sub.child_by_field_name("function") or (sub.children[0] if sub.children else None)
            if fn is None:
                continue
            raw = _txt(src, fn).strip()
            name = raw.split("(")[0].strip()
            name = re.sub(r"^(?:this->|::)", "", name)
            if not re.fullmatch(r"[A-Za-z_~][\w:.<>\-\>]*", name):
                continue
            base = name.split("::")[-1]
            if not re.fullmatch(r"[A-Za-z_~]\w*", base):
                base = re.split(r"[.\->]", base)[-1]
            indirect = fn.type in ("field_expression", "pointer_expression", "subscript_expression")
            res.calls.append({
                "from_id": owner.id if owner else "",
                "from_name": owner.qualified if owner else "",
                "name": base,
                "raw": name,
                "path": path,
                "line": sub.start_point[0] + 1,
                "col": sub.start_point[1],
                "indirect": indirect,
                "macro": macro,
            })

    # main structural pass ----------------------------------------------
    namespace_stack: list[str] = []

    def visit(node, owner: Symbol | None = None) -> None:
        t = node.type
        if t == "namespace_definition":
            name_node = node.child_by_field_name("name")
            inserted = False
            if name_node is not None:
                namespace_stack.append(_txt(src, name_node).strip())
                inserted = True
            for child in node.children:
                if child.type == "declaration_list":
                    for inner in child.children:
                        visit(inner, owner)
            if inserted:
                namespace_stack.pop()
            return
        if t == "function_definition":
            sym = _symbol_from_function(src, node, path, lang, lines, res, make_id)
            if sym is not None:
                if namespace_stack and not sym.namespace:
                    sym.namespace = "::".join(namespace_stack)
                    sym.qualified = f"{sym.namespace}::{sym.qualified}"
                    if sym.owner:
                        sym.owner = f"{sym.namespace}::{sym.owner}"
                register(sym, node)
                body = node.child_by_field_name("body")
                if body is not None:
                    # lambdas and calls live inside this function
                    for sub, _ in _walk(body):
                        if sub.type == "lambda_expression":
                            res.lambdas.append({"path": path, "line": sub.start_point[0] + 1,
                                                "owner": sym.qualified, "owner_id": sym.id})
                    add_calls(body, sym)
                return
        elif t == "declaration":
            decl = node.child_by_field_name("declarator")
            if decl is not None and _is_function_declarator(decl):
                sym = _symbol_from_prototype(src, node, decl, path, lang, lines, res, make_id)
                if sym is not None:
                    register(sym, node)
                return
            if owner is None:
                for sym in _globals_from_declaration(src, node, path, lang, res, make_id):
                    register(sym, node)
            return
        elif t in ("struct_specifier", "union_specifier", "enum_specifier", "class_specifier"):
            name_node = node.child_by_field_name("name")
            body = node.child_by_field_name("body")
            if name_node is not None and body is not None:
                kind = {"struct_specifier": STRUCT, "union_specifier": UNION,
                        "enum_specifier": ENUM, "class_specifier": CLASS}[t]
                name = _txt(src, name_node).strip()
                sig = _txt(src, node).split("{")[0].strip()
                declarations = sum(1 for c in body.children if c.type in
                                   ("field_declaration", "declaration", "enumerator"))
                sym = Symbol(
                    id=make_id(kind, name, sig, path), name=name, kind=kind, lang=lang,
                    path=path, line_start=node.start_point[0] + 1, line_end=node.end_point[0] + 1,
                    signature=re.sub(r"\s+", " ", sig), qualified=name, return_type="",
                    linkage="external", conditions=_conditions(node),
                    comment=leading_comment(lines, node.start_point[0], style="c"),
                    hash=source_hash(_txt(src, node))[:16], body_hash=short_hash(_txt(src, body), 16),
                    defined=True, parsed_by=["treesitter"],
                )
                sym.params = [Param(name=str(declarations), type="members", index=0)]
                register(sym, node)
                return
        elif t == "type_definition":
            decl = node.child_by_field_name("declarator")
            name_node = _find_name_node(decl) if decl is not None else None
            if name_node is not None:
                name = _txt(src, name_node).strip()
                sig = re.sub(r"\s+", " ", _txt(src, node)).strip()
                sym = Symbol(
                    id=make_id(TYPEDEF, name, sig, path), name=name, kind=TYPEDEF, lang=lang,
                    path=path, line_start=node.start_point[0] + 1, line_end=node.end_point[0] + 1,
                    signature=sig[:400], qualified=name, linkage="external",
                    conditions=_conditions(node), comment=leading_comment(lines, node.start_point[0], style="c"),
                    hash=source_hash(_txt(src, node))[:16], defined=True, parsed_by=["treesitter"],
                )
                register(sym, node)
            return
        elif t in ("preproc_def", "preproc_function_def"):
            name_node = node.child_by_field_name("name")
            value_node = node.child_by_field_name("value")
            if name_node is not None and t == "preproc_function_def":
                name = _txt(src, name_node).strip()
                value = _txt(src, value_node) if value_node is not None else ""
                plist = node.child_by_field_name("parameters")
                params: list[Param] = []
                if plist is not None:
                    for i, ch in enumerate(c for c in plist.children if c.type == "identifier"):
                        params.append(Param(name=_txt(src, ch), type="", index=i))
                sig = f"#define {name}({', '.join(p.name for p in params)})"
                sym = Symbol(
                    id=make_id(MACRO, name, sig, path), name=name, kind=MACRO, lang=lang,
                    path=path, line_start=node.start_point[0] + 1, line_end=node.end_point[0] + 1,
                    signature=sig, qualified=name, return_type="", params=params,
                    linkage="external", conditions=_conditions(node),
                    comment=leading_comment(lines, node.start_point[0], style="c"),
                    hash=source_hash(_txt(src, node))[:16], defined=True, parsed_by=["treesitter"],
                )
                register(sym, node)
            return

        for child in node.children:
            visit(child, owner)

    for child in root.children:
        visit(child, None)

    # rescue pass: definitions the grammar could not parse (16-bit `_based`
    # declarations, unbalanced #if blocks) are recovered line by line so that a
    # parse error never silently drops a function.
    if res.has_error and lang == "c":
        res.symbols[:] = [
            s for s in res.symbols
            if not (s.kind == GLOBAL and s.line_start <= len(lines)
                    and lines[s.line_start - 1][:1] in (" ", "\t"))
        ]
    _repair_names(res.symbols, make_id)
    for first, last in asm_ranges:
        for sym in res.symbols:
            if sym.line_start <= first <= sym.line_end:
                sym.has_inline_asm = True

    known = {(s.line_start, s.name) for s in res.symbols}
    for rescued in _rescue_definitions(src, lines, path, lang, known, make_id):
        register(rescued, _Rescue())

    # macro *invocations* (they carry cross-references to callees inside the macro)
    for node, _ in _walk(root):
        if node.type in ("call_expression",) and False:
            pass
        if node.type in ("preproc_call", "macro_invocation") if hasattr(node, "type") else False:
            pass

    return res, info


class _Rescue:
    """Stand-in node so rescued symbols do not collide in `node_map`."""


_C_DEF_LINE = re.compile(r"^([A-Za-z_][\w \t\*]*[ \t\*])([A-Za-z_]\w*)\s*\(([^;{]*)\)\s*$")


def _guess_name(sig: str, kind: str) -> str:
    """Recover the name of a declaration the grammar could not attach a declarator to.

    Old Microsoft C headers feed the parser `macros as types` (`extern FILE {…}
    _iob[…]`, `static MakeFilterString(int x)`, `typedef DWORD (FAR * P)()`), which
    yields a declarator with no text; the name is still visible in the signature.
    """
    text = re.sub(r"\s+", " ", sig.strip())
    if kind == TYPEDEF and text.startswith("typedef"):
        group = re.search(r"\(([^()]*)\)\s*\(", text)
        if group:
            ids = re.findall(r"[A-Za-z_]\w*", group.group(1))
            if ids:
                return ids[-1]
        ids = re.findall(r"[A-Za-z_]\w*", text[len("typedef"):])
        return ids[-1] if ids else ""
    head = text.split("{", 1)[0]
    m = re.search(r"([A-Za-z_]\w*)\s*\(", head)
    if m and m.group(1) not in {"if", "while", "for", "switch", "sizeof", "return"}:
        return m.group(1)
    return ""


_MS_KEYWORDS = {
    "NEAR", "FAR", "PASCAL", "CDECL", "WINAPI", "API", "LOADDS", "BASED", "CONV",
    "VOID", "WORD", "DWORD", "BYTE", "BOOL", "LONG", "INT", "CHAR", "UINT", "USHORT",
    "ULONG", "SHORT", "STATIC", "EXTERN", "REGISTER", "CONST", "STRUCT", "UNION",
    "ENUM", "TYPEDEF", "SIGNED", "UNSIGNED", "FLOAT", "DOUBLE", "GLOBAL", "LOCAL",
}


def _repair_names(symbols: list[Symbol], make_id) -> list[Symbol]:
    """Drop nameless symbols and re-attach names recovered from the signature."""
    out: list[Symbol] = []
    kept: list[Symbol] = []
    for sym in symbols:
        if sym.name.strip() and sym.name in _MS_KEYWORDS:
            guess = _guess_name(sym.signature, sym.kind)
            if guess and guess not in _MS_KEYWORDS:
                sym.name = guess
                sym.qualified = guess
                sym.id = make_id(sym.kind, guess, sym.signature, sym.path)
                kept.append(sym)
                out.append(sym)
            continue
        if sym.name.strip():
            kept.append(sym)
            continue
        guess = _guess_name(sym.signature, sym.kind)
        if not guess:
            continue
        sym.name = guess
        sym.qualified = f"{sym.qualified.rsplit('::', 1)[0]}::{guess}" if "::" in sym.qualified else guess
        sym.id = make_id(sym.kind, guess, sym.signature, sym.path)
        kept.append(sym)
        out.append(sym)
    symbols[:] = kept
    return out


def _rescue_definitions(src: bytes, lines: list[str], path: str, lang: str,
                        known: set[tuple[int, str]], make_id) -> list[Symbol]:
    out: list[Symbol] = []
    keyword_blacklist = {"if", "while", "for", "switch", "return", "sizeof", "do", "else", "case"}
    i = 0
    n = len(lines)
    while i < n:
        line = lines[i]
        if line.lstrip().startswith(("#", "/*", "*", "//", ";")) or not line.strip():
            i += 1
            continue
        m = _C_DEF_LINE.match(line.rstrip())
        if not m:
            i += 1
            continue
        name = m.group(2)
        if name in keyword_blacklist:
            i += 1
            continue
        # find the opening brace, skipping K&R parameter declarations and the
        # preprocessor lines that pepper this code base
        body_at = None
        k = i + 1
        limit = min(i + 60, n)
        while k < limit:
            stripped = lines[k].strip()
            if not stripped or stripped.startswith(("#", "/*", "*", "//")):
                k += 1
                continue
            if stripped.startswith("{"):
                body_at = k
                break
            if stripped.startswith("}") or (stripped.endswith(";") and "(" not in stripped):
                break
            k += 1
        if body_at is None:
            i += 1
            continue
        if any(line_no == i + 1 for line_no, _ in known):
            i += 1
            continue
        depth = 0
        end = None
        for k in range(body_at, min(n, body_at + 4000)):
            depth += lines[k].count("{") - lines[k].count("}")
            if depth <= 0 and k > body_at:
                end = k
                break
        if end is None:
            # unbalanced braces (broken #if region): end where the next
            # definition-looking line starts, never at end of file
            end = body_at
            for k in range(body_at + 1, min(n, body_at + 4000)):
                nxt = lines[k].rstrip()
                if _C_DEF_LINE.match(nxt) and k > body_at + 2:
                    end = k - 1
                    break
            else:
                end = min(n - 1, body_at + 200)
        params = _rescue_params(m.group(3))
        signature = re.sub(r"\s+", " ", line.strip())
        sym = Symbol(
            id=make_id(FUNCTION, name, signature, path), name=name, kind=FUNCTION, lang=lang,
            path=path, line_start=i + 1, line_end=end + 1, signature=signature[:600],
            qualified=name, return_type=m.group(1).strip(),
            params=params, linkage="internal" if re.search(r"\bstatic\b", line) else "external",
            comment=leading_comment(lines, i, style="c"),
            hash=source_hash("\n".join(lines[i:end + 1]))[:16], defined=True,
            parsed_by=["regex-rescue"],
        )
        out.append(sym)
        known.add((i + 1, name))
        i += 1
    return out


def _rescue_params(text: str) -> list[Param]:
    params: list[Param] = []
    if not text.strip() or text.strip() == "void":
        return params
    for idx, raw in enumerate(text.split(",")):
        part = raw.strip()
        if part == "...":
            params.append(Param(name="...", type="variadic", index=idx))
            continue
        m = re.search(r"([A-Za-z_]\w*)\s*(?:\[[^\]]*\])?\s*$", part)
        params.append(Param(name=m.group(1) if m else f"arg{idx}",
                            type=re.sub(r"\s+", " ", part[:m.start()]).strip() if m else part,
                            index=idx))
    return params


def _is_function_declarator(node) -> bool:
    cur = node
    while cur is not None:
        if cur.type == "function_declarator":
            return True
        if cur.type in _WRAPPERS:
            cur = _inner_declarator(cur)
        else:
            return False
    return False


def _symbol_from_function(src: bytes, node, path: str, lang: str, lines: list[str],
                          res: TsResult, make_id) -> Symbol | None:
    decl = node.child_by_field_name("declarator")
    if decl is None:
        return None
    name_node = _find_name_node(decl)
    if name_node is None:
        return None
    name = _txt(src, name_node).strip()
    owner, base = _split_qualified(name)
    ret_node = node.child_by_field_name("type")
    ret = re.sub(r"\s+", " ", _txt(src, ret_node)).strip() if ret_node is not None else ""
    # params
    fdecl = next((n for n in _declarator_chain(decl) if n.type == "function_declarator"), None)
    params = _params_from_list(src, fdecl.child_by_field_name("parameters") if fdecl else None)
    head = _txt(src, node).split("{")[0]
    signature = re.sub(r"\s+", " ", head).strip()
    if signature.endswith(")"):
        pass
    elif ")" in signature:
        signature = signature[: signature.rindex(")") + 1]
    storage = {ch.type for ch in node.children if ch.type in ("storage_class_specifier", "type_qualifier")}
    storage_text = " ".join(_txt(src, ch) for ch in node.children
                            if ch.type in ("storage_class_specifier", "type_qualifier")).lower()
    linkage = "internal" if "static" in storage_text.split() else "external"
    kind = FUNCTION
    if owner:
        kind = METHOD
    if base.startswith("~"):
        kind = DTOR
    elif base.startswith("operator"):
        kind = OPERATOR
    elif base == owner.split("::")[-1] and owner:
        kind = CTOR
    template_node = node.parent if node.parent is not None and node.parent.type == "template_declaration" else None
    if template_node is not None:
        kind = TEMPLATE
    sym = Symbol(
        id=make_id(kind, name, signature, path), name=base, kind=kind, lang=lang,
        path=path, line_start=node.start_point[0] + 1, line_end=node.end_point[0] + 1,
        signature=signature[:600], qualified=name, owner=owner, return_type=ret,
        params=params, linkage=linkage, conditions=_conditions(node),
        comment=leading_comment(lines, node.start_point[0], style="c"),
        hash=source_hash(_txt(src, node))[:16], defined=True, parsed_by=["treesitter"],
    )
    note = res.routine_notes.get(base) or res.routine_notes.get(name)
    if note:
        sym.header_comment = note
    return sym


def _symbol_from_prototype(src: bytes, node, decl, path: str, lang: str, lines: list[str],
                           res: TsResult, make_id) -> Symbol | None:
    name_node = _find_name_node(decl)
    if name_node is None:
        return None
    name = _txt(src, name_node).strip()
    if name.startswith("__") or name in ("main",):
        pass
    owner, base = _split_qualified(name)
    ret_node = node.child_by_field_name("type")
    ret = re.sub(r"\s+", " ", _txt(src, ret_node)).strip() if ret_node is not None else ""
    fdecl = next((n for n in _declarator_chain(decl) if n.type == "function_declarator"), None)
    params = _params_from_list(src, fdecl.child_by_field_name("parameters") if fdecl else None)
    signature = re.sub(r"\s+", " ", _txt(src, node)).strip().rstrip(";")
    storage_text = " ".join(_txt(src, ch) for ch in node.children
                           if ch.type in ("storage_class_specifier", "type_qualifier")).lower()
    sym = Symbol(
        id=make_id(PROTOTYPE, name, re.sub(r"\s+", " ", signature), path), name=base,
        kind=PROTOTYPE, lang=lang, path=path,
        line_start=node.start_point[0] + 1, line_end=node.end_point[0] + 1,
        signature=signature[:600], qualified=name, owner=owner, return_type=ret,
        params=params, linkage="internal" if "static" in storage_text else "external",
        conditions=_conditions(node), comment=leading_comment(lines, node.start_point[0], style="c"),
        hash=source_hash(_txt(src, node))[:16], defined=False, parsed_by=["treesitter"],
    )
    return sym


def _globals_from_declaration(src: bytes, node, path: str, lang: str, res: TsResult, make_id) -> list[Symbol]:
    out: list[Symbol] = []
    ret_node = node.child_by_field_name("type")
    ret = re.sub(r"\s+", " ", _txt(src, ret_node)).strip() if ret_node is not None else ""
    storage_text = " ".join(_txt(src, ch) for ch in node.children
                            if ch.type in ("storage_class_specifier", "type_qualifier")).lower()
    if "typedef" in storage_text:
        return out
    for child in node.children:
        if child.type not in ("init_declarator", "identifier", "array_declarator",
                              "pointer_declarator", "field_identifier"):
            continue
        name_node = _find_name_node(child)
        if name_node is None:
            continue
        name = _txt(src, name_node).strip()
        if not re.fullmatch(r"[A-Za-z_]\w*", name):
            continue
        declarator = _txt(src, child).split("=")[0].strip()
        sig = f"{ret} {declarator}".strip()
        sym = Symbol(
            id=make_id(GLOBAL, name, sig, path), name=name, kind=GLOBAL, lang=lang, path=path,
            line_start=node.start_point[0] + 1, line_end=node.end_point[0] + 1,
            signature=re.sub(r"\s+", " ", sig)[:400], qualified=name, return_type=ret,
            linkage="internal" if "static" in storage_text else "external",
            defined=True, parsed_by=["treesitter"],
        )
        out.append(sym)
    return out
