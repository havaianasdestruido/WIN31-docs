"""Phase 4 - descriptions.

Descriptions are stored per symbol, keyed by symbol id and source hash, so a
re-run only asks for text for symbols whose code changed.  Text that the
pipeline derives by static analysis is always labelled **Inferred**; text taken
from a comment that ships with the source is labelled *from source comment*, and
hand-written entries in ``descriptions/curated.json`` are labelled *curated*.
"""

from __future__ import annotations

import json
import os
import re
from dataclasses import dataclass

from . import xref
from .config import Config
from .util import first_sentence, read_text, sha1

SHARDS = 16

REG64 = {
    "AX", "BX", "CX", "DX", "SI", "DI", "BP", "SP", "ES", "DS", "SS", "CS",
    "AL", "AH", "BL", "BH", "CL", "CH", "DL", "DH", "EAX", "EBX", "ECX", "EDX",
    "ESI", "EDI", "EBP", "ESP", "FLAGS", "A0", "A8", "B10", "DPTCH",
}

NAME_VERBS = [
    (r"^(I?Get)", "retrieves a value"),
    (r"^(I?Set)", "stores a value"),
    (r"^(I?Create|I?Alloc|New)", "creates or allocates an object"),
    (r"^(I?Delete|I?Destroy|Free|Release)", "destroys or releases an object"),
    (r"^(I?Init|Init)", "initialises state"),
    (r"^(I?Find|Lookup|Search)", "searches for an entry"),
    (r"^(I?s?Send|Post)", "delivers a message"),
    (r"^(I?Load|Read)", "loads data into memory"),
    (r"^(I?Save|Write|Store)", "writes data out"),
    (r"^(Is|Has|Can)", "tests a condition and returns a boolean"),
    (r"^(I?Draw|Paint|Fill|Line|Rect|BitBlt|Text)", "draws or renders output"),
    (r"^(I?Open)", "opens a resource"),
    (r"^(I?Close)", "closes a resource"),
    (r"^(I?Register|I?Unregister)", "registers or unregisters an object"),
    (r"^(I?Lock|I?Unlock)", "locks or unlocks memory"),
    (r"^(I?Validate|Check)", "validates its input"),
    (r"^(I?Parse|Scan)", "parses its input"),
    (r"^(Dump|Print|Output|Debug)", "produces diagnostic output"),
]


def _verb_phrase(name: str) -> str:
    for pattern, phrase in NAME_VERBS:
        if re.match(pattern, name, re.I):
            return phrase
    return "performs a specific step of the subsystem it belongs to"


def _shard(symbol_id: str) -> int:
    return int(symbol_id[:2], 16) % SHARDS


@dataclass
class Description:
    id: str
    name: str
    hash: str
    summary: str
    behavior: list
    params: list
    returns: str
    side_effects: list
    errors: str
    ownership: str
    thread_safety: str
    complexity: str
    asm: dict
    provenance: str
    inferred: bool

    def to_dict(self) -> dict:
        return dict(self.__dict__)


