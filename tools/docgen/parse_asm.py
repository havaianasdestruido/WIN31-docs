"""Dialect-aware assembly indexing (MASM, GAS and NASM).

The Windows source tree is overwhelmingly MASM.  The parser is line oriented because no maintained tree-sitter
assembly grammar is available for the DOS/MASM dialects used here.  Local labels remain attached to their enclosing
routine; only procedures, macros and explicit global function entry points become standalone symbols.
"""
from __future__ import annotations

import os
import re
from collections import Counter
from typing import Dict, List, Optional, Sequence, Tuple

from .config import Config, short_hash
from .inventory import detect_asm_dialect, module_label, module_of
from .symbols import (K_ASM_MACRO, K_ASM_PROC, K_ASM_ROUTINE, FILE_ROLE_ASM, FILE_ROLE_INC, LANG_ASM,
                      FileInfo, Param, Symbol)
from .util import read_source

REGISTERS = [
    "rax", "ebx", "ecx", "edx", "esi", "edi", "ebp", "esp", "eax", "ax", "bx", "cx", "dx", "si", "di", "bp", "sp",
    "al", "ah", "bl", "bh", "cl", "ch", "dl", "dh", "cs", "ds", "es", "ss", "fs", "gs", "ip", "eip", "flags", "st",
]
REG_RE = re.compile(r"\b(" + "|".join(REGISTERS) + r")\b", re.I)
NAME_RE = r"[A-Za-z_?$@][A-Za-z0-9_?@$.]*"


def clean_ws(s: str) -> str:
    return re.sub(r"\s+", " ", s or "").strip()


def uniq(items: Sequence[str]) -> List[str]:
    out = []
    for x in items:
        if x and x not in out:
            out.append(x)
    return out


def symbol_id(name: str, signature: str, path: str) -> str:
    return name + "#" + short_hash(path, name, signature, n=12)


def strip_asm_comment(line: str) -> str:
    # MASM and GAS both use ';'; NASM also uses ';'.  Quoted semicolons are rare in instruction operands.
    quote = None
    for i, ch in enumerate(line):
        if ch in "\"'":
            if quote == ch:
                quote = None
            elif quote is None:
                quote = ch
        elif ch == ";" and quote is None:
            return line[:i]
    return line


def preceding_comment(lines: List[str], line: int) -> str:
    """Return the contiguous comment banner immediately above a routine."""
    i = line - 2
    while i >= 0 and not lines[i].strip():
        i -= 1
    if i < 0 or not lines[i].lstrip().startswith((";", "#", "//")):
        return ""
    end = i
    while i >= 0 and (not lines[i].strip() or lines[i].lstrip().startswith((";", "#", "//"))):
        # Do not cross an arbitrary number of blank lines into an unrelated file banner.
        if not lines[i].strip() and i != end:
            break
        i -= 1
    return "\n".join(lines[i + 1:end + 1])


def parse_doc_fields(comment: str) -> Dict[str, str]:
    fields: Dict[str, str] = {}
    current = ""
    for line in comment.split("\n"):
        # Banner comments in this tree commonly start with ';*', not just ';'.
        content = re.sub(r"^\s*;+\s*\*?\s?", "", line).strip()
        content = re.sub(r"^\*+\s*", "", content)
        m = re.match(r"^([A-Za-z][A-Za-z ]*?)\s*[:\-]\s*(.*)$", content)
        if m and m.group(1).strip().upper() in {"ARGS", "RETS", "REGS", "NAME", "INTERNALLY", "RETURNS", "PARAMETERS"}:
            current = m.group(1).strip().upper()
            fields[current] = m.group(2).strip().rstrip("*").strip()
        elif current and content:
            fields[current] = (fields.get(current, "") + " " + content.rstrip("*").strip()).strip()
        else:
            current = ""
    # The banner form ;- Name - is also common.
    m = re.search(r";+\s*\*-?\s*([A-Za-z_][A-Za-z0-9_]*)\s*-?\s*\*", comment)
    if m:
        fields.setdefault("NAME", m.group(1))
    return fields


