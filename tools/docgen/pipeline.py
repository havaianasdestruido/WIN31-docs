"""Command-line orchestration for the seven documentation phases."""
from __future__ import annotations

import argparse
import json
import sys
from pathlib import Path

import yaml

try:
    from . import discovery as disc
    from .asm_parser import detect_dialects
    from .common import Confidence, Language, SymbolKind
    from .descriptions import build_descriptions
    from .indexer import index_corpus
    from .pagegen import PageGenerator
    from .site import write_site
    from .xref import build_xrefs
except ImportError:  # pragma: no cover
    import discovery as disc
    from asm_parser import detect_dialects
    from common import Confidence, Language, SymbolKind
    from descriptions import build_descriptions
    from indexer import index_corpus
    from pagegen import PageGenerator
    from site import write_site
    from xref import build_xrefs


FUNCTION_KINDS = {
    SymbolKind.FUNCTION, SymbolKind.STATIC_FUNCTION, SymbolKind.INLINE_FUNCTION,
    SymbolKind.METHOD, SymbolKind.CONSTRUCTOR, SymbolKind.DESTRUCTOR,
    SymbolKind.OPERATOR, SymbolKind.LAMBDA, SymbolKind.PROTOTYPE,
}


def load_config(config_path: str | Path) -> tuple[dict, Path]:
    path = Path(config_path).resolve()
    with path.open(encoding="utf-8") as handle:
        config = yaml.safe_load(handle) or {}
    if "repo_root" in config:
        root = (path.parent / config["repo_root"]).resolve()
    else:
        root = Path.cwd().resolve()
    try:
        config["_config_path"] = path.relative_to(root).as_posix()
    except ValueError:
        config["_config_path"] = str(path)
    return config, root


def _write(root: Path, relative: str, content: str):
    path = root / relative
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(content, encoding="utf-8", newline="\n")


def _inventory(config: dict, root: Path, entries) -> dict:
    inventory = disc.build_inventory(entries)
    excluded = config.get("exclude", [])
    auxiliary: dict[str, int] = {}
    for path in root.rglob("*"):
        if not path.is_file() or path.suffix.lower() not in disc.AUXILIARY_EXTS:
            continue
        rel = str(path.relative_to(root)).replace("\\", "/")
        if disc.is_excluded(rel, excluded):
            continue
        auxiliary[path.suffix.lower()] = auxiliary.get(path.suffix.lower(), 0) + 1
    inventory["auxiliary_files"] = auxiliary
    dialects: dict[str, int] = {}
    for entry in entries:
        if entry.language not in (Language.ASM, Language.ASM_INC):
            continue
        try:
            found = detect_dialects(disc.read_entry(entry))
        except Exception:
            found = {"unreadable"}
        for dialect in found:
            dialects[dialect] = dialects.get(dialect, 0) + 1
    inventory["assembly_dialect_files"] = dict(sorted(dialects.items()))
    inventory["entries"] = sorted(inventory["entries"], key=lambda e: e["rel_path"])
    _write(root, "tools/docgen/inventory.json",
           json.dumps(inventory, indent=2, sort_keys=True) + "\n")
    lines = [
        "# Source inventory", "",
        f"Project: **{config['project_name']}**", "",
        "The primary corpus follows the requested extensions: `.c`, `.h`, `.cc`, `.cpp`, "
        "`.cxx`, `.hpp`, `.hh`, `.hxx`, `.inl`, `.ipp`, `.s` and `.asm`. Assembly `.inc` "
        "files are reported separately as auxiliary includes.", "",
        f"- Primary source files: **{inventory['total_files']}**",
        f"- Primary source lines: **{inventory['total_lines']}**", "",
        "| Language | Files | Lines | Bytes |", "|---|---:|---:|---:|",
    ]
    for language, values in sorted(inventory["by_language"].items()):
        lines.append(f"| {language} | {values['files']} | {values['lines']} | {values['bytes']} |")
    lines += ["", "## Auxiliary include files", ""]
    lines.extend(f"- `{ext}`: {count}" for ext, count in sorted(auxiliary.items()))
    lines += ["", "## Assembly dialect file counts", ""]
    lines.extend(f"- {dialect}: {count}" for dialect, count in sorted(dialects.items()))
    lines += ["", "## Exclusions", ""]
    lines.extend(f"- `{item}`" for item in excluded)
    lines.append("")
    _write(root, config["output"]["inventory_file"], "\n".join(lines))
    return inventory


