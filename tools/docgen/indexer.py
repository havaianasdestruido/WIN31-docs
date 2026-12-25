"""Phase 2: parse the corpus and build the canonical symbol index.

Definitions are never merged: two same-named functions in different programs
remain two pages. Repeated prototypes are attached to a matching definition,
and repeated external declarations/macros are represented by one canonical
page with their additional source locations recorded as declarations/variants.
"""
from __future__ import annotations

from dataclasses import dataclass, field
from pathlib import Path
import re

try:
    from . import discovery as disc
    from .asm_parser import asm_file_degraded, parse_asm_file
    from .c_parser import c_file_degraded, parse_c_file
    from .common import Language, Symbol, SymbolKind, short_hash
    from .macro_parser import parse_macros
except ImportError:  # pragma: no cover - direct script compatibility
    import discovery as disc
    from asm_parser import asm_file_degraded, parse_asm_file
    from c_parser import c_file_degraded, parse_c_file
    from common import Language, Symbol, SymbolKind, short_hash
    from macro_parser import parse_macros


@dataclass
class Index:
    symbols: list[Symbol] = field(default_factory=list)
    by_id: dict = field(default_factory=dict)
    by_name: dict = field(default_factory=dict)
    by_file: dict = field(default_factory=dict)
    raw_symbols: list[Symbol] = field(default_factory=list)
    all_files: list[str] = field(default_factory=list)
    degraded_files: list[str] = field(default_factory=list)
    parse_errors: dict = field(default_factory=dict)
    tree_sitter_available: bool = False
    tree_sitter_files: int = 0
    tree_sitter_recovery_symbols: int = 0

    def add(self, sym: Symbol):
        self.symbols.append(sym)
        self.by_id[sym.id] = sym
        self.by_name.setdefault(sym.name, []).append(sym)
        self.by_file.setdefault(sym.file, []).append(sym)

    def rebuild(self):
        self.by_id = {s.id: s for s in self.symbols}
        self.by_name = {}
        self.by_file = {}
        for s in self.symbols:
            self.by_name.setdefault(s.name, []).append(s)
            self.by_file.setdefault(s.file, []).append(s)


def _location(sym: Symbol, include_definition: bool = False) -> dict:
    value = {
        "id": sym.id, "file": sym.file, "line": sym.line_start,
        "line_end": sym.line_end, "signature": sym.signature,
        "conditions": list(sym.conditions),
    }
    if include_definition:
        value["definition"] = sym.definition
    return value


def _macro_invocation(sym: Symbol, macro_names: set[str]) -> bool:
    """Recognise declarations such as ``DECLARE_HANDLE(HWND);``.

    These are macro invocations with an empty return-type prefix, not C
    prototypes. A real prototype such as ``void *malloc(size_t)`` has a
    non-empty return type and is retained even when a macro with the same name
    exists elsewhere in the corpus.
    """
    return (not sym.is_definition and sym.kind == SymbolKind.PROTOTYPE
            and sym.name in macro_names and not sym.return_type.strip())


def _parameter_type_key(parameter) -> str:
    """Normalise the type portion extracted from a C/C++ parameter."""
    value = " ".join((parameter.type or "").split())
    # Parameter names have already been removed by the lexer. Normalise the
    # punctuation commonly used in legacy declarations without changing the
    # case-sensitive spelling of user-defined types.
    value = re.sub(r"\s*([*&])\s*", r"\1", value)
    value = re.sub(r"\s*,\s*", ",", value)
    value = re.sub(r"\s*<\s*", "<", value)
    value = re.sub(r"\s*>\s*", ">", value)
    value = re.sub(r"\s*::\s*", "::", value)
    # Top-level const/volatile on a by-value parameter does not distinguish
    # overloads. References and pointers retain all qualifiers.
    if "*" not in value and "&" not in value:
        value = re.sub(r"^(?:const|volatile)\s+", "", value)
        value = re.sub(r"\s+(?:const|volatile)$", "", value)
    return value.strip()


def _compatible_definition(prototype: Symbol, definition: Symbol) -> bool:
    if prototype.language != definition.language:
        return False
    if prototype.qualified_name != definition.qualified_name and prototype.name != definition.name:
        return False
    # Static functions are file-local. Do not attach a header declaration to a
    # static function in an unrelated file.
    if definition.linkage == "static" and prototype.file != definition.file:
        return False
    # Where both sides have a parameter list, a count mismatch is useful
    # evidence against a match. K&R declarations may have bare names, so only
    # reject when both lists are explicitly non-empty and counts differ.
    if prototype.params and definition.params and len(prototype.params) != len(definition.params):
        return False
    if prototype.language == Language.CPP and prototype.params and definition.params:
        left = [_parameter_type_key(p) for p in prototype.params]
        right = [_parameter_type_key(p) for p in definition.params]
        # Unknown types (for example, error-recovery output) cannot disprove a
        # match. Known types must agree; this keeps C++ overloads separate.
        for a, b in zip(left, right):
            if a and b and a != b:
                return False
    return True


def _ensure_unique_ids(raw: list[Symbol]) -> None:
    """Disambiguate identical declarations in separate conditional branches."""
    seen: dict[str, int] = {}
    for sym in raw:
        base = sym.id
        count = seen.get(base, 0) + 1
        seen[base] = count
        if count > 1:
            suffix = short_hash(f"{sym.file}:{sym.line_start}:{sym.kind.value}:{sym.signature}", 8)
            candidate = f"{base}-{suffix}"
            if candidate in seen:
                candidate = f"{candidate}-{count}"
            sym.id = candidate
            seen[candidate] = 1