def parse_asm_arguments(args: str, line: int) -> List[Param]:
    """Recover only structured argument/register assignments from an ASM banner.

    Many banners use prose (for example, ``ES:BX = Address of Request Header``), while others
    merely say ``ARGS: CLI``.  A comma-separated prose fragment is not automatically a C-style
    parameter or a type.  Preserve structured entries and leave unstructured text in doc_fields.
    """
    if not args or args.lower() in ("none", "n/a"):
        return []
    out: List[Param] = []
    left = r"(?:[A-Za-z]{1,3}(?::[A-Za-z]{1,3})?|[A-Za-z_][A-Za-z0-9_]*)"
    for piece in re.split(r"[,;]", args):
        piece = piece.strip()
        if not piece:
            continue
        assigned = re.match(r"^(" + left + r")\s*(?:=|:|-)\s*(.+)$", piece)
        if assigned:
            out.append(Param(name=assigned.group(1), type="assembly argument", line=line,
                             comment=piece, source="assembly-comment"))
        elif re.fullmatch(left, piece):
            out.append(Param(name=piece, type="assembly argument", line=line,
                             comment=piece, source="assembly-comment"))
        # Otherwise this is prose or an address description, not a recoverable parameter.
    return out


def parse_conditions(lines: List[str]) -> Tuple[List[List[str]], List[Optional[bool]]]:
    conds: List[List[str]] = [[] for _ in range(len(lines) + 2)]
    active: List[Optional[bool]] = [None for _ in range(len(lines) + 2)]
    stack: List[dict] = []
    for idx, raw in enumerate(lines):
        line = idx + 1
        code = strip_asm_comment(raw).strip()
        m = re.match(r"^(ifdef|ifndef|if|else|elseif|endif)\b\s*(.*)$", code, re.I)
        if m:
            kw = m.group(1).lower()
            rest = m.group(2).strip()
            if kw in ("ifdef", "ifndef", "if"):
                if kw == "ifdef":
                    cond = "defined(%s)" % (rest.split()[0] if rest else "?")
                elif kw == "ifndef":
                    cond = "!defined(%s)" % (rest.split()[0] if rest else "?")
                else:
                    cond = rest or "?"
                stack.append({"cond": cond, "taken": [cond], "value": False if kw == "ifdef" else True if kw == "ifndef" else None})
            elif kw in ("else", "elseif") and stack:
                if kw == "else":
                    stack[-1]["cond"] = "!(%s)" % " || ".join(stack[-1]["taken"])
                    stack[-1]["value"] = True if stack[-1]["value"] is False else None
                else:
                    stack[-1]["cond"] = rest or "?"
                    stack[-1]["taken"].append(stack[-1]["cond"])
            elif kw == "endif" and stack:
                stack.pop()
            conds[line] = [x["cond"] for x in stack]
            continue
        conds[line] = [x["cond"] for x in stack]
        if not stack:
            active[line] = True
        elif any(x["value"] is False for x in stack):
            active[line] = False
        elif all(x["value"] is True for x in stack):
            active[line] = True
    return conds, active


def analyse_instructions(lines: List[str], start: int, end: int) -> Tuple[List[str], List[str], List[dict], List[dict], Dict[str, int], str]:
    used: List[str] = []
    clobbered: List[str] = []
    calls: List[dict] = []
    jumps: List[dict] = []
    counts: Counter = Counter()
    pushes = 0
    pops = 0
    ret = ""
    for idx in range(start - 1, min(end, len(lines))):
        raw = lines[idx]
        code = strip_asm_comment(raw).strip()
        if not code or code.startswith((".", "#")):
            continue
        # Ignore directives and labels for instruction counts, but retain call/jump directives in GAS.
        parts = code.split(None, 1)
        op = parts[0].lower().rstrip(":")
        if op in {"proc", "endp", "macro", "endm", "segment", "ends", "assume", "include", "equ", "public", "extrn", "extern",
                  "global", "globl", "type", "size", "section", "bits", "default", "align", "even", "org", "db", "dw", "dd",
                  "dq", "dt", "resb", "resw", "resd", "equ"}:
            continue
        counts[op] += 1
        regs = [x.lower() for x in REG_RE.findall(code)]
        used.extend(regs)
        # Destination operands for common x86 instructions.  This is deliberately conservative: it records
        # instructions present in the source, not a claim about every possible control-flow path.
        if op in {"mov", "movzx", "movsx", "lea", "xchg", "pop", "inc", "dec", "add", "sub", "adc", "sbb", "and", "or", "xor",
                  "shl", "shr", "sar", "rol", "ror", "not", "neg", "mul", "imul", "div", "idiv", "bswap"}:
            dest = parts[1].split(",", 1)[0].strip() if len(parts) > 1 else ""
            dm = REG_RE.search(dest)
            if dm:
                clobbered.append(dm.group(1).lower())
        if op == "push":
            pushes += 1
        elif op == "pop":
            pops += 1
        elif op.startswith("ret"):
            ret = code
        cm = re.match(r"(call|jmp|bl)\b\s+(?:far\s+|near\s+|short\s+)?([A-Za-z_?$@][A-Za-z0-9_?@$.]*)", code, re.I)
        if cm:
            item = {"name": cm.group(2), "line": idx + 1, "op": cm.group(1).lower(),
                    "far": bool(re.search(r"\bfar\b", code, re.I))}
            if cm.group(1).lower() == "jmp":
                jumps.append(item)
            else:
                calls.append(item)
    return uniq(used), uniq(clobbered), calls, jumps, dict(sorted(counts.items())), ret or (f"push={pushes}, pop={pops}" if pushes or pops else "")