def _compile_commands(config: dict, root: Path, entries) -> None:
    commands = []
    for entry in entries:
        if entry.language in (Language.C, Language.CPP):
            command = f"cc -fsyntax-only -std=gnu89 -I{root} {entry.rel_path}"
        else:
            command = f"masm /Fl {entry.rel_path}"
        commands.append({
            "directory": str(root), "file": entry.rel_path, "command": command,
            "degraded": True, "note": "Synthesized flags; no canonical target build is available.",
        })
    _write(root, "compile_commands.json", json.dumps(commands, indent=2, sort_keys=True) + "\n")


def _coverage(config: dict, index, references, inventory: dict, description_report: dict) -> dict:
    functions = [s for s in index.symbols if s.kind in FUNCTION_KINDS]
    definitions = [s for s in functions if s.is_definition]
    external = [s for s in functions if not s.is_definition]
    macros = [s for s in index.symbols if s.kind == SymbolKind.MACRO]
    confirmed = sum(ref.confidence == Confidence.CONFIRMED for ref in references)
    possible = sum(ref.confidence == Confidence.POSSIBLE for ref in references)
    degraded = sorted(set(index.degraded_files))
    tree_sitter = getattr(index, "tree_sitter_available", False)
    parser_mode = (
        "deterministic lexical scanner with Python tree-sitter recovery; libclang/ctags not integrated"
        if tree_sitter else
        "deterministic pure-Python lexical fallback; libclang/ctags unavailable or tree-sitter disabled"
    )
    return {
        "project": config["project_name"],
        "source_files": inventory["total_files"],
        "source_lines": inventory["total_lines"],
        "functions_documented": len(functions),
        "function_definitions": len(definitions),
        "external_declarations": len(external),
        "function_like_macros": len(macros),
        "canonical_symbols": len(index.symbols),
        "confirmed_references": confirmed,
        "possible_references": possible,
        "total_references": len(references),
        "files_parsed_in_degraded_mode": degraded,
        "degraded_file_count": len(degraded),
        "descriptions": description_report,
        "parser_mode": parser_mode,
        "tree_sitter": {
            "available": tree_sitter,
            "files_processed": getattr(index, "tree_sitter_files", 0),
            "recovery_symbols": getattr(index, "tree_sitter_recovery_symbols", 0),
        },
        "consolidation": getattr(index, "consolidation", {}),
        "validation": {"status": "not run"},
        "lighthouse": {"status": "not measured"},
        "limitations": [
            "The lexical scanner and independent regex counter are not target-compiling C/C++ parsers; tree-sitter recovery is error-tolerant, not target compilation.",
            "Files with unbalanced lexical braces or unterminated assembly constructs use conservative recovery and are listed above.",
            "Repeated external declarations are consolidated; all their source locations are retained.",
            "Function-like macros are consolidated by language and name; source variants are retained on the canonical page.",
            "No claim of dead code is made when no references are detected.",
            "Lighthouse scores require a separate browser audit and are not guessed.",
        ],
    }


