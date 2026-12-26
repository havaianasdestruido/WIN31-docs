"""C and C++ parsing.

The primary pass uses tree-sitter.  A second, deliberately independent lexical scanner finds function
definitions which tree-sitter may reject because of the Microsoft C extensions used by this source tree.
Both passes operate on a masked copy with identical line/character structure; all text written to pages is
sliced from the original decoded source.
"""
from __future__ import annotations

import bisect
import os
import re
from typing import Dict, Iterable, Iterator, List, Optional, Sequence, Tuple

from .c_common import (CondTracker, blank_comments_and_strings, blank_directives, blank_inline_asm,
                       blank_ms_extensions, blank_qualifiers, previous_comment_block, strip_comment_decor, trailing_comment)
from .config import Config, short_hash
from .inventory import module_label, module_of
from .symbols import (K_CTOR, K_DTOR, K_FUNC, K_LAMBDA, K_METHOD, K_MACRO_FUNC, K_OPERATOR, K_PROTO,
                      FILE_ROLE_C, FILE_ROLE_H, LANG_C, LANG_CPP, FileInfo, InlineAsm, Param, Symbol)

from .util import read_source

IDENT = r"[A-Za-z_][A-Za-z0-9_]*"
IDENT_RE = re.compile(IDENT)
CONTROL_WORDS = {"if", "for", "while", "switch", "return", "sizeof", "defined", "elif", "else", "do", "catch"}
TYPE_NAME_WORDS = {
    "BOOL", "BYTE", "WORD", "DWORD", "QWORD", "LONG", "ULONG", "INT", "UINT", "CHAR", "UCHAR", "SHORT", "USHORT",
    "VOID", "HANDLE", "HWND", "HDC", "HINSTANCE", "HMENU", "HBRUSH", "LPSTR", "LPCSTR", "LPVOID", "FARPROC", "NEARPROC",
    "int", "char", "void", "long", "short", "float", "double", "signed", "unsigned", "struct", "union", "enum",
    "FARINTERNAL", "INTERNAL",
}


def clean_ws(s: str) -> str:
    return re.sub(r"\s+", " ", s or "").strip()


def clean_type(s: str) -> str:
    s = clean_ws(s)
    s = re.sub(r"\s*\*\s*", " *", s)
    s = re.sub(r"\s+", " ", s).strip()
    return s


def uniq(items: Iterable[str]) -> List[str]:
    seen = set()
    out = []
    for item in items:
        if item and item not in seen:
            seen.add(item)
            out.append(item)
    return out


def split_top_level(text: str, delimiter: str = ",") -> List[str]:
    out = []
    start = 0
    stack = []
    pairs = {")": "(", "]": "[", "}": "{"}
    for i, ch in enumerate(text):
        if ch in "([{":
            stack.append(ch)
        elif ch in ")]}":
            if stack and stack[-1] == pairs[ch]:
                stack.pop()
        elif ch == delimiter and not stack:
            out.append(text[start:i])
            start = i + 1
    out.append(text[start:])
    return out


def matching(text: str, pos: int, opening: str = "(", closing: str = ")") -> int:
    depth = 0
    for i in range(pos, len(text)):
        if text[i] == opening:
            depth += 1
        elif text[i] == closing:
            depth -= 1
            if depth == 0:
                return i
    return -1


class SourceView:
    """Maps tree-sitter byte points back to the original decoded source."""

    def __init__(self, raw: str, masked: str):
        self.raw = raw
        self.masked = masked
        self.raw_lines = raw.split("\n")
        self.masked_lines = masked.split("\n")
        self.starts = [0]
        for m in re.finditer("\n", raw):
            self.starts.append(m.end())

    def point_offset(self, point) -> int:
        row = max(0, min(point.row, len(self.masked_lines) - 1))
        target = max(0, point.column)
        used = 0
        col = 0
        for ch in self.masked_lines[row]:
            if used >= target:
                break
            used += len(ch.encode("utf-8"))
            col += 1
        if row >= len(self.starts):
            return len(self.raw)
        return min(len(self.raw), self.starts[row] + col)

    def node_range(self, node) -> Tuple[int, int]:
        return self.point_offset(node.start_point), self.point_offset(node.end_point)

    def node_text(self, node, masked: bool = False) -> str:
        start, end = self.node_range(node)
        return (self.masked if masked else self.raw)[start:end]

    def line_at(self, offset: int) -> int:
        return bisect.bisect_right(self.starts, offset)

    def line_text(self, line: int) -> str:
        return self.raw_lines[line - 1] if 1 <= line <= len(self.raw_lines) else ""


def mask_c_text(raw: str) -> str:
    """Return the same-structure parser copy used by both tree-sitter and the independent scanner."""
    masked_nc, _ = blank_comments_and_strings(raw)
    masked = blank_directives(masked_nc)
    masked = blank_inline_asm(masked)
    masked = blank_ms_extensions(masked)
    return blank_qualifiers(masked)


def make_parser(language: str):
    from tree_sitter import Language, Parser
    if language == LANG_CPP:
        import tree_sitter_cpp
        return Parser(Language(tree_sitter_cpp.language()))
    import tree_sitter_c
    return Parser(Language(tree_sitter_c.language()))


def ancestor(node, types: Sequence[str]) -> Optional[object]:
    cur = node.parent
    while cur is not None:
        if cur.type in types:
            return cur
        cur = cur.parent
    return None


def inside_function(node) -> bool:
    return ancestor(node, ("function_definition",)) is not None


def named_children(node) -> List[object]:
    return list(node.named_children)


def find_function_declarator(node) -> Optional[object]:
    if node.type == "function_declarator":
        return node
    # Do not descend into parameter lists: a function pointer parameter is not the function being declared.
    for child in named_children(node):
        if child.type in ("parameter_list", "argument_list", "compound_statement"):
            continue
        found = find_function_declarator(child)
        if found is not None:
            return found
    return None


def find_function_declarators(node) -> List[object]:
    if node.type == "function_declarator":
        return [node]
    out = []
    for child in named_children(node):
        if child.type in ("parameter_list", "argument_list", "compound_statement"):
            continue
        out.extend(find_function_declarators(child))
    return out