def canonicalize(raw: list[Symbol]) -> tuple[list[Symbol], dict]:
    """Return canonical symbols and a small consolidation report."""
    _ensure_unique_ids(raw)
    macros = [s for s in raw if s.kind == SymbolKind.MACRO]
    macro_names = {s.name for s in macros}
    definitions = [s for s in raw if s.is_definition and s.kind != SymbolKind.MACRO]
    prototypes = [s for s in raw if not s.is_definition and s.kind != SymbolKind.MACRO]
    by_name: dict[tuple, list[Symbol]] = {}
    for definition in definitions:
        by_name.setdefault((definition.language, definition.qualified_name), []).append(definition)
        by_name.setdefault((definition.language, definition.name), []).append(definition)
    for values in by_name.values():
        values.sort(key=lambda s: (s.file, s.line_start, s.id))

    canonical: list[Symbol] = list(definitions)
    matched_prototypes = 0
    macro_invocations = 0
    external_candidates: list[Symbol] = []
    for prototype in prototypes:
        if _macro_invocation(prototype, macro_names):
            macro_invocations += 1
            continue
        candidates = by_name.get((prototype.language, prototype.qualified_name), [])
        if not candidates:
            candidates = by_name.get((prototype.language, prototype.name), [])
        candidates = [d for d in candidates if _compatible_definition(prototype, d)]
        if candidates:
            definition = candidates[0]
            definition.declarations.append(_location(prototype))
            definition.external = False
            matched_prototypes += 1
        else:
            external_candidates.append(prototype)

    # C has no overloads. For C++ retain the signature in the key so overloads
    # remain distinct. Grouping repeated external declarations is semantically
    # lossless because all source locations are retained on the canonical page.
    external_groups: dict[tuple, list[Symbol]] = {}
    for prototype in external_candidates:
        if prototype.language == Language.CPP:
            key = (prototype.language, prototype.qualified_name, prototype.signature)
        else:
            key = (prototype.language, prototype.qualified_name)
        external_groups.setdefault(key, []).append(prototype)
    for group in external_groups.values():
        group.sort(key=lambda s: (s.file, s.line_start, s.id))
        first = group[0]
        first.external = True
        if first.kind != SymbolKind.OPERATOR:
            first.kind = SymbolKind.PROTOTYPE
        first.declarations.extend(_location(s) for s in group[1:])
        canonical.append(first)

    # Function-like macros are APIs rather than independently linkable
    # functions. Keep one page per language/name and preserve every variant,
    # including its raw definition, on that page.
    macro_groups: dict[tuple, list[Symbol]] = {}
    for macro in macros:
        macro_groups.setdefault((macro.language, macro.name), []).append(macro)
    for group in macro_groups.values():
        group.sort(key=lambda s: (s.file, s.line_start, s.id))
        first = group[0]
        first.variants.extend(_location(s, include_definition=True) for s in group[1:])
        canonical.append(first)

    canonical.sort(key=lambda s: (s.file, s.line_start, s.qualified_name, s.id))
    report = {
        "raw_symbols": len(raw),
        "definitions": len(definitions),
        "prototypes": len(prototypes),
        "matched_prototypes": matched_prototypes,
        "macro_invocations_excluded": macro_invocations,
        "external_symbols": len(external_groups),
        "macro_definitions": len(macros),
        "canonical_symbols": len(canonical),
        "macro_pages": len(macro_groups),
    }
    return canonical, report


def index_corpus(root: Path, entries, verbose: bool = False,
                 use_tree_sitter: bool = True) -> Index:
    index = Index()
    index.all_files = [entry.rel_path for entry in entries]
    index.parser_modes = {"libclang": "not integrated", "tree-sitter": "disabled"}
    total = len(entries)
    for n, entry in enumerate(entries, 1):
        if verbose and n % 200 == 0:
            print(f"  indexed {n}/{total} files")
        try:
            text = disc.read_entry(entry)
        except Exception as ex:  # pragma: no cover - filesystem failure
            index.degraded_files.append(entry.rel_path)
            index.parse_errors[entry.rel_path] = f"read: {ex}"
            continue
        syms: list[Symbol] = []
        try:
            if entry.language in (Language.C, Language.CPP):
                degraded = c_file_degraded(text)
                if degraded and entry.rel_path not in index.degraded_files:
                    index.degraded_files.append(entry.rel_path)
                syms += parse_c_file(entry.rel_path, text, entry.language, degraded=degraded)
                if use_tree_sitter and entry.language in (Language.C, Language.CPP):
                    try:
                        from .tree_sitter_parser import available, recover_c_symbols
                    except ImportError:  # pragma: no cover
                        from tree_sitter_parser import available, recover_c_symbols
                    if available():
                        index.tree_sitter_available = True
                        index.tree_sitter_files += 1
                        recovered = recover_c_symbols(entry.rel_path, text, entry.language, syms)
                        syms += recovered
                        index.tree_sitter_recovery_symbols += len(recovered)
                        index.parser_modes["tree-sitter"] = "Python recovery enabled"
                    else:
                        index.parser_modes["tree-sitter"] = "Python modules unavailable; lexical fallback used"
                syms += parse_macros(entry.rel_path, text, entry.language)
            elif entry.language in (Language.ASM, Language.ASM_INC):
                if asm_file_degraded(text) and entry.rel_path not in index.degraded_files:
                    index.degraded_files.append(entry.rel_path)
                syms += parse_asm_file(entry.rel_path, text, entry.language)
        except Exception as ex:  # keep the rest of the corpus deterministic
            index.degraded_files.append(entry.rel_path)
            index.parse_errors[entry.rel_path] = f"parse: {type(ex).__name__}: {ex}"
            syms = []
        for s in syms:
            s.source_hash = short_hash(s.definition)
            index.raw_symbols.append(s)

    canonical, report = canonicalize(index.raw_symbols)
    index.symbols = canonical
    index.rebuild()
    index.consolidation = report
    return index