def _write_static_docs(config: dict, root: Path, coverage: dict):
    readme = """# WIN31 source documentation pipeline

This repository contains a deterministic Python pipeline that generates a
Docusaurus site for the original Windows 3.1 C and assembly corpus. It does not
modify any original source file.

## Generate

```bash
python3 -m venv .venv
. .venv/bin/activate
pip install -r tools/docgen/requirements.txt
python -m docgen --config docgen.yaml
```

The command performs discovery, parsing/indexing, cross-references, cached
descriptions, page generation, reports and validation. Output is deterministic;
rerunning with unchanged inputs produces the same generated files.

## Build the site

```bash
npm --prefix docs-site ci
npm --prefix docs-site run build
```

`npm run build` runs the generator and validator through npm's `prebuild` script,
then builds Docusaurus with broken links set to throw. Generated Markdown and
search data are ignored by Git and recreated locally and in CI.

## Tests and reports

```bash
. .venv/bin/activate
pytest -q tools/docgen/tests
```

See `INVENTORY.md`, `COVERAGE.md`, `ASSUMPTIONS.md`, and the generated coverage
page for counts, degraded files, reference confidence and limitations. The
pipeline uses a deterministic lexical scanner, with optional Python tree-sitter
recovery when the pinned wheels are installed. libclang and ctags are not
integrated; the independent validation counter remains a regex fallback.
"""
    if not (root / "README.md").exists():
        _write(root, "README.md", readme)
    assumptions = f"""# Assumptions and parser mode

- Repository: `{config['repo_url']}`; source links are pinned to commit `{config['commit']}`.
- The primary corpus is the requested C/C++/Assembly extension set. `.inc` files are auxiliary includes and are counted separately.
- No existing C, C++ or assembly source file is edited by the pipeline.
- The deterministic lexical scanner is always available. Optional Python tree-sitter recovery is used when the pinned wheels are installed; libclang and ctags are not integrated. Files needing conservative recovery are listed in `COVERAGE.md`.
- `compile_commands.json` contains synthesized flags for reproducibility, not a claim that the 16-bit target programs were compiled. The repository has per-module MAKEFILEs and no single canonical build command.
- C/C++ declarations and definitions are consolidated so a prototype does not create a second page for an existing definition. Distinct definitions are never merged.
- Repeated external declarations and function-like macros are represented by canonical pages with all additional locations/variants retained.
- Assembly parsing recognizes MASM `PROC/ENDP`, WIN16 `cProc/cEnd`, GAS/TMS `.globl`, NASM `global`, macros and direct-call labels. Local jump labels alone are not functions.
- Descriptions use source comments and explicit source facts. Uncertain observations are labelled **Inferred**; no behavioral guarantee is invented.
- Docusaurus {config.get('docusaurus_version', '3.10.2')} and React 19.3.1 are pinned from the npm registry. The official documentation page fetch was unavailable in this environment; registry metadata and a local build are the configuration checks.
- Credential-like text is redacted from generated excerpts and counted in the report. No secret publishing is intended.
- Lighthouse is a separate browser measurement. It is reported as not measured unless an audit was actually run.
"""
    _write(root, config["output"]["assumptions_file"], assumptions)


def _coverage_markdown(coverage: dict) -> str:
    lines = [
        "# Coverage and validation report", "",
        f"Functions documented: **{coverage['functions_documented']}** "
        f"({coverage['function_definitions']} definitions, {coverage['external_declarations']} external declarations).", "",
        f"Function-like macros: **{coverage['function_like_macros']}**.", "",
        f"References: **{coverage['confirmed_references']} confirmed** and "
        f"**{coverage['possible_references']} possible** ({coverage['total_references']} total).", "",
        f"Source files: **{coverage['source_files']}**; source lines: **{coverage['source_lines']}**.", "",
        f"Files parsed in degraded mode: **{coverage['degraded_file_count']}**.", "",
        "## Degraded files", "",
    ]
    lines.extend(f"- `{file}`" for file in coverage["files_parsed_in_degraded_mode"])
    if not coverage["files_parsed_in_degraded_mode"]:
        lines.append("- None detected.")
    lines += ["", "## Validation", "", f"Status: **{coverage['validation'].get('status', 'not run')}**.", ""]
    for key, value in sorted(coverage["validation"].items()):
        if key != "status":
            lines.append(f"- {key}: {value}")
    lines += ["", "## Lighthouse", "", f"Status: **{coverage['lighthouse'].get('status', 'not measured')}**.", ""]
    lines += ["## Known limitations", ""]
    lines.extend(f"- {item}" for item in coverage["limitations"])
    lines.append("")
    return "\n".join(lines)