def declarator_parts(fd) -> Tuple[Optional[object], Optional[object], Optional[object]]:
    name_node = fd.child_by_field_name("declarator")
    params = fd.child_by_field_name("parameters")
    if params is None:
        for child in named_children(fd):
            if child.type in ("parameter_list", "variadic_parameter"):
                params = child
                break
    if name_node is None:
        for child in named_children(fd):
            if child.type not in ("parameter_list", "(", ")", ","):
                name_node = child
                break
    return name_node, params, fd


def last_identifier(node) -> Optional[object]:
    if node is None:
        return None
    if node.type in ("identifier", "field_identifier", "type_identifier"):
        return node
    if node.type in ("destructor_name", "operator_name"):
        return node
    # Prefer the rightmost identifier in qualified names and pointer declarators.
    found = None
    for child in named_children(node):
        if child.type in ("parameter_list", "argument_list"):
            continue
        candidate = last_identifier(child)
        if candidate is not None:
            found = candidate
    return found


def declaration_names(text: str) -> List[Tuple[str, str]]:
    """Extract declarator names and types from a simple C declaration.

    This intentionally handles the declaration forms used by the 16-bit sources (including comma separated
    globals and K&R parameter declarations), not every possible C++ declarator.
    """
    text = clean_ws(text).rstrip(";").strip()
    if not text or text.startswith("#"):
        return []
    # Remove an initializer, but retain array suffixes.
    pieces = split_top_level(text)
    result: List[Tuple[str, str]] = []
    inherited = ""
    for index, piece in enumerate(pieces):
        piece = piece.strip()
        if not piece:
            continue
        # An initializer belongs to the preceding declarator, not to its type.
        piece = piece.split("=", 1)[0].strip()
        ids = list(IDENT_RE.finditer(piece))
        if not ids:
            continue
        name_match = ids[-1]
        name = name_match.group(0)
        if name in {"const", "volatile", "struct", "union", "enum", "unsigned", "signed", "long", "short", "int",
                    "char", "void", "float", "double"} and index == 0 and len(ids) == 1:
            continue
        before = piece[:name_match.start()]
        after = piece[name_match.end():]
        if index == 0:
            inherited = clean_type(before + after)
            result.append((name, inherited))
        else:
            # For a comma separated declaration the type is inherited; for a function pointer or array,
            # retain any explicit pointer/array suffix in the second piece.
            typ = clean_type(before + after) if before.strip(" *") else inherited
            result.append((name, typ or inherited))
    return result


def parse_parameter_list(params, view: SourceView, kr_types: Dict[str, str]) -> List[Param]:
    if params is None:
        return []
    out: List[Param] = []
    for child in named_children(params):
        if child.type in ("(", ")", ","):
            continue
        text = view.node_text(child, masked=True)
        if child.type == "variadic_parameter" or clean_ws(text) == "...":
            out.append(Param(name="...", type="...", line=child.start_point.row + 1, source="prototype"))
            continue
        if clean_ws(text) in ("void", ""):
            continue
        if child.type == "identifier":
            name = clean_ws(text)
            out.append(Param(name=name, type=kr_types.get(name, ""), line=child.start_point.row + 1,
                             source="k&r" if name in kr_types else "prototype"))
            continue
        declarator = child.child_by_field_name("declarator")
        if declarator is None:
            declarator = child
        name_node = last_identifier(declarator)
        name = view.node_text(name_node, masked=True).strip() if name_node is not None else ""
        # For a function pointer parameter, the rightmost identifier may be the pointee rather than the parameter;
        # the declaration text is retained as the type in that case.
        if not name or name in CONTROL_WORDS:
            name = ""
        param_text = view.node_text(child, masked=True)
        if name and name in param_text:
            pos = param_text.rfind(name)
            typ = clean_type(param_text[:pos] + param_text[pos + len(name):])
        else:
            typ = clean_type(param_text)
        line = child.start_point.row + 1
        raw_line = view.line_text(line)
        comment = trailing_comment(view.masked_lines[line - 1] if line <= len(view.masked_lines) else "", raw_line)
        out.append(Param(name=name, type=typ, line=line, comment=comment,
                         source="k&r" if name in kr_types else "prototype"))
    return out


def kr_parameter_types(function_node, view: SourceView) -> Dict[str, str]:
    result: Dict[str, str] = {}
    for child in named_children(function_node):
        if child.type == "compound_statement":
            break
        if child.type != "declaration":
            continue
        text = view.node_text(child, masked=True)
        for name, typ in declaration_names(text):
            result[name] = typ
    return result


def return_type_for(function_node, declarator, view: SourceView, kind: str) -> str:
    if kind in (K_CTOR, K_DTOR):
        return ""
    pieces = []
    storage_words = {"static", "extern", "register", "auto", "inline", "__inline", "_inline", "constexpr"}
    for child in named_children(function_node):
        if child == declarator:
            break
        if child.type in ("declaration", "compound_statement"):
            continue
        piece = view.node_text(child, masked=True)
        if clean_ws(piece) in storage_words:
            continue
        pieces.append(piece)
    # A pointer declarator contributes its stars to the return type.
    if declarator.type in ("pointer_declarator", "reference_declarator"):
        pieces.append("*")
    result = clean_type(" ".join(pieces))
    # Some grammars include storage class in the same node as the type.
    result = re.sub(r"^(?:(?:static|extern|register|auto|inline|__inline|_inline|constexpr)\s+)+", "", result)
    return result


def calling_convention_and_storage(text: str) -> Tuple[str, List[str]]:
    storage = []
    for word in ("static", "extern", "register", "auto", "inline", "__inline", "_inline", "volatile", "const",
                 "FAR", "NEAR", "HUGE", "PASCAL", "CDECL", "WINAPI", "CALLBACK", "API", "_far", "_near", "_huge",
                 "_pascal", "_cdecl", "__far", "__near", "__huge", "__pascal", "__cdecl"):
        if re.search(r"\b" + re.escape(word) + r"\b", text):
            storage.append(word)
    convention = ""
    for word in ("WINAPI", "CALLBACK", "API", "PASCAL", "_pascal", "__pascal", "CDECL", "cdecl", "_cdecl", "__cdecl"):
        if re.search(r"\b" + re.escape(word) + r"\b", text):
            convention = word
            break
    return convention, storage