def make_asm_symbol(name: str, kind: str, rel: str, lines: List[str], start: int, end: int, sha1: str,
                    flags: str = "", public: bool = False, external: bool = False, conditions: Optional[List[str]] = None,
                    active: Optional[bool] = None, dialect: str = "masm", segment: str = "") -> Symbol:
    definition = "\n".join(lines[start - 1:end])
    signature = clean_ws(lines[start - 1]) if start <= len(lines) else name
    comment = preceding_comment(lines, start)
    fields = parse_doc_fields(comment)
    used, clobbered, calls, jumps, counts, stack = analyse_instructions(lines, start + 1, end)
    args = fields.get("ARGS", fields.get("PARAMETERS", ""))
    params = parse_asm_arguments(args, start)
    convention = ""
    for word in ("far", "near", "interrupt", "pascal", "cdecl", "stdcall"):
        if re.search(r"\b" + word + r"\b", flags, re.I):
            convention = word.lower()
            break
    storage = ["public"] if public else []
    if re.search(r"\bfar\b", flags, re.I):
        storage.append("far")
    if re.search(r"\bnear\b", flags, re.I):
        storage.append("near")
    is_interrupt = bool(re.search(r"\binterrupt\b", flags, re.I)) or name.lower() in {"interrupt", "int08", "int09", "int13", "int21"}
    return Symbol(
        id=symbol_id(name, signature, rel), name=name, qualified_name=name, kind=kind, language=LANG_ASM,
        file=rel, line=start, end_line=end, decl_line=start, decl=signature, signature=signature, definition=definition,
        linkage="external" if public or external else "internal", storage=storage, calling_convention=convention,
        params=params, return_type=fields.get("RETS", fields.get("RETURNS", "")), comments=comment,
        doc_fields=fields, conditions=conditions or [], cond_active=active, source_hash=sha1,
        external=external, registers_used=used, registers_clobbered=clobbered, stack_effect=stack,
        asm_flags=[x for x in ("far", "near", "interrupt", "public") if re.search(r"\b" + x + r"\b", flags, re.I)] + storage,
        segment=segment, asm_calls=calls, asm_labels=[], callee_names=uniq([x["name"] for x in calls]),
        callee_tokens=[{"name": x["name"], "line": x["line"]} for x in calls], jmp_targets=jumps,
        instruction_counts=counts, is_interrupt_handler=is_interrupt,
        entry_point_hint="interrupt handler" if is_interrupt else ("public entry point" if public else "procedure entry point"),
        parsers=[dialect + "-line-parser"], degraded=False,
    )