def run(config_path: str | Path, source_dirs: list[str] | None = None,
        validate: bool = True) -> dict:
    config, root = load_config(config_path)
    if source_dirs is not None:
        config["source_dirs"] = source_dirs
    progress_path = root / config["output"]["progress_file"]
    progress: dict = {"phases": {}}

    def mark(phase: str, **values):
        progress["phases"][phase] = values
        progress_path.parent.mkdir(parents=True, exist_ok=True)
        progress_path.write_text(json.dumps(progress, indent=2, sort_keys=True) + "\n", encoding="utf-8")

    mark("discovery", status="running")
    entries = disc.discover(root, config.get("source_dirs", ["."]), config.get("exclude", []))
    inventory = _inventory(config, root, entries)
    _compile_commands(config, root, entries)
    mark("discovery", status="complete", files=len(entries), lines=inventory["total_lines"])

    mark("index", status="running")
    index = index_corpus(root, entries, verbose=True,
                         use_tree_sitter=config.get("use_tree_sitter", True))
    mark("index", status="complete", symbols=len(index.symbols), raw_symbols=len(index.raw_symbols),
         degraded_files=len(index.degraded_files))

    mark("cross_references", status="running")
    references = build_xrefs(index, entries, root, verbose=True)
    mark("cross_references", status="complete", references=len(references))

    mark("descriptions", status="running")
    description_report, stale, descriptions = build_descriptions(
        index, root, root / config["output"]["descriptions_dir"], {})
    mark("descriptions", status="complete", **description_report)

    coverage = _coverage(config, index, references, inventory, description_report)
    _write_static_docs(config, root, coverage)
    _write(root, config["output"]["coverage_file"], _coverage_markdown(coverage))
    write_site(config, root)

    mark("pages", status="running")
    generator = PageGenerator(config, root, index, descriptions, references, coverage)
    manifest = generator.generate()
    coverage["redactions"] = manifest.get("redactions", 0)
    _write(root, config["output"]["coverage_file"], _coverage_markdown(coverage))
    mark("pages", status="complete", pages=len(manifest["pages"]), snippets=len(manifest["snippets"]))

    if validate:
        try:
            from .validate import validate_generated
        except ImportError:  # pragma: no cover
            from validate import validate_generated
        validation = validate_generated(config, root, index=index, references=references,
                                        manifest=manifest)
        coverage["validation"] = validation
        _write(root, config["output"]["coverage_file"], _coverage_markdown(coverage))
        # Refresh only the coverage page with the final validation result.
        generator.update_coverage(coverage)
        mark("validation", **validation)
    else:
        coverage["validation"] = {"status": "skipped"}
        mark("validation", status="skipped")

    report = {"coverage": coverage, "progress": progress}
    _write(root, config["output"].get("report_file", "tools/docgen/report.json"),
           json.dumps(report, indent=2, sort_keys=True) + "\n")
    return report


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description="Generate WIN31 Docusaurus source documentation")
    parser.add_argument("--config", default="docgen.yaml", help="YAML configuration path")
    parser.add_argument("--source-dir", action="append", default=None,
                        help="Optional representative source directory (repeatable)")
    parser.add_argument("--validate-only", action="store_true",
                        help="Validate the existing generated manifest without regenerating pages")
    parser.add_argument("--no-validate", action="store_true",
                        help="Development only: generate without running validation")
    args = parser.parse_args(argv)
    if args.validate_only:
        try:
            from .validate import validate_existing
        except ImportError:  # pragma: no cover
            from validate import validate_existing
        config, root = load_config(args.config)
        result = validate_existing(config, root)
        print(json.dumps(result, indent=2, sort_keys=True))
        return 0 if result.get("status") == "passed" else 1
    try:
        report = run(args.config, source_dirs=args.source_dir, validate=not args.no_validate)
    except Exception as ex:
        print(f"docgen failed: {type(ex).__name__}: {ex}", file=sys.stderr)
        raise
    coverage = report["coverage"]
    print(json.dumps({
        "functions_documented": coverage["functions_documented"],
        "confirmed_references": coverage["confirmed_references"],
        "possible_references": coverage["possible_references"],
        "degraded_files": coverage["degraded_file_count"],
        "validation": coverage["validation"].get("status"),
    }, indent=2, sort_keys=True))
    return 0 if coverage["validation"].get("status") == "passed" or args.no_validate else 1


if __name__ == "__main__":  # pragma: no cover
    raise SystemExit(main())