def symbol_conditions(tracker: CondTracker, line: int) -> Tuple[List[str], Optional[bool]]:
    if line < 0 or line >= len(tracker.conds):
        return [], None
    return list(tracker.conds[line]), tracker.cond_active[line] if line < len(tracker.cond_active) else None


def make_symbol_id(qualified: str, signature: str, file: str) -> str:
    return qualified + "#" + short_hash(file, qualified, signature, n=12)


def local_indirect_names(function_node, view: SourceView) -> set:
    """Return local variables which can hold a function pointer or lambda.

    This is deliberately scoped to the function being parsed.  A global function and a local
    function-pointer variable may have the same spelling; only the latter makes `name()` indirect.
    """
    names = set()
    pointer_pattern = re.compile(r"\(\s*\*\s*([A-Za-z_][A-Za-z0-9_]*)\s*(?:\[[^]]*\])?\s*\)\s*\(")
    typedef_pattern = re.compile(r"\b(?:FARPROC|NEARPROC|CALLBACK|WNDPROC|TIMERPROC|HOOKPROC|[A-Za-z_][A-Za-z0-9_]*PROC)\s+([A-Za-z_][A-Za-z0-9_]*)\b")
    for node in walk_nodes(function_node):
        if node.type not in ("declaration", "parameter_declaration", "init_declarator"):
            continue
        text = clean_ws(view.node_text(node, masked=True))
        for match in pointer_pattern.finditer(text):
            names.add(match.group(1))
        for match in typedef_pattern.finditer(text):
            names.add(match.group(1))
        if node.type == "init_declarator":
            value = node.child_by_field_name("value")
            declarator = node.child_by_field_name("declarator")
            if value is not None and value.type == "lambda_expression" and declarator is not None:
                ident = last_identifier(declarator)
                if ident is not None:
                    names.add(clean_ws(view.node_text(ident, masked=True)))
    return names


def extract_calls(function_node, view: SourceView) -> Tuple[List[str], List[dict], List[dict]]:
    names: List[str] = []
    tokens: List[dict] = []
    indirect: List[dict] = []
    local_indirect = local_indirect_names(function_node, view)
    for node in walk_nodes(function_node):
        if node.type != "call_expression":
            continue
        fn = node.child_by_field_name("function")
        if fn is None:
            continue
        fn_text = clean_ws(view.node_text(fn, masked=True))
        line = node.start_point.row + 1
        ident = last_identifier(fn)
        name = clean_ws(view.node_text(ident, masked=True)) if ident is not None else ""
        if fn.type == "identifier" and name in local_indirect:
            indirect.append({"expr": name, "line": line})
            continue
        if fn.type == "member_expression":
            # The source spelling identifies a possible method/virtual target, but a bare
            # member token is not enough to prove which class implementation is dispatched.
            if name:
                tokens.append({"name": name, "line": line, "kind": "member"})
                names.append(name)
            else:
                indirect.append({"expr": fn_text, "line": line})
            continue
        if fn.type == "qualified_identifier":
            tokens.append({"name": fn_text, "line": line, "kind": "qualified"})
            names.append(fn_text)
            continue
        if fn.type != "identifier" or not name or name in CONTROL_WORDS:
            # Keep the spelling of indirect calls for the xref stage; never guess a target.
            indirect.append({"expr": fn_text or name, "line": line})
            continue
        names.append(name)
        tokens.append({"name": name, "line": line})
    return uniq(names), tokens, indirect


def walk_nodes(node) -> Iterator[object]:
    yield node
    for child in named_children(node):
        yield from walk_nodes(child)


INLINE_ASM_NON_SYMBOLS = set("""
_asm __asm __asm__ asm mov movzx movsx movs movzwl movsb movsw movsd stos stosb stosw stosd lods lodsb lodsw lodsd
push pop pushf pushfd popf popfd call ret retf retnear retfar jmp jmpf ja jae jb jbe jc je jg jge jl jle jna jnae
jnb jnbe jnc jne jng jnge jnl jnle jno jnp jns jnz jo jp jpe jpo js jz loop loope loopne loopz loopnz int into
cli sti cld std pushf popf nop leave enter bound arpl lar lsl sgdt sidt sldt str verr verw cmps cmpsb cmpsw cmpsd
scas scasb scasw scasd ins insb insw insd outs outsb outsw outsd xchg xadd cmpxchg bt bts btr btc bsf bsr bswap
adc add sub sbb and or xor inc dec neg not shl sal shr sar rol ror rcl rcr imul mul div idiv test cmp
ax eax bx ebx cx ecx dx edx si esi di edi bp ebp sp esp al ah bl bh cl ch dl dh cs ds es ss fs gs ip eip
flags eflags st st0 st1 st2 st3 st4 st5 st6 st7 fld fst fstp fadd fsub fmul fdiv fild fist fistp fcom fcomp
near far short ptr byte word dword qword tbyte offset seg type size low high
""".split())


def extract_inline_asm(definition: str, start_line: int, lines: List[str]) -> List[InlineAsm]:
    result: List[InlineAsm] = []
    i = 0
    while i < len(lines):
        line = lines[i]
        if re.search(r"\b(?:__asm|_asm|asm)\b", line):
            block_start = i
            block = [line]
            # Microsoft inline assembler blocks and single-line statements.
            if "{" in line and "}" not in line:
                j = i + 1
                while j < len(lines):
                    block.append(lines[j])
                    if "}" in lines[j]:
                        break
                    j += 1
                i = j
            text = "\n".join(block)
            inline_line = start_line + block_start
            references = []
            for offset, asm_line in enumerate(block):
                # MASM inline assembly uses ';' comments.  Quoted semicolons are retained.
                quote = None
                code = ""
                for ch in asm_line:
                    if ch in "\"'":
                        quote = None if quote == ch else ch if quote is None else quote
                    if ch == ";" and quote is None:
                        break
                    code += ch
                code = re.sub(r"^\s*(?:__asm|_asm|asm)\b", "", code, flags=re.I)
                words = list(re.finditer(r"\b[A-Za-z_][A-Za-z0-9_]*\b", code))
                for word_index, match in enumerate(words):
                    name = match.group(0)
                    if name.lower() in {x.lower() for x in INLINE_ASM_NON_SYMBOLS} or name in {"__asm", "_asm"}:
                        continue
                    # The mnemonic is an opcode, not a symbol.  Other identifiers may be labels,
                    # variables, or external routine/data references.
                    if word_index == 0 and re.match(r"[A-Za-z]", name):
                        continue
                    references.append({"name": name, "line": inline_line + offset,
                                       "op": words[0].group(0) if words else ""})
            refs = uniq([x["name"] for x in references])
            result.append(InlineAsm(line=inline_line, text=text, referenced=refs, references=references))
        i += 1
    return result