def parse_masm(cfg: Config, rel: str, raw: str, sha1: str) -> Tuple[List[Symbol], List[Symbol], FileInfo]:
    lines = raw.split("\n")
    conds, active = parse_conditions(lines)
    public = set()
    externals: List[Symbol] = []
    includes = []
    data_labels = []
    defines = []
    segment = ""
    # First pass collects declarations and segment state.
    for idx, rawline in enumerate(lines, 1):
        code = strip_asm_comment(rawline).strip()
        m = re.match(r"(?i)public\s+(.+)$", code)
        if m:
            public.update(x.strip().split(":")[0] for x in m.group(1).split(","))
        m = re.match(r"(?i)extrn\s+(.+)$", code)
        if m:
            for item in m.group(1).split(","):
                name = item.strip().split(":")[0].strip()
                typ = item.strip().split(":", 1)[1].strip().lower() if ":" in item else ""
                if not re.fullmatch(NAME_RE, name):
                    continue
                if typ in {"byte", "word", "dword", "qword", "tbyte", "real4", "real8", "real10"}:
                    data_labels.append({"name": name, "kind": "external-" + (typ or "data"), "line": idx, "segment": segment})
                    continue
                # MASM uses near/far (and occasionally proc/code) for external routines.  Unknown
                # types are retained as data metadata rather than inventing a function declaration.
                if typ and typ not in {"near", "far", "proc", "code", "function"}:
                    data_labels.append({"name": name, "kind": "external-" + typ, "line": idx, "segment": segment})
                    continue
                sig = name
                externals.append(Symbol(id=symbol_id(name, sig, rel), name=name, qualified_name=name, kind=K_ASM_ROUTINE,
                                        language=LANG_ASM, file=rel, line=idx, end_line=idx, decl_line=idx, decl=code,
                                        signature=sig, definition="", linkage="external", source_hash=sha1, external=True,
                                        conditions=conds[idx], cond_active=active[idx], parsers=["masm-line-parser"]))
        m = re.match(r"(?i)include\s+([^\s;]+)", code)
        if m:
            includes.append({"name": m.group(1), "line": idx, "kind": "assembly"})
        m = re.match(r"(?i)([A-Za-z_?$@][A-Za-z0-9_?@$]*)\s+(?:equ|=)\s*(.+)$", code)
        if m:
            defines.append({"name": m.group(1), "line": idx, "value": m.group(2).strip()})
        m = re.match(r"(?i)([A-Za-z_?$@][A-Za-z0-9_?@$]*)\s+segment\b", code)
        if m:
            segment = m.group(1)
        # Labels outside routines are data/entry labels, not local jump labels.
        lm = re.match(r"^(" + NAME_RE + r"):", rawline.strip())
        if lm:
            data_labels.append({"name": lm.group(1), "kind": "label", "line": idx, "segment": segment})
    # Second pass finds PROC/ENDP and MACRO/ENDM blocks.
    symbols: List[Symbol] = []
    stack: List[dict] = []
    macro_stack: List[dict] = []
    for idx, rawline in enumerate(lines, 1):
        code = strip_asm_comment(rawline).strip()
        pm = re.match(r"^(" + NAME_RE + r")\s+proc\b(.*)$", code, re.I)
        if pm:
            stack.append({"name": pm.group(1), "start": idx, "flags": pm.group(2).strip(), "segment": segment})
            continue
        em = re.match(r"^(?:(" + NAME_RE + r")\s+)?endp\b", code, re.I)
        if em and stack:
            # MASM permits both `ENDP` and `name ENDP`.
            if em.group(1) and em.group(1).lower() != stack[-1]["name"].lower():
                continue
            item = stack.pop()
            sym = make_asm_symbol(item["name"], K_ASM_PROC, rel, lines, item["start"], idx, sha1, item["flags"],
                                  public=item["name"] in public, conditions=conds[item["start"]], active=active[item["start"]],
                                  dialect="masm", segment=item["segment"])
            # Labels inside the procedure are attached, not emitted as separate functions.
            labels = []
            for j in range(item["start"], idx):
                lm = re.match(r"^\s*(" + NAME_RE + r"):", lines[j])
                if lm:
                    labels.append({"name": lm.group(1), "line": j + 1})
            sym.asm_labels = labels
            symbols.append(sym)
            continue
        mm = re.match(r"^(" + NAME_RE + r")\s+macro\b(.*)$", code, re.I)
        if mm:
            macro_stack.append({"name": mm.group(1), "start": idx, "args": mm.group(2).strip()})
            continue
        endm = re.match(r"^(?:(" + NAME_RE + r")\s+)?endm\b", code, re.I)
        if endm and macro_stack:
            if endm.group(1) and endm.group(1).lower() != macro_stack[-1]["name"].lower():
                continue
            item = macro_stack.pop()
            sym = make_asm_symbol(item["name"], K_ASM_MACRO, rel, lines, item["start"], idx, sha1, item["args"],
                                  public=item["name"] in public, conditions=conds[item["start"]], active=active[item["start"]],
                                  dialect="masm", segment=segment)
            symbols.append(sym)
    # A PROC without ENDP is still indexed to the end of the file rather than silently skipped.
    for item in stack:
        symbols.append(make_asm_symbol(item["name"], K_ASM_PROC, rel, lines, item["start"], len(lines), sha1, item["flags"],
                                      public=item["name"] in public, conditions=conds[item["start"]], active=active[item["start"]],
                                      dialect="masm", segment=item["segment"]))
    for item in macro_stack:
        symbols.append(make_asm_symbol(item["name"], K_ASM_MACRO, rel, lines, item["start"], len(lines), sha1, item["args"],
                                      public=item["name"] in public, conditions=conds[item["start"]], active=active[item["start"]],
                                      dialect="masm", segment=segment))
    mod = module_of(rel)
    fi = FileInfo(path=rel, role=FILE_ROLE_INC if os.path.splitext(rel)[1].lower() in {".inc", ".equ"} else FILE_ROLE_ASM,
                  language=LANG_ASM, lines=len(lines), bytes=os.path.getsize(os.path.join(cfg.root, rel)), encoding="",
                  sha1=sha1, module=mod, module_label=module_label(mod), parsed_by=["masm-line-parser"], asm_dialect="masm",
                  includes=[x["name"] for x in includes], include_names=includes, conditions=sorted({re.findall(r"[A-Za-z_][A-Za-z0-9_]*", x)[0] for c in conds for x in c if re.findall(r"[A-Za-z_][A-Za-z0-9_]*", x)}),
                  defines=defines, data_labels=data_labels)
    return symbols, externals, fi


