"""Cross-reference resolution (Phase 3).

Every use is classified either **confirmed** (a direct, unambiguous reference:
a C call, an `ExternFP` declaration, a direct assembly `call`/`jmp` whose target
resolves to exactly one symbol) or **possible** (indirect or virtual dispatch,
function-pointer registration, ambiguous name matches, case-insensitive
assembly matches).  The two classes are never mixed in the generated pages.
"""
from __future__ import annotations

import os
from typing import Any

from .config import Config
from .index import Index
from .model import (
    ASM_MACRO, CALLABLE_KINDS, CONFIRMED, MACRO, POSSIBLE, PROTOTYPE, USE_ADDRESS,
    USE_ASM_CALL, USE_ASM_JUMP, USE_CALL, USE_EXTERN, USE_INDIRECT, USE_MACRO, Use,
)
from .util import read_source


class Resolver:
    def __init__(self, config: Config, idx: Index) -> None:
        self.config = config
        self.idx = idx
        self.by_name: dict[str, list] = {}
        self.by_lower: dict[str, list] = {}
        self.macros: dict[str, list] = {}
        self.protos: dict[str, list] = {}
        self.file_procs: dict[str, set[str]] = {}
        for s in idx.symbols:
            if s.is_callable or s.kind in CALLABLE_KINDS:
                self.by_name.setdefault(s.name, []).append(s)
                self.by_lower.setdefault(s.name.lower(), []).append(s)
                if s.lang == "asm":
                    self.file_procs.setdefault(s.path, set()).add(s.name.lower())
            if s.kind in (MACRO, ASM_MACRO):
                self.macros.setdefault(s.name.lower(), []).append(s)
            if s.kind == PROTOTYPE:
                self.protos.setdefault(s.name, []).append(s)
                self.protos.setdefault(s.name.lower(), []).append(s)

    def _prefer_same_file(self, cands: list, path: str) -> tuple[Any, str]:
        same = [c for c in cands if c.path == path]
        if len(same) == 1:
            return same[0], "unique match in the same file"
        if len(cands) == 1:
            return cands[0], "unique match"
        same_module = [c for c in cands if c.path.split("/")[0:3] == path.split("/")[0:3]]
        if len(same_module) == 1:
            return same_module[0], "unique match in the same module"
        # static/internal symbols in other files are not visible here
        visible = [c for c in cands if c.linkage not in ("internal", "local") or c.path == path]
        if len(visible) == 1:
            return visible[0], "unique externally visible match"
        return None, f"{len(cands)} candidates"

    def resolve_name(self, name: str, path: str, usr: str = "") -> tuple[Any, str, str]:
        """-> (symbol, confidence, note)"""
        if usr and usr in self.idx.by_usr:
            return self.idx.by_usr[usr], CONFIRMED, "resolved by libclang USR"
        cands = self.by_name.get(name, [])
        if cands:
            sym, note = self._prefer_same_file(cands, path)
            if sym is not None:
                return sym, CONFIRMED, note
            return None, POSSIBLE, note
        low = self.by_lower.get(name.lower(), [])
        if low:
            sym, note = self._prefer_same_file(low, path)
            if sym is not None:
                return sym, POSSIBLE, "case-insensitive assembly match"
        macro = self.macros.get(name.lower(), [])
        if macro:
            return macro[0], CONFIRMED, "macro invocation"
        proto = self.protos.get(name) or self.protos.get(name.lower())
        if proto:
            return proto[0], CONFIRMED, "declared in this tree, defined elsewhere"
        return None, POSSIBLE, "no declaration found in this tree"


def _caller_for(idx: Index, call: dict[str, Any]) -> Any:
    cid = call.get("from_id") or ""
    if cid and cid in idx.by_id:
        return idx.by_id[cid]
    name = call.get("from_name") or ""
    if not name:
        return None
    for cand in idx.by_name.get(name, []):
        if cand.path == call.get("path") and cand.line_start <= call.get("line", 0) <= cand.line_end:
            return cand
    return None