def extract_static_locals(definition: str) -> List[str]:
    out = []
    for m in re.finditer(r"\bstatic\s+([^;]+);", definition, re.S):
        for name, _ in declaration_names(m.group(1)):
            out.append(name)
    return uniq(out)


def extract_address_taken(definition: str, start_line: int) -> List[dict]:
    out = []
    # The fallback has no scope tree.  Mask comments/literals before scanning and retain only
    # unambiguous address-of expressions; richer function-pointer initializers are handled by
    # the tree-sitter pass below.
    masked = mask_c_text(definition)
    for m in re.finditer(r"&\s*([A-Za-z_][A-Za-z0-9_]*)\b", masked):
        line = start_line + masked[:m.start()].count("\n")
        out.append({"name": m.group(1), "line": line,
                    "context": clean_ws(definition[max(0, m.start() - 50):m.end() + 50])})
    return uniq_dicts(out)


def uniq_dicts(items: List[dict]) -> List[dict]:
    out = []
    seen = set()
    for item in items:
        key = (item.get("name"), item.get("line"), item.get("context"))
        if key not in seen:
            seen.add(key)
            out.append(item)
    return out


def extract_address_taken_from_tree(function_node, view: SourceView) -> List[dict]:
    """Extract explicit address-of and function-pointer initializer references.

    Bare identifiers in arbitrary expressions are not guessed: they may be ordinary local
    variables.  A function-pointer declaration/assignment gives enough scope information to
    safely classify the referenced identifier as a function designator.
    """
    local_indirect = local_indirect_names(function_node, view)
    pointer_pattern = re.compile(r"\(\s*\*\s*[A-Za-z_][A-Za-z0-9_]*\s*(?:\[[^]]*\])?\s*\)\s*\(")
    out = []

    def add(node, name_node):
        if name_node is None or name_node.type not in ("identifier", "field_identifier", "type_identifier"):
            return
        name = clean_ws(view.node_text(name_node, masked=True))
        if not name or name in CONTROL_WORDS:
            return
        out.append({"name": name, "line": name_node.start_point.row + 1,
                    "context": clean_ws(view.node_text(node))})

    for node in walk_nodes(function_node):
        if node.type == "unary_expression":
            text = clean_ws(view.node_text(node, masked=True))
            if text.startswith("&"):
                argument = node.child_by_field_name("argument")
                if argument is not None:
                    add(node, argument if argument.type == "identifier" else last_identifier(argument))
        elif node.type == "init_declarator":
            declarator = node.child_by_field_name("declarator")
            value = node.child_by_field_name("value")
            if declarator is None or value is None or value.type != "identifier":
                continue
            declarator_text = clean_ws(view.node_text(declarator, masked=True))
            declarator_name_node = last_identifier(declarator)
            declarator_name = clean_ws(view.node_text(declarator_name_node, masked=True)) if declarator_name_node is not None else ""
            if pointer_pattern.search(declarator_text) or declarator_name in local_indirect:
                add(node, value)
        elif node.type == "assignment_expression":
            left = node.child_by_field_name("left")
            right = node.child_by_field_name("right")
            if left is None or right is None or right.type != "identifier":
                continue
            left_name_node = last_identifier(left)
            left_name = clean_ws(view.node_text(left_name_node, masked=True)) if left_name_node is not None else ""
            if left_name in local_indirect:
                add(node, right)
    return uniq_dicts(out)


def metadata_from_tree(view: SourceView, tracker: CondTracker, root, raw_path: str) -> dict:
    includes = []
    defines = []
    for idx, line in enumerate(view.raw_lines, 1):
        m = re.match(r"^\s*#\s*include\s*([<\"]([^>\"]+)[>\"])", line)
        if m:
            includes.append({"name": m.group(2), "line": idx, "kind": "system" if m.group(1).startswith("<") else "quoted"})
        m = re.match(r"^\s*#\s*define\s+([A-Za-z_][A-Za-z0-9_]*)(\(.*)?$", line)
        if m and not m.group(2):
            # Collect a backslash continuation without changing the source text.
            value = line.split(None, 2)[2] if len(line.split(None, 2)) > 2 else ""
            j = idx
            while value.rstrip().endswith("\\") and j < len(view.raw_lines):
                j += 1
                value = value.rstrip()[:-1] + view.raw_lines[j - 1]
            defines.append({"name": m.group(1), "line": idx, "value": value.strip()})
    structs = []
    enums = []
    globals_ = []
    typedefs = []
    for node in walk_nodes(root):
        if node.type in ("struct_specifier", "class_specifier", "enum_specifier") and not inside_function(node):
            name_node = node.child_by_field_name("name")
            if name_node is None:
                for child in named_children(node):
                    if child.type in ("type_identifier", "identifier"):
                        name_node = child
                        break
            name = view.node_text(name_node, masked=True).strip() if name_node is not None else ""
            if not name:
                continue
            item = {"name": name, "kind": node.type.replace("_specifier", ""), "line": node.start_point.row + 1,
                    "end_line": node.end_point.row + 1, "text": view.node_text(node), "typedef": False}
            if node.type == "enum_specifier":
                enums.append(item)
            else:
                item["typedef"] = ancestor(node, ("type_definition",)) is not None
                structs.append(item)
        if node.type in ("declaration", "type_definition") and not inside_function(node):
            text = view.node_text(node, masked=True)
            if node.type == "type_definition":
                names = declaration_names(text)
                if names:
                    typedefs.append({"name": names[-1][0], "line": node.start_point.row + 1, "text": view.node_text(node)})
                continue
            if find_function_declarators(node):
                continue
            if re.match(r"^\s*(typedef|struct|union|enum)\b", text):
                continue
            for name, typ in declaration_names(text):
                if not name or name in CONTROL_WORDS:
                    continue
                globals_.append({"name": name, "type": typ, "line": node.start_point.row + 1,
                                 "linkage": "internal" if re.search(r"\bstatic\b", text) else "external",
                                 "is_extern": bool(re.search(r"\bextern\b", text)),
                                 "init": "=" in text, "text": view.node_text(node), "end_line": node.end_point.row + 1})
    return {"includes": includes, "defines": defines, "structs": structs, "enums": enums, "globals": globals_,
            "typedefs": typedefs}