def parse_gas_nasm(cfg: Config, rel: str, raw: str, sha1: str, dialect: str) -> Tuple[List[Symbol], List[Symbol], FileInfo]:
    """Index explicit global function labels for GAS/NASM and retain other labels as file metadata."""
    lines = raw.split("\n")
    conds, active = parse_conditions(lines)
    globals_ = set()
    typed = set()
    labels: List[Tuple[str, int]] = []
    segment = ""
    for idx, line in enumerate(lines, 1):
        code = strip_asm_comment(line).strip()
        m = re.match(r"(?i)(?:\.globl|\.global|global)\s+([A-Za-z_.$][A-Za-z0-9_.$]*)", code)
        if m:
            globals_.add(m.group(1))
        m = re.match(r"(?i)\.type\s+([A-Za-z_.$][A-Za-z0-9_.$]*)\s*,\s*(@function|function|%function)", code)
        if m:
            typed.add(m.group(1))
        m = re.match(r"^([A-Za-z_.$][A-Za-z0-9_.$]*):", code)
        if m:
            labels.append((m.group(1), idx))
        m = re.match(r"(?i)(?:\.section|section)\s+([^\s;]+)", code)
        if m:
            segment = m.group(1)
    symbols: List[Symbol] = []
    for name, line in labels:
        if name not in globals_ and name not in typed:
            continue
        # GAS .size gives an exact end; otherwise the next global label/section is a safe boundary.
        end = len(lines)
        for j in range(line, len(lines)):
            code = strip_asm_comment(lines[j]).strip()
            if re.match(r"(?i)\.size\s+" + re.escape(name) + r"\b", code):
                end = j + 1
                break
            if j > line and re.match(r"^([A-Za-z_.$][A-Za-z0-9_.$]*):", code) and code.split(":", 1)[0] in globals_:
                end = j
                break
        sym = make_asm_symbol(name, K_ASM_ROUTINE, rel, lines, line, end, sha1, "global",
                              public=name in globals_, conditions=conds[line], active=active[line], dialect=dialect,
                              segment=segment)
        symbols.append(sym)
    mod = module_of(rel)
    fi = FileInfo(path=rel, role=FILE_ROLE_ASM, language=LANG_ASM, lines=len(lines), bytes=os.path.getsize(os.path.join(cfg.root, rel)),
                  encoding="", sha1=sha1, module=mod, module_label=module_label(mod), parsed_by=[dialect + "-line-parser"],
                  asm_dialect=dialect, data_labels=[{"name": n, "kind": "label", "line": l, "segment": segment} for n, l in labels])
    return symbols, [], fi