def resolve(config: Config, idx: Index, raw_calls: list[dict[str, Any]]) -> None:
    res = Resolver(config, idx)
    uses: dict[tuple, Use] = {}
    unresolved: list[dict[str, Any]] = []

    for call in raw_calls:
        caller = _caller_for(idx, call)
        name = call.get("name") or ""
        if not name:
            continue
        target, confidence, note = res.resolve_name(name, call.get("path", ""), call.get("usr", ""))
        if call.get("source") == "asm" or call.get("kind") in ("call", "jump"):
            use_type = USE_ASM_JUMP if call.get("kind") == "jump" else USE_ASM_CALL
            if call.get("indirect"):
                use_type = USE_INDIRECT
                confidence = POSSIBLE
            if target is not None and target.kind in (MACRO, ASM_MACRO):
                use_type = USE_MACRO
        elif call.get("indirect"):
            use_type = USE_INDIRECT
            confidence = POSSIBLE
        elif target is not None and target.kind in (MACRO, ASM_MACRO):
            use_type = USE_MACRO
        else:
            use_type = USE_CALL
        if call.get("macro") and use_type != USE_MACRO:
            note = (note + f"; expanded from macro {call['macro']}").strip("; ")
        if caller is not None and target is not None and caller.id == target.id:
            note = (note + "; recursive call").strip("; ")
        if target is None:
            if confidence == POSSIBLE and call.get("source") != "asm":
                unresolved.append({"name": name, "path": call.get("path", ""),
                                   "line": call.get("line", 0), "note": note})
            elif confidence == POSSIBLE:
                unresolved.append({"name": name, "path": call.get("path", ""),
                                   "line": call.get("line", 0), "note": note})
            continue
        use = Use(
            to_name=name, to_id=target.id, from_id=caller.id if caller else "",
            path=call.get("path", ""), line=call.get("line", 0), type=use_type,
            confidence=confidence, source=call.get("source", "treesitter"),
            macro=call.get("macro", ""), note=note,
        )
        uses.setdefault(use.key(), use)

    # assembly `ExternFP`/`EXTRN` declarations are references too
    for low, entries in idx.externs.items():
        target, confidence, note = res.resolve_name(entries[0]["name"], entries[0]["path"])
        if target is None:
            continue
        for entry in entries:
            use = Use(to_name=entry["name"], to_id=target.id, from_id="",
                      path=entry["path"], line=entry.get("line", 0), type=USE_EXTERN,
                      confidence=CONFIRMED, source="asm",
                      note="declared external by this file")
            uses.setdefault(use.key(), use)

    # function-pointer tables and callbacks (possible uses only)
    for finding in _address_taken(config, res):
        target = finding["symbol"]
        use = Use(to_name=target.name, to_id=target.id, from_id=finding.get("from_id", ""),
                  path=finding["path"], line=finding["line"], type=USE_ADDRESS,
                  confidence=POSSIBLE, source="treesitter",
                  note=finding["note"])
        uses.setdefault(use.key(), use)

    idx.uses = sorted(uses.values(), key=lambda u: (u.path, u.line, u.to_name, u.type))
    idx.unresolved = sorted(unresolved, key=lambda u: (u["path"], u["line"], u["name"]))


def _address_taken(config: Config, res: Resolver) -> list[dict[str, Any]]:
    """Detect function pointers passed or stored (possible, never confirmed)."""
    from .lang import tsparse

    out: list[dict[str, Any]] = []
    for rel, info in sorted(res.idx.files.items()):
        if info.lang not in ("c", "cpp") or not config.in_scope(rel):
            continue
        try:
            text = read_source(config.root / rel)
        except OSError:
            continue
        tsrc = text.encode("latin-1", "replace")
        tree = tsparse._parser(info.lang).parse(tsrc)
        by_line_owner = {s.line_start: s for s in res.idx.symbols if s.path == rel}

        def owner_at(line: int):
            cands = [s for s in res.idx.symbols
                     if s.path == rel and s.line_start <= line <= s.line_end and s.is_callable]
            return min(cands, key=lambda s: s.line_end - s.line_start) if cands else None

        def walk(node) -> None:
            if node.type in ("initializer_list", "argument_list", "cast_expression",
                             "assignment_expression", "return_statement"):
                for sub in node.children:
                    if sub.type == "identifier":
                        name = tsrc[sub.start_byte:sub.end_byte].decode("latin-1")
                        cands = res.by_name.get(name)
                        if not cands:
                            continue
                        sym, _note = res._prefer_same_file(cands, rel)
                        if sym is None:
                            continue
                        owner = owner_at(sub.start_point[0] + 1)
                        out.append({
                            "symbol": sym, "path": rel, "line": sub.start_point[0] + 1,
                            "from_id": owner.id if owner else "",
                            "note": "identifier used as a value (function-pointer table, "
                                    "callback argument or cast) rather than called directly",
                        })
            for child in node.children:
                walk(child)

        walk(tree.root_node)

    seen = set()
    unique: list[dict[str, Any]] = []
    for f in sorted(out, key=lambda f: (f["path"], f["line"], f["symbol"].id)):
        key = (f["path"], f["line"], f["symbol"].id)
        if key in seen:
            continue
        seen.add(key)
        unique.append(f)
    return unique