def regex_function_candidates(view: SourceView) -> List[dict]:
    """Independent lexical scanner for top-level C/C++ function definitions.

    It returns candidate locations only; tree-sitter remains authoritative for rich declarator information.
    """
    text = view.masked
    # Brace depth at every character; comments and literals have already been masked.
    depth = [0] * (len(text) + 1)
    d = 0
    for i, ch in enumerate(text):
        depth[i] = d
        if ch == "{":
            d += 1
        elif ch == "}":
            d = max(0, d - 1)
    depth[len(text)] = d
    candidates = []
    # A name followed by a balanced parameter list.  The scanner checks the surrounding context below.
    for m in re.finditer(r"\b([A-Za-z_][A-Za-z0-9_]*)\s*\(", text):
        name = m.group(1)
        if name in CONTROL_WORDS:
            continue
        start = m.start(1)
        if depth[start] != 0:
            continue
        line_start = text.rfind("\n", 0, start) + 1
        prefix = text[line_start:start]
        # Calls/initializers have an operator or assignment before their name on the same line.
        if re.search(r"[.=\-+/]\s*$", prefix) or "->" in prefix:
            continue
        if name in TYPE_NAME_WORDS and not prefix.strip():
            # In BOOL (NEAR Function(...)) the first '(' belongs to the return-type
            # declarator, not to a function named BOOL.
            continue
        # The prefix may contain a return type, but must not contain a completed statement.
        if ";" in prefix or "{" in prefix or "}" in prefix:
            continue
        open_pos = text.find("(", m.start(1) + len(name))
        if open_pos < 0:
            continue
        close = matching(text, open_pos)
        if close < 0:
            continue
        pos = close + 1
        declaration_close = close
        # A parenthesized declarator has an additional ')' after its parameter list.
        # Skip those closing brackets before looking for K&R declarations or the body.
        while True:
            while pos < len(text) and text[pos].isspace():
                pos += 1
            if pos < len(text) and text[pos] == ")":
                declaration_close = pos
                pos += 1
                continue
            break
        # Skip whitespace and Microsoft attributes between the declarator and body.
        while True:
            while pos < len(text) and text[pos].isspace():
                pos += 1
            attr = re.match(r"__(?:declspec|attribute)\s*\(", text[pos:])
            if attr:
                aopen = pos + attr.end() - 1
                aclose = matching(text, aopen)
                if aclose < 0:
                    break
                pos = aclose + 1
                continue
            break
        body = pos
        if pos < len(text) and text[pos] == "{":
            pass
        else:
            # K&R declaration list between ')' and '{'.
            count = 0
            while pos < len(text) and count < 40:
                while pos < len(text) and text[pos].isspace():
                    pos += 1
                if pos < len(text) and text[pos] == "{":
                    body = pos
                    break
                # One or more declarations, including struct/union and pointer declarators.
                dm = re.match(r"(?:[A-Za-z_][A-Za-z0-9_]*\s+|\*\s*)+[A-Za-z_][A-Za-z0-9_]*\s*(?:\[[^\]]*\]\s*)?(?:,\s*(?:\*\s*)?[A-Za-z_][A-Za-z0-9_]*\s*(?:\[[^\]]*\]\s*)*)*;",
                              text[pos:])
                if not dm:
                    body = -1
                    break
                pos += dm.end()
                count += 1
            if body < 0 or body >= len(text) or text[body] != "{":
                continue
        close_brace = matching(text, body, "{", "}")
        if close_brace < 0:
            close_brace = len(text) - 1
        line = view.line_at(start)
        candidates.append({"name": name, "line": line, "name_offset": start, "body_offset": body,
                           "end_offset": close_brace + 1, "open_offset": open_pos, "close_offset": close,
                           "declaration_close_offset": declaration_close})
    # Sort and remove duplicate candidates caused by nested identifier matches.
    candidates.sort(key=lambda c: (c["name_offset"], c["name"]))
    out = []
    for c in candidates:
        if out and c["name_offset"] == out[-1]["name_offset"]:
            continue
        out.append(c)
    return out


def params_from_text(view: SourceView, open_offset: int, close_offset: int, kr: Dict[str, str]) -> List[Param]:
    text = view.masked[open_offset + 1:close_offset]
    base_line = view.line_at(open_offset)
    out = []
    for piece in split_top_level(text):
        piece = clean_ws(piece)
        if not piece or piece == "void":
            continue
        if piece == "...":
            out.append(Param(name="...", type="...", line=base_line, source="prototype"))
            continue
        names = declaration_names(piece)
        if names:
            name, typ = names[-1]
        else:
            name, typ = piece, ""
        if re.fullmatch(IDENT, piece) and piece in kr:
            name, typ = piece, kr[piece]
        out.append(Param(name=name, type=typ, line=base_line, source="k&r" if piece in kr else "prototype"))
    return out


def extract_fallback_calls(view: SourceView, body_offset: int, end_offset: int) -> Tuple[List[str], List[dict], List[dict]]:
    """Extract direct call tokens from a fallback body without losing source locations."""
    names: List[str] = []
    tokens: List[dict] = []
    indirect: List[dict] = []
    body = view.masked[body_offset:end_offset]
    for match in re.finditer(r"\b([A-Za-z_][A-Za-z0-9_]*)\s*\(", body):
        name = match.group(1)
        if name in CONTROL_WORDS:
            continue
        absolute = body_offset + match.start(1)
        line = view.line_at(absolute)
        names.append(name)
        tokens.append({"name": name, "line": line})
    # Keep indirect calls visible to the xref stage.  This is deliberately conservative:
    # a pointer call is not resolved to a particular function merely because its name occurs nearby.
    for match in re.finditer(r"\(\s*\*\s*([A-Za-z_][A-Za-z0-9_]*)\s*\)\s*\(", body):
        indirect.append({"expr": "(*%s)" % match.group(1), "line": view.line_at(body_offset + match.start())})
    return uniq(names), tokens, indirect