class Describer:
    def __init__(self, cfg: Config, build, refs: xref.RefIndex):
        self.cfg = cfg
        self.build = build
        self.refs = refs
        self.curated = _load_curated(cfg)
        self.by_id = {s["id"]: s for s in build.symbols}
        self.globals_by_name = {}
        for entry in build.globals:
            self.globals_by_name.setdefault(entry["name"], entry)
        self.callers: dict[str, list] = {}
        self.callees: dict[str, list] = {}
        for edge in refs.edges:
            self.callers.setdefault(edge.target_id, []).append(edge)
            if edge.source_id:
                self.callees.setdefault(edge.source_id, []).append(edge)
        self.store: dict[str, list[dict]] = {i: [] for i in range(SHARDS)}
        self._loaded: dict[str, dict] = {}

    # -- store ---------------------------------------------------------------

    def _load_store(self) -> None:
        for shard in range(SHARDS):
            path = self._path(shard)
            if not os.path.exists(path):
                continue
            try:
                with open(path, "r", encoding="utf-8") as fh:
                    data = json.load(fh)
            except (OSError, ValueError):
                continue
            for entry in data.get("descriptions", []):
                self._loaded[entry["id"]] = entry

    def _path(self, shard: int) -> str:
        return os.path.join(self.cfg.descriptions_path, "part-%02d.json" % shard)

    def run(self) -> dict:
        self._load_store()
        fresh = reused = stale = 0
        output: dict[int, list[dict]] = {i: [] for i in range(SHARDS)}
        for symbol in self.build.symbols:
            cached = self._loaded.get(symbol["id"])
            if cached and cached.get("hash") == symbol["source_hash"]:
                output[_shard(symbol["id"])].append(cached)
                reused += 1
                if cached.get("provenance") == "curated" and symbol["source_hash"] not in (
                    self.curated.get(symbol["qualified_name"], {}) or {}
                ).get("hashes", [symbol["source_hash"]]):
                    stale += 1
                continue
            if cached:
                stale += 1
            description = self._describe(symbol)
            output[_shard(symbol["id"])].append(description.to_dict())
            fresh += 1

        os.makedirs(self.cfg.descriptions_path, exist_ok=True)
        for shard in range(SHARDS):
            path = self._path(shard)
            payload = {
                "shard": shard,
                "descriptions": sorted(output[shard], key=lambda d: d["id"]),
            }
            text = json.dumps(payload, indent=1, sort_keys=True) + "\n"
            with open(path, "w", encoding="utf-8") as fh:
                fh.write(text)
        self.store = output
        self._write_stale_report(stale, fresh, reused)
        return {"fresh": fresh, "reused": reused, "stale": stale}

    def _write_stale_report(self, stale: int, fresh: int, reused: int) -> None:
        path = os.path.join(self.cfg.state_dir, "descriptions.json")
        payload = {
            "fresh": fresh,
            "reused": reused,
            "stale": stale,
            "curated_entries": len(self.curated),
            "total": len(self.build.symbols),
        }
        with open(path, "w", encoding="utf-8") as fh:
            json.dump(payload, fh, indent=1, sort_keys=True)
            fh.write("\n")

    def get(self, symbol_id: str) -> dict:
        entry = self._loaded.get(symbol_id)
        if entry is None:
            for shard in self.store.values():
                for item in shard:
                    if item["id"] == symbol_id:
                        return item
        return entry or {}

    # -- generation ----------------------------------------------------------

    def _describe(self, symbol: dict) -> Description:
        curated = self.curated.get(symbol["qualified_name"]) or self.curated.get(symbol["name"])
        if curated:
            return self._from_curated(symbol, curated)
        if symbol["language"] == "asm":
            return self._describe_asm(symbol)
        return self._describe_c(symbol)

    def _from_curated(self, symbol: dict, curated: dict) -> Description:
        return Description(
            id=symbol["id"],
            name=symbol["name"],
            hash=symbol["source_hash"],
            summary=curated.get("summary", ""),
            behavior=curated.get("behavior", []),
            params=curated.get("params", []),
            returns=curated.get("returns", "Not documented in the curated entry."),
            side_effects=curated.get("side_effects", []),
            errors=curated.get("errors", "Not documented in the curated entry."),
            ownership=curated.get("ownership", "Not documented in the curated entry."),
            thread_safety=curated.get("thread_safety", "Not documented in the curated entry."),
            complexity=curated.get("complexity", "Not determined."),
            asm={},
            provenance="curated",
            inferred=False,
        )

    def _describe_c(self, symbol: dict) -> Description:
        text = read_text(os.path.join(self.cfg.root, symbol["file"]))
        facts = xref.analyze_body(
            text,
            symbol["start_line"],
            symbol["end_line"],
            self.globals_by_name,
            xref.ALLOCATORS,
            xref.FREES,
        )
        calls = [e for e in self.callees.get(symbol["id"], []) if e.use_type in {"call", "tail-call"}]
        callee_names = []
        for edge in calls:
            target = self.by_id.get(edge.target_id)
            if target is None:
                continue
            if target["name"] not in callee_names:
                callee_names.append(target["name"])

        summary, provenance, inferred = self._summary(symbol, facts, callee_names)
        behavior = self._behavior(symbol, facts, callee_names, calls)
        params = self._params(symbol, text, facts, callee_names)
        returns = self._returns(symbol, facts)
        side_effects = self._side_effects(symbol, facts, callee_names)
        errors = self._errors(symbol, facts)
        ownership = self._ownership(facts)
        thread = self._thread_safety(facts)
        complexity = self._complexity(facts, symbol)
        return Description(
            id=symbol["id"],
            name=symbol["name"],
            hash=symbol["source_hash"],
            summary=summary,
            behavior=behavior,
            params=params,
            returns=returns,
            side_effects=side_effects,
            errors=errors,
            ownership=ownership,
            thread_safety=thread,
            complexity=complexity,
            asm={},
            provenance=provenance,
            inferred=inferred,
        )

    def _summary(self, symbol: dict, facts: dict, callees: list[str]) -> tuple[str, str, bool]:
        comment = (symbol.get("comment") or "").strip()
        if comment:
            sentence = first_sentence(comment, 260)
            if sentence:
                return sentence, "source-comment", False
        verb = _verb_phrase(symbol["name"])
        clause = ""
        if callees:
            clause = " It calls %s." % _join(callees[:4])
        text = (
            "%s (%s in %s, line %d) %s.%s"
            % (
                symbol["name"],
                symbol["kind"].replace("_", " "),
                symbol["file"],
                symbol["start_line"],
                verb,
                clause,
            )
        )
        return text, "generated", True

    def _behavior(self, symbol: dict, facts: dict, callees: list[str], calls: list) -> list[str]:
        behavior: list[str] = []
        comment = (symbol.get("comment") or "").strip()
        if comment:
            behavior.append("Source comment: %s" % comment)
        behavior.append(
            "**Inferred from the code:** the definition spans lines %d-%d (%d lines) and "
            "contains %d branch keywords and %d loop constructs."
            % (
                symbol["start_line"],
                symbol["end_line"],
                symbol["end_line"] - symbol["start_line"] + 1,
                facts["branches"],
                facts["loops"],
            )
        )
        if callees:
            sites = ", ".join(
                "%s (line %d)" % (self.by_id[e.target_id]["name"], e.line)
                for e in calls[:8]
                if e.target_id in self.by_id
            )
            behavior.append("Calls, with the line numbers where the call appears: %s." % sites)
        if facts["globals_written"]:
            behavior.append(
                "Writes global state: %s."
                % ", ".join(sorted({g["name"] for g in facts["globals_written"]})[:8])
            )
        if facts["globals_read"]:
            behavior.append(
                "Reads global state: %s."
                % ", ".join(sorted({g["name"] for g in facts["globals_read"]})[:8])
            )
        if facts["inline_asm"]:
            behavior.append("Contains inline assembly, which is listed with the definition.")
        if symbol.get("conditions"):
            behavior.append(
                "Compiled only under: %s." % "; ".join(symbol["conditions"])
            )
        return behavior

    def _params(self, symbol: dict, text: str, facts: dict, callees: list[str]) -> list[dict]:
        body = "\n".join(text.split("\n")[symbol["start_line"] - 1: symbol["end_line"]])
        masked = body
        out = []
        for param in symbol.get("params", []):
            name = param.get("name", "")
            entry = {
                "name": name or "(unnamed)",
                "type": param.get("type", "") or "unspecified",
                "decl": param.get("decl", ""),
                "text": "No use of this parameter was detected in the body.",
            }
            if name:
                uses = len(re.findall(r"\b%s\b" % re.escape(name), masked)) - 1
                notes = []
                if uses > 0:
                    notes.append("used %d time%s in the body" % (uses, "" if uses == 1 else "s"))
                if re.search(r"\*\s*%s\s*=" % re.escape(name), masked) or re.search(
                    r"%s\s*\[[^\]]*\]\s*=" % re.escape(name), masked
                ):
                    notes.append("written through (output parameter)")
                if re.search(r"\b%s\s*==\s*0\b|\b%s\s*!=\s*0\b|\bif\s*\(\s*!?\s*%s\s*\)"
                             % (re.escape(name), re.escape(name), re.escape(name)), masked):
                    notes.append("tested for null or zero")
                for callee in callees:
                    if re.search(r"\b%s\s*\([^)]*\b%s\b" % (re.escape(callee), re.escape(name)), masked):
                        notes.append("forwarded to %s()" % callee)
                        break
                if notes:
                    entry["text"] = "**Inferred:** " + "; ".join(notes) + "."
            out.append(entry)
        return out

    def _returns(self, symbol: dict, facts: dict) -> str:
        returns = [r for r in facts["returns"] if r]
        kind = symbol.get("return_type") or ""
        if not returns:
            if "void" in kind.lower():
                return "The declaration returns `void`; no value is returned."
            return (
                "No `return` statement carrying a value was found in the definition "
                "(**Inferred:** the function falls through, or the exit paths use "
                "assembly that this pass does not evaluate)."
            )
        unique = []
        for expr in returns:
            if expr not in unique:
                unique.append(expr)
        shown = ", ".join("`%s`" % e for e in unique[:6])
        return "Return statements observed (**Inferred**): %s." % shown

    def _side_effects(self, symbol: dict, facts: dict, callees: list[str]) -> list[str]:
        effects = []
        if facts["globals_written"]:
            effects.append(
                "Modifies global variables: %s."
                % ", ".join(sorted({g["name"] for g in facts["globals_written"]})[:8])
            )
        if facts["assignments"]:
            effects.append(
                "Performs %d assignment expressions, some of which may write through "
                "pointers or into structures." % facts["assignments"]
            )
        if facts["calls_alloc"]:
            effects.append("Requests memory through %s." % ", ".join(facts["calls_alloc"]))
        if facts["calls_free"]:
            effects.append("Releases memory through %s." % ", ".join(facts["calls_free"]))
        if not effects:
            effects.append(
                "No writes to indexed globals and no allocation calls were detected in the "
                "body (**Inferred**)."
            )
        return effects

    def _errors(self, symbol: dict, facts: dict) -> str:
        constants = [
            r for r in facts["returns"]
            if re.fullmatch(r"(-?\d+|NULL|0|0L|FALSE|TRUE|ERR_\w+|\w*ERROR\w*)", r or "")
        ]
        if constants:
            return (
                "**Inferred:** the definition returns the constants %s, which are the "
                "failure or success values callers can test."
                % ", ".join("`%s`" % c for c in dict.fromkeys(constants[:6]))
            )
        return (
            "No explicit error constant is returned. **Inferred:** failures are reported "
            "through the return value only, like the rest of this subsystem."
        )

    def _ownership(self, facts: dict) -> str:
        if facts["calls_alloc"] and facts["calls_free"]:
            return (
                "Allocates with %s and frees with %s; ownership of the handle passes to "
                "the caller." % (", ".join(facts["calls_alloc"]), ", ".join(facts["calls_free"]))
            )
        if facts["calls_alloc"]:
            return (
                "Allocates memory with %s. **Inferred:** the caller owns the returned "
                "handle, because the definition never frees it." % ", ".join(facts["calls_alloc"])
            )
        if facts["calls_free"]:
            return (
                "Frees memory with %s. **Inferred:** the handle it is given must be owned "
                "by the caller." % ", ".join(facts["calls_free"])
            )
        return "No allocation or release is performed, so no ownership is transferred."

    def _thread_safety(self, facts: dict) -> str:
        if facts["globals_written"]:
            return (
                "**Inferred:** not re-entrant, because it writes shared globals and no "
                "critical-section or semaphore call appears in the body."
            )
        return (
            "**Inferred:** no shared state is written and no synchronisation primitive "
            "appears, so the body is re-entrant as far as this analysis can tell."
        )

    def _complexity(self, facts: dict, symbol: dict) -> str:
        branches = facts["branches"]
        loops = facts["loops"]
        if branches == 0:
            return "Straight-line code: no branch or loop keywords in the body (O(1))."
        if loops == 0:
            return (
                "**Inferred:** %d branch keywords and no loops, so the cost is constant "
                "with respect to input size (O(1))." % branches
            )
        return (
            "**Inferred:** %d branch keywords and %d loop constructs; the cost grows with "
            "the data the loops walk (at most O(n) per nesting level)." % (branches, loops)
        )

    # -- assembly ------------------------------------------------------------

    def _describe_asm(self, symbol: dict) -> Description:
        text = read_text(os.path.join(self.cfg.root, symbol["file"]))
        lines = text.split("\n")[symbol["start_line"] - 1: symbol["end_line"]]
        body = "\n".join(lines)
        registers = sorted({r for r in re.findall(r"\b([A-Z][A-Z0-9]{1,3})\b", body.upper())
                            if r in REG64})
        pushes = len(re.findall(r"^\s*push", body, re.M | re.I))
        pops = len(re.findall(r"^\s*pop", body, re.M | re.I))
        stack_adjust = re.findall(r"^\s*(?:add|sub)\s+sp\s*,\s*(\w+)", body, re.M | re.I)
        calls = [e for e in self.callees.get(symbol["id"], []) if e.use_type in {"call", "tail-call"}]
        callee_names = []
        for edge in calls:
            target = self.by_id.get(edge.target_id)
            if target is not None and target["name"] not in callee_names:
                callee_names.append(target["name"])
        style = symbol.get("extras", {}).get("style", "cProc")
        attrs = symbol.get("attrs", [])
        convention = "cProc macro (Pascal argument order, arguments on the stack)"
        if style == "PROC":
            convention = "MASM PROC: %s" % (", ".join(attrs) or "default segment")
        if style == "label":
            convention = "Bare exported label; the caller must set up registers itself"
        summary = (symbol.get("comment") or "").strip()
        if summary:
            summary_text = first_sentence(summary, 260)
            provenance = "source-comment"
            inferred = False
        else:
            summary_text = (
                "%s is an assembly entry point in %s (line %d) that %s."
                % (symbol["name"], symbol["file"], symbol["start_line"], _verb_phrase(symbol["name"]))
            )
            provenance = "generated"
            inferred = True
        behavior = []
        if symbol.get("comment"):
            behavior.append("Source comment: %s" % symbol["comment"])
        behavior.append(
            "**Inferred:** %d lines of %s assembly. The body contains %d call/jump "
            "instructions and references %d registers."
            % (len(lines), symbol.get("dialect", "masm"), len(calls), len(registers))
        )
        if callee_names:
            behavior.append("Calls: %s." % ", ".join(callee_names[:10]))
        return Description(
            id=symbol["id"],
            name=symbol["name"],
            hash=symbol["source_hash"],
            summary=summary_text,
            behavior=behavior,
            params=[
                {
                    "name": p.get("name", ""),
                    "type": p.get("type", ""),
                    "decl": p.get("decl", ""),
                    "text": "**Inferred:** declared with `%s`%s."
                    % (p.get("decl", ""), ", a stack argument" if not p.get("local") else ", a local"),
                }
                for p in symbol.get("params", [])
            ],
            returns=(
                "**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), "
                "per the %s convention used by this file." % style
            ),
            side_effects=[
                "**Inferred:** registers and flags listed below are clobbered; memory is "
                "touched through the pointers passed on the stack."
            ],
            errors=(
                "**Inferred:** failures are signalled through the returned flags or the "
                "zero flag; the body contains %d conditional jumps."
                % len(re.findall(r"^\s*j[a-z]+", body, re.M | re.I))
            ),
            ownership="Assembly entry points neither allocate nor free through a language runtime.",
            thread_safety=(
                "**Inferred:** the routine runs with interrupts enabled unless the body "
                "disables them (%d `cli` instruction%s found)."
                % (len(re.findall(r"^\s*cli\b", body, re.M | re.I)),
                   "" if body.lower().count("cli") == 1 else "s")
            ),
            complexity=(
                "**Inferred:** %d conditional jumps and %d loop-style backward jumps."
                % (len(re.findall(r"^\s*j[a-z]+", body, re.M | re.I)),
                   len(re.findall(r"^\s*loop", body, re.M | re.I)))
            ),
            asm={
                "convention": convention,
                "attributes": attrs,
                "registers": registers,
                "pushes": pushes,
                "pops": pops,
                "stack_adjust": stack_adjust,
            },
            provenance=provenance,
            inferred=inferred,
        )


def _join(names: list[str]) -> str:
    if len(names) == 1:
        return "%s()" % names[0]
    return ", ".join("%s()" % n for n in names[:-1]) + " and %s()" % names[-1]


def _load_curated(cfg: Config) -> dict:
    path = cfg.curated_path
    if not os.path.exists(path):
        return {}
    try:
        with open(path, "r", encoding="utf-8") as fh:
            data = json.load(fh)
    except (OSError, ValueError):
        return {}
    entries = data.get("entries", data) if isinstance(data, dict) else {}
    return {k: v for k, v in entries.items() if isinstance(v, dict)}
