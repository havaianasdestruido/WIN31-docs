"""CLI: ``python -m docgen --config docgen.yaml``

Phases: inventory (whole repo) -> parse scoped modules -> optional libclang
enrichment -> cross-reference indexing -> descriptions merge -> page
generation -> index.json + INVENTORY.md + COVERAGE.md + compile_commands.json.
Validation runs separately via ``python -m docgen.validate``.
"""
from __future__ import annotations

import argparse
import json
import subprocess
import sys
from pathlib import Path

from .asmparser import parse_asm_file
from .clangpass import clang_definitions, libclang_available
from .config import find_repo_root, load_config
from .cparser import parse_c_file
from .describer import merge_descriptions
from .generator import Generator
from .indexer import build_lookup, gather_macro_aliases, index_references, resolve
from .inventory import inventory as build_inventory
from .util import count_secret_mentions, read_source

C_EXTS = {".c", ".h", ".cc", ".cpp", ".cxx", ".hpp", ".hh", ".hxx", ".inl", ".ipp"}
ASM_EXTS = {".asm", ".s"}


def git_commit(root: Path) -> str:
    try:
        out = subprocess.run(["git", "rev-parse", "HEAD"], cwd=root,
                             capture_output=True, text=True, timeout=10)
        return out.stdout.strip() if out.returncode == 0 else ""
    except Exception:
        return ""


def collect_scoped_files(root: Path, generate_dirs: list[str], exclude: list[str]) -> list[Path]:
    files: list[Path] = []
    for base in generate_dirs:
        base_path = (root / base)
        if base_path.is_file():
            files.append(base_path.resolve())
            continue
        for path in sorted(base_path.rglob("*")):
            if not path.is_file():
                continue
            if path.suffix.lower() in C_EXTS or path.suffix.lower() in ASM_EXTS or path.suffix.upper() in {".ASM"}:
                if not any(part in {"node_modules", ".docusaurus"} for part in path.parts):
                    files.append(path.resolve())
    return sorted(set(files))


def base_for(root: Path, path: Path, generate_dirs: list[str]) -> str:
    rel = path.relative_to(root).as_posix()
    for base in generate_dirs:
        bp = (root / base)
        if bp.is_file() and path.resolve() == bp.resolve():
            return base
        if rel == base or rel.startswith(base.rstrip("/") + "/"):
            return base
    return str(path.parent.relative_to(root).as_posix())


def build_coverage_body(stats: dict) -> str:
    lines = [
        f"# Coverage report — {stats['project']}",
        "",
        f"Generated deterministically from commit `{stats['commit'] or 'unknown'}` (no timestamps; re-running on the same commit is byte-identical).",
        "",
        "| Metric | Count |",
        "| --- | --- |",
        f"| Repository source files inventoried (.c/.h/.cc/.cpp/.cxx/.hpp/.hh/.hxx/.inl/.ipp/.s/.asm/.inc) | {stats['inventory_source_files']} |",
        f"| Repository source lines inventoried | {stats['inventory_source_lines']} |",
        f"| Scoped files parsed for this site | {stats['scoped_files']} |",
        f"| Scoped lines parsed | {stats['scoped_lines']} |",
        f"| Functions documented (definitions with pages) | {stats['definitions']} |",
        f"| External prototypes documented | {stats['prototypes']} |",
        f"| Lambdas documented inside parent pages | {stats['lambdas']} |",
        f"| Confirmed references | {stats['refs_confirmed']} |",
        f"| Possible references | {stats['refs_possible']} |",
        f"| Generated pages in scope | {stats['pages']} |",
        f"| Files parsed in degraded mode | {stats['degraded_files']} |",
        f"| Stale descriptions regenerated this run | {len(stats['stale'])} |",
        f"| Credential-shaped assignments redacted in prose (count only) | {stats['secret_mentions']} |",
        "",
        "## Parse methods",
        "",
    ]
    for method, count in sorted(stats["parse_methods"].items()):
        lines.append(f"- `{method}`: {count} files")
    lines += ["", "## Degraded files", ""]
    if stats["degraded_list"]:
        for f in stats["degraded_list"]:
            lines.append(f"- `{f}`")
    else:
        lines.append("- None.")
    lines += ["", "## Scope and limitations", ""]
    for item in stats["limitations"]:
        lines.append(f"- {item}")
    if stats["stale"]:
        lines += ["", "## Stale descriptions regenerated", ""]
        for sid in stats["stale"]:
            lines.append(f"- `{sid}`")
    lines.append("")
    return "\n".join(lines)