def fallback_symbol(c: dict, view: SourceView, tracker: CondTracker, rel: str, sha1: str = "", language: str = LANG_C) -> Symbol:
    name = c["name"]
    start = c["name_offset"]
    line = c["line"]
    line_start = view.starts[line - 1]
    # Include a return type written on the preceding line.
    decl_start = line_start
    declaration_line = line
    if not view.masked[line_start:start].strip() and line > 1:
        prev_start = view.starts[line - 2]
        if view.masked[prev_start:view.starts[line - 1] - 1].strip():
            decl_start = prev_start
            declaration_line = line - 1
    prefix = view.masked[decl_start:start]
    return_type = clean_type(prefix.replace("(", " ").replace(")", " "))
    # K&R declarations immediately following the complete (possibly parenthesized) declarator.
    kr: Dict[str, str] = {}
    declaration_close = c.get("declaration_close_offset", c["close_offset"])
    pos = declaration_close + 1
    body = c["body_offset"]
    declaration_text = view.masked[pos:body]
    for dm in re.finditer(r"([^;{}]+);", declaration_text):
        for pname, ptype in declaration_names(dm.group(1)):
            kr[pname] = ptype
    params = params_from_text(view, c["open_offset"], c["close_offset"], kr)
    end_offset = c["end_offset"]
    end_line = view.line_at(max(start, end_offset - 1))
    definition = view.raw[decl_start:end_offset]
    signature = clean_ws(view.raw[decl_start:declaration_close + 1])
    decl = signature
    conditions, active = symbol_conditions(tracker, declaration_line)
    convention, storage = calling_convention_and_storage(view.raw[decl_start:declaration_close + 1])
    qname = name
    sid = make_symbol_id(qname, signature, rel)
    comments = previous_comment_block(view.raw_lines, declaration_line)[2]
    calls, call_tokens, indirect = extract_fallback_calls(view, body, end_offset)
    return Symbol(id=sid, name=name, qualified_name=qname, kind=K_FUNC, language=language, file=rel,
                  line=line, end_line=end_line, decl_line=declaration_line, decl=decl, signature=signature,
                  definition=definition, linkage="internal" if "static" in storage else "external",
                  storage=storage, calling_convention=convention, params=params, return_type=return_type,
                  comments=comments, conditions=conditions, cond_active=active, source_hash=sha1,
                  callee_names=calls, callee_tokens=call_tokens, indirect_calls=indirect,
                  inline_asm=extract_inline_asm(definition, declaration_line, definition.split("\n")),
                  static_locals=extract_static_locals(definition), addr_taken=extract_address_taken(definition, declaration_line),
                  parsers=["regex-fallback"], degraded=True)