def parse_asm_file(cfg: Config, rel: str) -> Tuple[List[Symbol], List[Symbol], FileInfo]:
    full = os.path.join(cfg.root, rel)
    raw, encoding, sha1 = read_source(full)
    dialect = detect_asm_dialect(raw)
    if dialect == "masm" or dialect == "unknown":
        symbols, externals, fi = parse_masm(cfg, rel, raw, sha1)
    else:
        symbols, externals, fi = parse_gas_nasm(cfg, rel, raw, sha1, dialect)
    fi.encoding = encoding
    return symbols, externals, fi


def parse_asm_files(cfg: Config, paths: Sequence[str]) -> Tuple[List[Symbol], List[Symbol], List[FileInfo]]:
    symbols: List[Symbol] = []
    externals: List[Symbol] = []
    files: List[FileInfo] = []
    for rel in sorted(paths):
        try:
            syms, exts, fi = parse_asm_file(cfg, rel)
            symbols.extend(syms)
            externals.extend(exts)
            files.append(fi)
        except Exception as exc:
            mod = module_of(rel)
            files.append(FileInfo(path=rel, role=FILE_ROLE_ASM, language=LANG_ASM, lines=0, bytes=0, encoding="unknown", sha1="",
                                  module=mod, module_label=module_label(mod), parsed_by=[], degraded=True,
                                  notes=["parser exception: %s: %s" % (type(exc).__name__, str(exc))]))
    # MASM also permits a bare label to be the entry point of a routine declared `extrn name:near/far`
    # in another file.  Add those labels as routines, while leaving ordinary local/data labels alone.
    needed = {s.name.lower().lstrip("_"): s for s in externals}
    defined = {s.name.lower().lstrip("_") for s in symbols}
    for fi in files:
        if fi.asm_dialect not in ("masm", "unknown", ""):
            continue
        try:
            raw, _, sha1 = read_source(os.path.join(cfg.root, fi.path))
            lines = raw.split("\n")
            conds, active = parse_conditions(lines)
            ranges = [(s.line, s.end_line) for s in symbols if s.file == fi.path]
            for label in fi.data_labels:
                name = label.get("name", "")
                norm = name.lower().lstrip("_")
                line = int(label.get("line", 0))
                if label.get("kind") != "label" or norm not in needed or norm in defined or line < 1:
                    continue
                if any(a < line <= b for a, b in ranges):
                    continue
                end = len(lines)
                for j in range(line, len(lines)):
                    code = strip_asm_comment(lines[j]).strip()
                    if re.match(r"^" + NAME_RE + r"\s+proc\b", code, re.I):
                        end = j
                        break
                    if re.match(r"^" + NAME_RE + r"\s+ends\b", code, re.I):
                        end = j
                        break
                    lm = re.match(r"^(" + NAME_RE + r"):", code)
                    if lm and lm.group(1).lower().lstrip("_") in needed and j + 1 != line:
                        end = j
                        break
                ext = needed[norm]
                flags = "far" if ":far" in ext.decl.lower() else "near"
                sym = make_asm_symbol(name, K_ASM_ROUTINE, fi.path, lines, line, end, sha1, flags,
                                      public=True, conditions=conds[line], active=active[line], dialect="masm",
                                      segment=label.get("segment", ""))
                symbols.append(sym)
                defined.add(norm)
                ranges.append((line, end))
        except Exception:
            # The original file remains indexed; a bare-label boundary problem is reported by validation.
            continue
    # Keep an external declaration only when no definition with the same normalized name was found.
    unique_external = []
    seen = set()
    for s in sorted(externals, key=lambda x: (x.name.lower(), x.file, x.line)):
        norm = s.name.lower().lstrip("_")
        if norm in defined or norm in seen:
            continue
        seen.add(norm)
        unique_external.append(s)
    return symbols + unique_external, [], files