def main(argv=None) -> int:
    ap = argparse.ArgumentParser(prog="docgen")
    ap.add_argument("--config", default="docgen.yaml")
    ap.add_argument("--skip-clang", action="store_true",
                    help="skip the optional libclang enrichment pass")
    ap.add_argument("--inventory-only", action="store_true")
    args = ap.parse_args(argv)

    config_path = Path(args.config)
    if not config_path.is_absolute():
        config_path = Path.cwd() / config_path
    root = find_repo_root(config_path)
    cfg = load_config(config_path)
    tool_dir = config_path.resolve().parent
    commit = git_commit(root)
    exclude = cfg.get("exclude", [])
    source_dirs = cfg.get("source_dirs", ["."])
    generate_dirs = cfg.get("generate_dirs", source_dirs)
    docs_dir = root / cfg.get("docs_dir", "docs-site/docs")

    # Phase 1: whole-repo inventory
    inv = build_inventory(root, source_dirs, exclude)
    inv_lines = [
        f"# Inventory — {cfg.get('project_name', 'project')}",
        "",
        f"Commit: `{commit or 'unknown'}`. Extensions matched case-insensitively (this tree uses upper-case `.C`/`.ASM`/...).",
        "",
        "| Extension | Files | Lines |",
        "| --- | --- | --- |",
    ]
    for ext, data in sorted(inv["by_extension"].items()):
        inv_lines.append(f"| `{ext}` | {data['files']} | {data['lines']} |")
    inv_lines += [
        "",
        f"- Total source files: **{inv['source_files']}**",
        f"- Total source lines: **{inv['source_lines']}**",
        f"- Files scanned (all types): {inv['total_files_scanned']}",
        "",
        "## Files per top-level tree",
        "",
        "| Tree | Files |",
        "| --- | --- |",
    ]
    for area, count in sorted(inv["per_top_level"].items()):
        inv_lines.append(f"| `{area}` | {count} |")
    inv_lines += ["", f"Build files detected: {len(inv['build_files'])} (see ASSUMPTIONS.md for the historic NMAKE/MS C build).", ""]
    (tool_dir / "INVENTORY.md").write_text("\n".join(inv_lines), encoding="utf-8")
    print(f"inventory: {inv['source_files']} source files, {inv['source_lines']} lines")
    if args.inventory_only:
        return 0

    # Phase 2: parse scoped files
    scoped = collect_scoped_files(root, generate_dirs, exclude)
    symbols = []
    facts_by_file: dict = {}
    file_symbols: dict[str, list] = {}
    compile_commands = []
    degraded_list: list[str] = []
    parse_methods: dict[str, int] = {}
    scoped_lines = 0
    secret_mentions = 0
    clang_ok = libclang_available() and not args.skip_clang
    include_dirs = [str(root / d) for d in cfg.get("include_dirs", [])]
    for path in scoped:
        rel = path.relative_to(root).as_posix()
        base = base_for(root, path, generate_dirs)
        text = read_source(path)
        scoped_lines += text.count("\n") + 1
        secret_mentions += count_secret_mentions(text)
        ext = path.suffix.lower()
        if ext in ASM_EXTS or path.suffix.upper() == ".ASM":
            file_syms, facts = parse_asm_file(path, rel, base)
            facts.module = file_syms[0].module if file_syms else Path(base).name.lower()
        else:
            file_syms, facts = parse_c_file(path, rel, base)
            facts.module = file_syms[0].module if file_syms else Path(base).name.lower()
        parse_methods[facts.parse_method] = parse_methods.get(facts.parse_method, 0) + 1
        # libclang enrichment / degraded detection for C/C++
        if ext in C_EXTS and clang_ok:
            clang_defs = clang_definitions(path, include_dirs, facts.language)
            ts_defs = {s.name for s in file_syms if s.kind not in ("prototype", "lambda")}
            for s in file_syms:
                if s.name in clang_defs:
                    s.usr = clang_defs[s.name]
            if ts_defs and not ts_defs.issubset(set(clang_defs)):
                facts.degraded = True
        elif ext in C_EXTS and not clang_ok:
            # without libclang every C file is, by definition, not libclang-parsed
            if facts.parse_method != "tree-sitter":
                facts.degraded = True
        if facts.degraded:
            degraded_list.append(rel)
        facts_by_file[rel] = facts
        file_symbols[rel] = file_syms
        symbols.extend(file_syms)
        if ext in C_EXTS:
            compile_commands.append({
                "directory": str(root),
                "file": rel,
                "arguments": ["clang", "-x", "c++" if facts.language == "C++" else "c",
                              "-std=c89", "-Wno-everything", "-fsyntax-only", rel],
            })
    (tool_dir / "compile_commands.json").write_text(
        json.dumps(compile_commands, indent=2) + "\n", encoding="utf-8")

    # Phase 3: cross-references
    lookup = build_lookup(symbols)
    macro_aliases = gather_macro_aliases(facts_by_file)
    refs = index_references(root, scoped, symbols, file_symbols, macro_aliases)

    # regenerated lookup may need prototype->definition resolution sanity:
    calls_by_symbol: dict[str, list[str]] = {}
    for r in refs:
        if r.enclosing_id:
            calls_by_symbol.setdefault(r.enclosing_id, []).append(r.target_key)

    globals_by_file = {rel: [g["name"] for g in facts.globals] for rel, facts in facts_by_file.items()}

    # Phase 4: descriptions
    descriptions, stale = merge_descriptions(
        symbols, tool_dir / "descriptions", globals_by_file, calls_by_symbol)

    # Phase 5/6: generation
    gen = Generator(root, docs_dir, cfg, commit, symbols, refs, facts_by_file, descriptions, lookup)
    definitions = len([s for s in symbols if s.kind not in ("prototype", "lambda")])
    prototypes = len([s for s in symbols if s.kind == "prototype"])
    stats = {
        "project": cfg.get("project_name", "project"),
        "commit": commit,
        "inventory_source_files": inv["source_files"],
        "inventory_source_lines": inv["source_lines"],
        "scoped_files": len(scoped),
        "scoped_lines": scoped_lines,
        "definitions": definitions,
        "prototypes": prototypes,
        "lambdas": len([s for s in symbols if s.kind == "lambda"]),
        "refs_confirmed": len([r for r in refs if r.confidence == "confirmed"]),
        "refs_possible": len([r for r in refs if r.confidence == "possible"]),
        "pages": len(gen.pages),
        "degraded_files": len(degraded_list),
        "degraded_list": sorted(degraded_list),
        "stale": stale,
        "secret_mentions": secret_mentions,
        "parse_methods": dict(sorted(parse_methods.items())),
        "libclang_available": clang_ok,
        "limitations": cfg.get("limitations", []),
    }
    coverage_body = build_coverage_body(stats)
    gen.write_all(coverage_body, inv)
    (tool_dir / "COVERAGE.md").write_text(coverage_body, encoding="utf-8")

    # index.json for validation (deterministic ordering)
    index_symbols = []
    for s in sorted(symbols, key=lambda x: (x.file, x.start_line, x.name)):
        d = s.to_dict()
        page = gen.pages.get(s.symbol_id)
        d["page_slug"] = page["slug"] if page else ""
        d["merged_prototype"] = s.symbol_id not in gen.pages and s.kind == "prototype"
        index_symbols.append(d)
    index = {
        "commit": commit,
        "symbols": index_symbols,
        "references": [r.to_dict() for r in sorted(refs, key=lambda r: (r.source_file, r.line, r.target_key))],
        "descriptions": {k: descriptions[k] for k in sorted(descriptions)},
        "scoped_files": [p.relative_to(root).as_posix() for p in scoped],
        "facts": {rel: {"globals": f.globals, "structs": f.structs, "enums": f.enums,
                        "macros": f.macros, "externs": f.externs, "language": f.language,
                        "parse_method": f.parse_method, "degraded": f.degraded}
                  for rel, f in sorted(facts_by_file.items())},
        "stats": stats,
        "inventory": inv,
    }
    (tool_dir / "index.json").write_text(
        json.dumps(index, indent=1, ensure_ascii=False, sort_keys=True) + "\n", encoding="utf-8")
    print(f"parsed {len(scoped)} scoped files: {definitions} definitions, {prototypes} prototypes, "
          f"{stats['lambdas']} lambdas; refs confirmed={stats['refs_confirmed']} possible={stats['refs_possible']}; "
          f"degraded={len(degraded_list)}; stale descriptions={len(stale)}")
    print(f"generated {len(gen.pages)} function pages under {docs_dir}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