def parse_c_file(cfg: Config, rel: str) -> Tuple[List[Symbol], List[Symbol], FileInfo, SourceView]:
    full = os.path.join(cfg.root, rel)
    raw, encoding, sha1 = read_source(full)
    masked = mask_c_text(raw)
    view = SourceView(raw, masked)
    language = LANG_CPP if os.path.splitext(rel)[1].lower() in {".cc", ".cpp", ".cxx", ".hpp", ".hh", ".hxx", ".inl", ".ipp"} else LANG_C
    tracker = CondTracker(view.raw_lines)
    parser = make_parser(language)
    tree = parser.parse(masked.encode("utf-8"))
    root = tree.root_node
    definitions: List[Symbol] = []
    function_nodes: List[object] = []
    for node in walk_nodes(root):
        if node.type == "function_definition":
            function_nodes.append(node)
    function_symbols = {}
    for fn in function_nodes:
        fd = find_function_declarator(fn.child_by_field_name("declarator") or fn)
        if fd is None:
            continue
        name_node, params_node, _ = declarator_parts(fd)
        if name_node is None:
            continue
        name = clean_ws(view.node_text(name_node, masked=True))
        if not name or name in CONTROL_WORDS:
            # Error-recovery nodes can label a whole conditional statement as a function.
            # The independent scanner will recover the real declarator instead.
            continue
        # For qualified C++ names, retain the qualification in qualified_name but use the final component as name.
        qname = name
        if "::" in qname:
            name = qname.split("::")[-1]
        cls_node = ancestor(fn, ("class_specifier", "struct_specifier"))
        cls = ""
        if cls_node is not None:
            cn = cls_node.child_by_field_name("name")
            if cn is None:
                cn = next((c for c in named_children(cls_node) if c.type in ("type_identifier", "identifier")), None)
            cls = clean_ws(view.node_text(cn, masked=True)) if cn is not None else ""
        ns_node = ancestor(fn, ("namespace_definition",))
        namespace = ""
        if ns_node is not None:
            nn = ns_node.child_by_field_name("name")
            namespace = clean_ws(view.node_text(nn, masked=True)) if nn is not None else ""
        # Out-of-class definitions have no class ancestor.  Their declarator is
        # qualified (Widget::method), so recover the class from that qualifier.
        if not cls and "::" in qname:
            qualifier = qname.rsplit("::", 1)[0]
            possible_cls = qualifier.rsplit("::", 1)[-1]
            # A namespace qualifier is not a class.  The class names visible in
            # this translation unit provide a conservative disambiguation.
            class_names = set()
            for candidate in walk_nodes(root):
                if candidate.type in ("class_specifier", "struct_specifier"):
                    cn = candidate.child_by_field_name("name")
                    if cn is not None:
                        class_names.add(clean_ws(view.node_text(cn, masked=True)))
            if possible_cls in class_names:
                cls = possible_cls
        if cls:
            if "::" not in qname:
                qname = cls + "::" + name
            if namespace and not qname.startswith(namespace + "::"):
                qname = namespace + "::" + qname
        elif namespace and "::" not in qname:
            qname = namespace + "::" + name
        raw_decl = view.node_text(fn, masked=True)
        kind = K_FUNC
        if name.startswith("~") or "destructor_name" in [n.type for n in walk_nodes(fd)]:
            kind = K_DTOR
        elif cls and (name == cls or qname.endswith("::" + cls)):
            kind = K_CTOR
        elif "operator" in raw_decl[:raw_decl.find("(") if "(" in raw_decl else len(raw_decl)]:
            kind = K_OPERATOR
        elif cls:
            kind = K_METHOD
        kr = kr_parameter_types(fn, view)
        params = parse_parameter_list(params_node, view, kr)
        # K&R declarations can be represented as plain identifiers in the parameter list.
        if not params and params_node is not None:
            params = parse_parameter_list(params_node, view, kr)
        return_type = return_type_for(fn, fn.child_by_field_name("declarator"), view, kind)
        start, end = view.node_range(fn)
        decl_line = fn.start_point.row + 1
        # Link to the identifier, not to a return type or storage-class qualifier on an
        # earlier line (common in the Windows SDK's vertically formatted declarations).
        line = name_node.start_point.row + 1
        end_line = fn.end_point.row + 1 if fn.end_point.column else fn.end_point.row
        decl_start = start
        # Include a return type on the line above the declarator where tree-sitter starts at the declarator.
        decl_node = fn.child_by_field_name("declarator")
        if decl_node is not None:
            decl_start = min(decl_start, view.point_offset(decl_node.start_point))
        declaration_text = view.raw[decl_start:view.point_offset(fd.end_point)]
        signature = clean_ws(declaration_text)
        definition = view.raw[start:end]
        convention, storage = calling_convention_and_storage(view.raw[decl_start:view.point_offset(fd.end_point)])
        conditions, active = symbol_conditions(tracker, decl_line)
        comments = previous_comment_block(view.raw_lines, decl_line)[2]
        calls, tokens, indirect = extract_calls(fn, view)
        linkage = "internal" if "static" in storage else "external"
        sid = make_symbol_id(qname, signature, rel)
        sym = Symbol(id=sid, name=name, qualified_name=qname, kind=kind, language=language, file=rel,
                     line=line, end_line=end_line, decl_line=decl_line, decl=declaration_text, signature=signature,
                     definition=definition, namespace=namespace, cls=cls, linkage=linkage, storage=storage,
                     calling_convention=convention, params=params, return_type=return_type, comments=comments,
                     conditions=conditions, cond_active=active, source_hash=sha1,
                     inline_asm=extract_inline_asm(definition, decl_line, definition.split("\n")),
                     static_locals=extract_static_locals(definition), addr_taken=extract_address_taken_from_tree(fn, view),
                     indirect_calls=indirect, callee_names=calls, callee_tokens=tokens, parsers=["tree-sitter"])
        function_symbols[fn] = sym
        definitions.append(sym)
    # Lambdas are children of their enclosing function, not independent pages.
    by_definition_node = function_symbols
    for lambda_node in [n for n in walk_nodes(root) if n.type == "lambda_expression"]:
        parent_fn = ancestor(lambda_node, ("function_definition",))
        parent_sym = by_definition_node.get(parent_fn)
        if parent_sym is None:
            continue
        declarator = next((c for c in named_children(lambda_node) if c.type == "abstract_function_declarator"), None)
        params_node = None
        if declarator is not None:
            params_node = declarator.child_by_field_name("parameters")
            if params_node is None:
                params_node = next((c for c in named_children(declarator) if c.type == "parameter_list"), None)
        params = parse_parameter_list(params_node, view, {}) if params_node is not None else []
        start, end = view.node_range(lambda_node)
        line = lambda_node.start_point.row + 1
        end_line = lambda_node.end_point.row + 1 if lambda_node.end_point.column else lambda_node.end_point.row
        signature = clean_ws(view.node_text(lambda_node, masked=True))
        definition = view.raw[start:end]
        qualified = parent_sym.qualified_name + "::lambda@" + str(line)
        lambda_sym = Symbol(
            id=make_symbol_id(qualified, signature, rel), name="lambda@" + str(line), qualified_name=qualified,
            kind=K_LAMBDA, language=language, file=rel, line=line, end_line=end_line, decl_line=line,
            decl=signature, signature=signature, definition=definition, parent=parent_sym.id,
            linkage="internal", params=params, source_hash=sha1,
            inline_asm=extract_inline_asm(definition, line, definition.split("\n")),
            static_locals=extract_static_locals(definition), addr_taken=extract_address_taken_from_tree(lambda_node, view),
            parsers=["tree-sitter"],
        )
        lambda_sym.callee_names, lambda_sym.callee_tokens, lambda_sym.indirect_calls = extract_calls(lambda_node, view)
        parent_sym.lambdas.append(lambda_sym.id)
        definitions.append(lambda_sym)
    # Add definitions found only by the independent scanner.  Only successfully parsed
    # declarators suppress a fallback: an ERROR-recovery node with no declarator must not
    # hide an implicit-int K&R definition, and an alternate #if/#else branch may have a
    # different function name while occupying the same source range.
    parsed_ranges = []
    for fn in function_nodes:
        fd = find_function_declarator(fn.child_by_field_name("declarator") or fn)
        if fd is None:
            continue
        name_node, _, _ = declarator_parts(fd)
        if name_node is None:
            continue
        parsed_name = clean_ws(view.node_text(name_node, masked=True))
        if parsed_name and parsed_name not in CONTROL_WORDS:
            parsed_ranges.append((parsed_name, name_node.start_point.row + 1,
                                  view.point_offset(fn.start_point), view.point_offset(fn.end_point)))
    for c in regex_function_candidates(view):
        if any(c["name"] == name and c["line"] == name_line and c["body_offset"] >= a and c["body_offset"] <= b
               for name, name_line, a, b in parsed_ranges):
            continue
        # Avoid treating a function-like macro or a declaration followed by a later body as a definition.
        definitions.append(fallback_symbol(c, view, tracker, rel, sha1=sha1, language=language))
    # Function-like macros are indexed separately from object-like macros.
    macros: List[Symbol] = []
    raw_lines = view.raw_lines
    for idx, line in enumerate(raw_lines, 1):
        m = re.match(r"^\s*#\s*define\s+([A-Za-z_][A-Za-z0-9_]*)\s*\(([^)]*)\)", line)
        if not m:
            continue
        # A space between the macro name and '(' makes this an object-like macro in C.
        between = line[m.start(1) + len(m.group(1)):m.start(2) - 1]
        if between.strip():
            continue
        params = [Param(name=x.strip(), type="", line=idx, source="macro") for x in m.group(2).split(",") if x.strip()]
        definition_lines = [line]
        j = idx
        while definition_lines[-1].rstrip().endswith("\\") and j < len(raw_lines):
            j += 1
            definition_lines.append(raw_lines[j - 1])
        definition = "\n".join(definition_lines)
        signature = "#define %s(%s)" % (m.group(1), m.group(2))
        conditions, active = symbol_conditions(tracker, idx)
        macros.append(Symbol(id=make_symbol_id(m.group(1), signature, rel), name=m.group(1), qualified_name=m.group(1),
                             kind=K_MACRO_FUNC, language=language, file=rel, line=idx,
                             end_line=idx + len(definition_lines) - 1, decl_line=idx, decl=signature,
                             signature=signature, definition=definition, linkage="none", params=params,
                             comments=previous_comment_block(raw_lines, idx)[2], conditions=conditions,
                             cond_active=active, source_hash=sha1, parsers=["tree-sitter", "regex"]))
    # Declarations/prototypes are returned separately so they can be reconciled with definitions across files.
    prototypes: List[Symbol] = []
    seen_proto = set()
    for node in walk_nodes(root):
        if node.type != "declaration" or inside_function(node):
            continue
        for fd in find_function_declarators(node):
            name_node, params_node, _ = declarator_parts(fd)
            if name_node is None:
                continue
            name = clean_ws(view.node_text(name_node, masked=True))
            if not name or name in CONTROL_WORDS:
                continue
            kr = {}
            params = parse_parameter_list(params_node, view, kr)
            start, end = view.node_range(node)
            line = node.start_point.row + 1
            signature = clean_ws(view.node_text(node, masked=True)).rstrip(";")
            key = (name, signature)
            if key in seen_proto:
                continue
            seen_proto.add(key)
            convention, storage = calling_convention_and_storage(view.node_text(node, masked=True))
            conditions, active = symbol_conditions(tracker, line)
            qname = name
            prototypes.append(Symbol(id=make_symbol_id(qname, signature, rel), name=name.split("::")[-1],
                                     qualified_name=qname, kind=K_PROTO, language=language, file=rel, line=line,
                                     end_line=node.end_point.row + 1, decl_line=line, decl=signature, signature=signature,
                                     definition="", linkage="internal" if "static" in storage else "external",
                                     storage=storage, calling_convention=convention, params=params,
                                     return_type=clean_type(view.node_text(node, masked=True).split(name)[0]),
                                     comments=previous_comment_block(raw_lines, line)[2], conditions=conditions,
                                     cond_active=active, source_hash=sha1, external=True, parsers=["tree-sitter"]))
    metadata = metadata_from_tree(view, tracker, root, rel)
    errors = sum(1 for n in walk_nodes(root) if n.type == "ERROR")
    role = FILE_ROLE_H if os.path.splitext(rel)[1].lower() in {".h", ".hpp", ".hh", ".hxx", ".inl", ".ipp"} else FILE_ROLE_C
    mod = module_of(rel)
    fi = FileInfo(path=rel, role=role, language=language, lines=len(raw_lines), bytes=os.path.getsize(full), encoding=encoding,
                  sha1=sha1, module=mod, module_label=module_label(mod), parsed_by=["tree-sitter"],
                  degraded=bool(errors or any("regex-fallback" in s.parsers for s in definitions)),
                  notes=(["tree-sitter reported %d error node(s); regex fallback used where necessary" % errors] if errors else []),
                  includes=[x["name"] for x in metadata["includes"]], include_names=metadata["includes"],
                  conditions=tracker.used_names, defines=metadata["defines"], typedefs=metadata["typedefs"],
                  structs=metadata["structs"], enums=metadata["enums"], globals=metadata["globals"], error_lines=errors)
    return definitions, prototypes, fi, view


def parse_c_files(cfg: Config, paths: Sequence[str], include_dirs: Sequence[str] = ()) -> Tuple[List[Symbol], List[Symbol], List[FileInfo]]:
    definitions: List[Symbol] = []
    prototypes: List[Symbol] = []
    files: List[FileInfo] = []
    for rel in sorted(paths):
        try:
            defs, protos, fi, _ = parse_c_file(cfg, rel)
            if cfg.use_libclang:
                try:
                    from .parse_clang import merge_clang_symbols, parse_clang_file
                    clang = parse_clang_file(cfg, rel, include_dirs)
                    defs, confirmed = merge_clang_symbols(defs, clang.symbols, allow_new=clang.error_count == 0)
                    fi.libclang_errors = clang.error_count
                    fi.libclang_diagnostics = len(clang.diagnostics)
                    fi.libclang_confirmed = confirmed
                    fi.libclang_note = clang.note
                    if clang.note:
                        fi.notes.append(clang.note)
                    if not clang.available:
                        fi.notes.append("libclang unavailable: " + clang.note)
                except Exception as exc:
                    # libclang is supplementary.  Never lose the successful tree-sitter
                    # result because of an optional parser failure.
                    fi.libclang_note = "libclang exception: %s: %s" % (type(exc).__name__, str(exc))
                    fi.notes.append(fi.libclang_note)
            definitions.extend(defs)
            prototypes.extend(protos)
            files.append(fi)
        except Exception as exc:  # keep going: one malformed legacy file must not hide all other functions
            fi = FileInfo(path=rel, role=FILE_ROLE_C, language=LANG_C, lines=0, bytes=0, encoding="unknown", sha1="",
                          module=module_of(rel), module_label=module_label(module_of(rel)), parsed_by=[], degraded=True,
                          notes=["parser exception: %s: %s" % (type(exc).__name__, str(exc))])
            files.append(fi)
    # A prototype is useful as a page only when no definition with the same name/signature exists in the tree.
    defined_names = {d.name for d in definitions if d.kind not in (K_PROTO,)}
    defined_signatures = {(d.name, re.sub(r"\s+", "", d.signature)) for d in definitions}
    external: List[Symbol] = []
    seen = set()
    for p in sorted(prototypes, key=lambda x: (x.name, x.signature, x.file, x.line)):
        if p.name in defined_names or (p.name, re.sub(r"\s+", "", p.signature)) in defined_signatures:
            continue
        key = (p.name, re.sub(r"\s+", "", p.signature))
        if key in seen:
            continue
        seen.add(key)
        external.append(p)
    return definitions + external, [], files
