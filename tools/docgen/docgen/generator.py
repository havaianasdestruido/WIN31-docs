"""Phase 5/6: deterministic generation of Docusaurus pages from the index."""
from __future__ import annotations

import json
import re
import shutil
from pathlib import Path

from .indexer import resolve
from .models import Symbol
from .util import (
    escape_mdx_text, fence_for, line_comment_prefix, read_lines, redact_secrets,
    slugify, truncate_words,
)

MAX_INLINE_USES = 20


def yaml_quote(value: str) -> str:
    return '"' + value.replace("\\", "\\\\").replace('"', '\\"') + '"'


def md_cell(text: str) -> str:
    text = escape_mdx_text(" ".join(str(text).split()))
    return text.replace("|", "\\|")


def github_link(config: dict, commit: str, rel: str, start: int = 0, end: int = 0) -> str:
    ref = commit or config.get("branch", "main")
    url = f"{config['repo_url'].rstrip('/')}/blob/{ref}/{rel}"
    if start:
        url += f"#L{start}"
        if end and end != start:
            url += f"-L{end}"
    return url


def prism_language(sym: Symbol) -> str:
    if sym.language.startswith("Assembly"):
        return "nasm"  # closest Prism grammar; text notes the MASM dialect
    return "cpp" if sym.language == "C++" else "c"


class Generator:
    def __init__(self, root: Path, out_root: Path, config: dict, commit: str,
                 symbols: list[Symbol], refs: list, facts_by_file: dict,
                 descriptions: dict, lookup: dict):
        self.root = root
        self.out = out_root  # docs-site/docs
        self.config = config
        self.commit = commit
        self.symbols = symbols
        self.refs = refs
        self.facts = facts_by_file
        self.descriptions = descriptions
        self.lookup = lookup
        self.project = config.get("project_name", "project")
        self._lines_cache: dict[str, list[str]] = {}
        # pages: symbol_id -> (doc_path_rel, slug, title)
        self.pages: dict[str, dict] = {}
        self.prototypes_of: dict[str, list[Symbol]] = {}
        self.lambdas_of: dict[str, list[Symbol]] = {}
        self._assign_pages()

    # -- symbol/page assignment -------------------------------------------
    def _assign_pages(self):
        defs = [s for s in self.symbols if s.kind not in ("prototype", "lambda")]
        protos = [s for s in self.symbols if s.kind == "prototype"]
        for proto in protos:
            target = resolve(self.lookup, proto.name, prefer_file=proto.file)
            # resolve() prefers definitions; ensure it is a real definition
            if target is not None and target.kind != "prototype":
                self.prototypes_of.setdefault(target.symbol_id, []).append(proto)
        page_syms = list(defs) + [p for p in protos
                                  if not any(p.symbol_id in v2.symbol_id for v in self.prototypes_of.values() for v2 in [p])]
        # simpler: prototypes merged above never get pages
        merged_ids = {p.symbol_id for lst in self.prototypes_of.values() for p in lst}
        page_syms = defs + [p for p in protos if p.symbol_id not in merged_ids]
        page_syms.sort(key=lambda s: (s.module, s.name.lower(), s.file, s.start_line))
        used_slugs: dict[str, int] = {}
        titles: dict[str, int] = {}
        for sym in page_syms:
            base = slugify(sym.name.lstrip("_") or sym.name)
            key = (sym.module, base)
            used_slugs[key] = used_slugs.get(key, 0) + 1
            slug_name = base if used_slugs[key] == 1 else f"{base}-{used_slugs[key]}"
            title = self._title_for(sym)
            titles[title] = titles.get(title, 0) + 1
            if titles[title] > 1:
                title = truncate_words(f"{title} ({Path(sym.file).stem.lower()})", 62)
            self.pages[sym.symbol_id] = {
                "slug": f"/functions/{sym.module}/{slug_name}",
                "rel_doc": f"functions/{sym.module}/{slug_name}.md",
                "title": title,
                "symbol": sym,
            }
        # lambdas attach to enclosing definition
        for lam in [s for s in self.symbols if s.kind == "lambda"]:
            owner = next((s for s in defs if s.file == lam.file and s.start_line <= lam.start_line <= s.end_line), None)
            if owner:
                self.lambdas_of.setdefault(owner.symbol_id, []).append(lam)

    def _title_for(self, sym: Symbol) -> str:
        candidates = [
            f"{sym.qualified_name} function reference · {self.project}",
            f"{sym.qualified_name} · {self.project} API",
            f"{sym.qualified_name} · {self.project}",
            sym.qualified_name,
        ]
        for cand in candidates:
            if len(cand) <= 60:
                return cand
        return truncate_words(candidates[0], 58)

    def _description_for(self, sym: Symbol) -> str:
        desc_entry = self.descriptions.get(sym.symbol_id, {})
        core = " ".join(str(desc_entry.get("summary", "")).split()).strip()
        if not core:
            core = f"{sym.qualified_name} in {sym.file}."
        core = truncate_words(core, 100)
        pieces = [
            f"Defined in {sym.file} lines {sym.start_line} to {sym.end_line} in the {sym.module} module of {self.project}.",
            f"Signature {truncate_words(sym.signature, 60)}.",
            f"Language {sym.language}, linkage {sym.linkage.split('(')[0].strip()}.",
        ]
        text = core
        for piece in pieces:
            if len(text) >= 122:
                break
            text = f"{text} {piece}"
        while len(text) < 120:
            text = f"{text} See the full {sym.module} module documentation for related functions."
        if len(text) > 160:
            text = truncate_words(text, 160)
        if len(text) < 120:  # last-resort deterministic padding with factual context
            text = (text + f" {sym.file} {sym.start_line}-{sym.end_line}.")[:160]
        return redact_secrets(text)

    def page_link(self, sym: Symbol) -> str:
        page = self.pages.get(sym.symbol_id)
        if page:
            return f"[{escape_mdx_text(sym.qualified_name)}]({page['slug']})"
        return f"`{escape_mdx_text(sym.qualified_name)}`"

    def target_symbol(self, ref) -> Symbol | None:
        return resolve(self.lookup, ref.target_key, prefer_file=ref.source_file)

    def refs_to(self, sym: Symbol):
        out = []
        for r in self.refs:
            tgt = self.target_symbol(r)
            if tgt is not None and tgt.symbol_id == sym.symbol_id:
                out.append(r)
        return sorted(out, key=lambda r: (r.source_file, r.line))

    def calls_from(self, sym: Symbol):
        out = {}
        for r in self.refs:
            if r.enclosing_id == sym.symbol_id:
                tgt = self.target_symbol(r)
                if tgt is not None and tgt.symbol_id != sym.symbol_id:
                    out[tgt.symbol_id] = tgt
        return [out[k] for k in sorted(out, key=lambda k: out[k].qualified_name.lower())]

    def source_lines(self, rel: str) -> list[str]:
        if rel not in self._lines_cache:
            self._lines_cache[rel] = read_lines(self.root / rel)
        return self._lines_cache[rel]

    def canonical(self, slug: str) -> str:
        site = str(self.config.get("site_url", "")).rstrip("/")
        base = str(self.config.get("base_url", "/"))
        if not base.startswith("/"):
            base = "/" + base
        if not base.endswith("/"):
            base += "/"
        return f"{site}{base}{slug.lstrip('/')}"

    # -- function pages -----------------------------------------------------
    def function_page(self, sym: Symbol) -> str:
        page = self.pages[sym.symbol_id]
        desc_entry = self.descriptions.get(sym.symbol_id, {})
        summary = desc_entry.get("summary", "")
        detail = desc_entry.get("detail", "")
        inferred = bool(desc_entry.get("inferred"))
        description = self._description_for(sym)
        prism = prism_language(sym)
        jsonld = {
            "@context": "https://schema.org",
            "@graph": [
                {
                    "@type": "TechArticle",
                    "headline": page["title"],
                    "name": sym.qualified_name,
                    "description": description,
                    "url": self.canonical(page["slug"]),
                    "inLanguage": self.config.get("site_language", "en"),
                    "isPartOf": {"@type": "WebSite", "name": self.project,
                                 "url": self.canonical("")},
                },
                {
                    "@type": "BreadcrumbList",
                    "itemListElement": [
                        {"@type": "ListItem", "position": 1, "name": self.project,
                         "item": self.canonical("")},
                        {"@type": "ListItem", "position": 2, "name": sym.module,
                         "item": self.canonical(f"/modules/{sym.module}")},
                        {"@type": "ListItem", "position": 3, "name": sym.qualified_name,
                         "item": self.canonical(page["slug"])},
                    ],
                },
                {
                    "@type": "SoftwareSourceCode",
                    "name": sym.qualified_name,
                    "codeRepository": self.config.get("repo_url", ""),
                    "programmingLanguage": sym.language,
                    "fileLocation": github_link(self.config, self.commit, sym.file,
                                                sym.start_line, sym.end_line),
                },
            ],
        }
        keywords = [sym.name, sym.qualified_name, sym.module, sym.language, self.project, "API reference"]
        fm = [
            "---",
            f"title: {yaml_quote(page['title'])}",
            f"description: {yaml_quote(description)}",
            f"keywords: [{', '.join(yaml_quote(k) for k in keywords)}]",
            f"slug: {yaml_quote(page['slug'])}",
            f"sidebar_label: {yaml_quote(sym.qualified_name)}",
            "---",
            "",
            "import Head from '@docusaurus/Head';",
            "",
            "<Head>",
            f'<script type="application/ld+json">{{`{json.dumps(jsonld)}`}}</script>',
            "</Head>",
            "",
            f"# `{escape_mdx_text(sym.qualified_name)}`",
            "",
        ]
        if inferred:
            fm.append(f"> **Inferred summary** (no descriptive comment precedes this definition in the source): {escape_mdx_text(summary)}")
        else:
            fm.append(escape_mdx_text(summary))
        fm += ["", "## Metadata", "",
               "| Field | Value |",
               "| --- | --- |",
               f"| Language | {md_cell(sym.language)} |",
               f"| File | [{md_cell(sym.file)}]({github_link(self.config, self.commit, sym.file, sym.start_line, sym.end_line)}) |",
               f"| Line range | {sym.start_line}–{sym.end_line} |",
               f"| Module | [{md_cell(sym.module)}](/modules/{sym.module}) |",
               f"| Linkage | {md_cell(sym.linkage or 'not stated')} |",
               f"| Kind | {md_cell(sym.kind)} |"]
        if sym.namespace:
            fm.append(f"| Namespace | {md_cell(sym.namespace)} |")
        if sym.class_name:
            fm.append(f"| Class | {md_cell(sym.class_name)} |")
        fm.append(f"| Build conditions | {md_cell('; '.join(sym.preproc) if sym.preproc else 'None detected')} |")
        fm.append(f"| Source hash (SHA-256) | `{sym.source_hash[:16]}…` |")
        fm.append(f"| Symbol ID | `{sym.symbol_id}` |")
        if sym.usr:
            fm.append(f"| libclang USR | `{escape_mdx_text(sym.usr)}` |")
        fm.append("")
        # declarations merged prototypes
        protos = self.prototypes_of.get(sym.symbol_id, [])
        if protos:
            fm += ["Declarations in headers (same signature family):", ""]
            for p in protos:
                fm.append(f"- [{md_cell(p.file)}]({github_link(self.config, self.commit, p.file, p.start_line, p.end_line)}), lines {p.start_line}–{p.end_line}")
            fm.append("")
        # signature + definition
        sig_code = redact_secrets(sym.signature)
        fm += ["## Signature", "", f"{fence_for(sig_code)}{prism}", sig_code, fence_for(sig_code), ""]
        if sym.kind == "prototype":
            fm += ["## Declaration", "", "_External prototype: no definition was found in the documented scope._", ""]
        else:
            fm += ["## Full definition", ""]
        def_code = redact_secrets(sym.definition or sym.signature)
        fm += [f"{fence_for(def_code)}{prism}", def_code, fence_for(def_code), ""]
        if sym.language.startswith("Assembly"):
            fm.append("_Dialect note: this is MASM syntax; highlighted with the closest available Prism grammar (NASM)._")
            fm.append("")
        # description
        fm += ["## Description", ""]
        if detail:
            for para in str(detail).split("\n\n"):
                fm.append(escape_mdx_text(para.strip()))
                fm.append("")
        fm.append("### Parameters")
        fm.append("")
        params_desc = desc_entry.get("parameters", {})
        if params_desc:
            fm += ["| Parameter | Notes |", "| --- | --- |"]
            # Always declaration order: the descriptions JSON round-trips
            # through sorted keys on disk, so dict order is not stable
            # between a freshly generated entry and a preserved one.
            ordered_names: list[str] = []
            for p in sym.params:
                if p.name in params_desc and p.name not in ordered_names:
                    ordered_names.append(p.name)
            for pname in sorted(params_desc):
                if pname not in ordered_names:
                    ordered_names.append(pname)
            for pname in ordered_names:
                fm.append(f"| `{md_cell(pname)}` | {md_cell(params_desc[pname])} |")
        elif sym.params and not (len(sym.params) == 1 and sym.params[0].type == "void"):
            fm += ["| Parameter | Declared as |", "| --- | --- |"]
            for p in sym.params:
                fm.append(f"| `{md_cell(p.name or '(unnamed)')}` | `{md_cell(p.raw or p.type)}` |")
        else:
            fm.append("This function declares no parameters.")
        fm += ["", "### Returns", "", escape_mdx_text(str(desc_entry.get("returns", "Not stated."))), ""]
        for heading, key in [
            ("Side effects", "side_effects"),
            ("Memory ownership", "ownership"),
            ("Thread safety", "thread_safety"),
            ("Interrupt safety", "interrupt_safety"),
            ("Complexity", "complexity"),
        ]:
            fm += [f"### {heading}", "", escape_mdx_text(str(desc_entry.get(key, "Not stated in the source comments."))), ""]
        if sym.language.startswith("Assembly"):
            fm += ["### Assembly particulars", ""]
            fm.append(f"- Registers referenced in the body: {', '.join('`'+r+'`' for r in sym.asm_registers) if sym.asm_registers else 'none detected'}.")
            fm.append(f"- Declared signature line: `{md_cell(sym.signature)}` (calling-convention flags, if any, are those written there).")
            fm.append("- Stack effect beyond any `ret N` visible in the full definition above is not stated in the source.")
            fm.append("")
        for note in desc_entry.get("notes", []):
            fm.append(f"- {escape_mdx_text(str(note))}")
        if desc_entry.get("notes"):
            fm.append("")
        # lambdas
        lambdas = self.lambdas_of.get(sym.symbol_id, [])
        if lambdas:
            fm += ["## Lambdas defined in this function", ""]
            for lam in lambdas:
                code = redact_secrets(lam.definition)
                fm.append(f"Lambda at line {lam.start_line}:")
                fm.append("")
                fm += [f"{fence_for(code)}{prism}", code, fence_for(code), ""]
        # used by
        uses = self.refs_to(sym)
        fm += ["## Used by", ""]
        if uses:
            fm += ["| Caller | File | Line | Use type | Confidence |", "| --- | --- | --- | --- | --- |"]
            for r in uses:
                caller = r.enclosing or "(file scope)"
                caller_txt = escape_mdx_text(caller)
                fm.append(f"| {caller_txt} | [{md_cell(r.source_file)}]({github_link(self.config, self.commit, r.source_file, r.line, r.line)}) | {r.line} | {md_cell(r.kind)} | {md_cell(r.confidence)} |")
            fm.append("")
        else:
            fm.append("No references found in the documented scope. This does **not** mean the function is dead code: callers outside the generated module scope, indirect dispatch, and binary-only callers are not counted here.")
            fm.append("")
        # usage examples
        fm += ["## Usage examples", ""]
        if uses:
            for n, r in enumerate(uses):
                lines = self.source_lines(r.source_file)
                lo = max(1, r.line - 2)
                hi = min(len(lines), r.line + 2)
                snippet_lines = lines[lo - 1:hi]
                prefix = line_comment_prefix(sym.language if r.source_file.lower().endswith((".asm", ".s")) else "C")
                file_lang = "nasm" if r.source_file.lower().endswith((".asm", ".s")) else prism
                snippet = f"{prefix} File: {r.source_file}, line {r.line}\n" + "\n".join(snippet_lines)
                snippet = redact_secrets(snippet)
                block = [f"{fence_for(snippet)}{file_lang}", snippet, fence_for(snippet), ""]
                if n < MAX_INLINE_USES:
                    fm += block
                elif n == MAX_INLINE_USES:
                    fm += ["<details>", "<summary>Additional use sites</summary>", ""] + block
                else:
                    fm += block
            if len(uses) > MAX_INLINE_USES:
                fm += ["</details>", ""]
        else:
            fm.append("No use sites were detected in the documented scope.")
            fm.append("")
        # calls
        fm += ["## Calls", ""]
        callees = self.calls_from(sym)
        if callees:
            for callee in callees:
                fm.append(f"- {self.page_link(callee)} — `{md_cell(callee.signature)}`")
        else:
            fm.append("No calls to documented-scope functions were detected in this body.")
        fm.append("")
        # related
        fm += ["## Related", ""]
        related = [s for s in self.symbols
                   if s.symbol_id != sym.symbol_id and s.file == sym.file
                   and s.kind not in ("prototype", "lambda")]
        if sym.class_name:
            related += [s for s in self.symbols
                        if s.symbol_id != sym.symbol_id and s.class_name == sym.class_name
                        and s.kind not in ("prototype", "lambda") and s not in related]
        if related:
            for rel_sym in sorted(related, key=lambda s: (s.start_line, s.name)):
                fm.append(f"- {self.page_link(rel_sym)} (`{md_cell(rel_sym.file)}:{rel_sym.start_line}`)")
        else:
            fm.append("No other documented functions are defined in the same file.")
        fm.append("")
        return "\n".join(fm)

    # -- file pages ---------------------------------------------------------
    def file_page(self, rel: str, facts) -> str:
        syms_here = [s for s in self.symbols if s.file == rel]
        module = getattr(facts, "module", "") or (syms_here[0].module if syms_here else "")
        if not module:
            parts = Path(rel).parts
            upper = [p.upper() for p in parts]
            if "APPS" in upper and upper.index("APPS") + 1 < len(parts):
                module = parts[upper.index("APPS") + 1].lower()
            elif len(parts) > 1:
                module = parts[-2].lower()
            else:
                module = "root"
        slug_name = slugify(rel)
        lines = self.source_lines(rel)
        def_links = [s for s in syms_here if s.kind not in ("lambda",)]
        title = truncate_words(f"{Path(rel).name} file reference · {self.project}", 60)
        description = self._fit_description(
            f"Source file {rel} in the {module} module of {self.project}: "
            f"{len(lines)} lines, {facts.language} "
            f"({facts.parse_method}), documenting {len([s for s in def_links if s.kind != 'prototype'])} function definitions and prototypes with links to every function page.")
        fm = [
            "---",
            f"title: {yaml_quote(title)}",
            f"description: {yaml_quote(description)}",
            f"keywords: [{', '.join(yaml_quote(k) for k in [Path(rel).name, module, facts.language, self.project])}]",
            f"slug: {yaml_quote(f'/files/{module}/{slug_name}')}",
            f"sidebar_label: {yaml_quote(Path(rel).name)}",
            "---",
            "",
            f"# `{escape_mdx_text(rel)}`",
            "",
            escape_mdx_text(facts.comments_header or f"No file-header comment was detected in {rel}."),
            "",
            "## Metadata",
            "",
            "| Field | Value |",
            "| --- | --- |",
            f"| Language | {md_cell(facts.language)} |",
            f"| Lines | {len(lines)} |",
            f"| Parse method | {md_cell(facts.parse_method)} |",
            f"| Degraded parse | {'yes' if facts.degraded else 'no'} |",
            f"| Source | [{md_cell(rel)}]({github_link(self.config, self.commit, rel)}) |",
            "",
            "## Functions and prototypes",
            "",
        ]
        if def_links:
            fm += ["| Function | Kind | Lines |", "| --- | --- | --- |"]
            for s in sorted(def_links, key=lambda x: x.start_line):
                fm.append(f"| {self.page_link(s)} | {md_cell(s.kind)} | {s.start_line}–{s.end_line} |")
        else:
            fm.append("No functions were detected in this file.")
        fm += ["", "## Globals", ""]
        if facts.globals:
            fm += ["| Name | Line | Declaration |", "| --- | --- | --- |"]
            for g in facts.globals[:200]:
                fm.append(f"| `{md_cell(g.get('name',''))}` | {g.get('line','')} | `{md_cell(g.get('declaration',''))}` |")
        else:
            fm.append("No file-scope globals were detected.")
        fm += ["", "## Types and macros", ""]
        fm.append(f"- Structs/classes: {', '.join('`'+escape_mdx_text(s)+'`' for s in facts.structs) if facts.structs else 'none detected'}.")
        fm.append(f"- Enums: {', '.join('`'+escape_mdx_text(s)+'`' for s in facts.enums) if facts.enums else 'none detected'}.")
        if facts.macros:
            fm += ["", "| Macro | Line | Replacement |", "| --- | --- | --- |"]
            for mac in facts.macros:
                fm.append(f"| `{md_cell(mac['name'])}` | {mac['line']} | `{md_cell(mac.get('replacement',''))}` |")
        if facts.externs:
            fm += ["", "## Assembly extern declarations", ""]
            for e in facts.externs:
                fm.append(f"- `{md_cell(e['name'])}` (line {e['line']})")
        fm.append("")
        return "\n".join(fm), f"files/{module}/{slug_name}.md", module

    def _fit_description(self, text: str) -> str:
        text = " ".join(text.split())
        if len(text) > 160:
            text = truncate_words(text, 160)
        while len(text) < 120:
            text += " See the module page for the full function list."
            if len(text) > 160:
                text = truncate_words(text, 160)
                break
        return redact_secrets(text)

    # -- module / index / architecture pages --------------------------------
    def module_page(self, module: str, file_facts: dict) -> str:
        syms = [s for s in self.symbols if s.module == module and s.kind != "lambda"]
        files = sorted({s.file for s in syms})
        title = truncate_words(f"{module} module · {self.project}", 60)
        description = self._fit_description(
            f"The {module} module of {self.project} documents {len(files)} source files and "
            f"{len([s for s in syms if s.kind != 'prototype'])} function definitions plus prototypes, "
            "with callers, callees, signatures and full source for every function.")
        fm = [
            "---",
            f"title: {yaml_quote(title)}",
            f"description: {yaml_quote(description)}",
            f"keywords: [{', '.join(yaml_quote(k) for k in [module, self.project, 'Windows 3.1'])}]",
            f"slug: {yaml_quote(f'/modules/{module}')}",
            f"sidebar_label: {yaml_quote(module)}",
            "---",
            "",
            f"# Module `{escape_mdx_text(module)}`",
            "",
            escape_mdx_text(f"This module is generated from the source under the {module} directory. Function definitions found: {len([s for s in syms if s.kind != 'prototype'])}; prototypes: {len([s for s in syms if s.kind == 'prototype'])}; files: {len(files)}."),
            "",
            "## Files",
            "",
            "| File | Functions |",
            "| --- | --- |",
        ]
        for f in files:
            cnt = len([s for s in syms if s.file == f])
            mod = module
            fm.append(f"| [{md_cell(f)}](/files/{mod}/{slugify(f)}) | {cnt} |")
        fm += ["", "## Functions", ""]
        for s in sorted(syms, key=lambda x: (x.file, x.start_line)):
            fm.append(f"- {self.page_link(s)} — `{md_cell(s.signature)}` ({md_cell(s.file)}:{s.start_line})")
        fm.append("")
        return "\n".join(fm)

    def az_page(self) -> str:
        title = truncate_words(f"A to Z function index · {self.project}", 60)
        description = self._fit_description(
            f"A to Z index of every documented function in {self.project}, grouped by initial letter, "
            "with signatures and source-file links for each function page.")
        fm = [
            "---",
            f"title: {yaml_quote(title)}",
            f"description: {yaml_quote(description)}",
            f"keywords: [{', '.join(yaml_quote(k) for k in ['index', self.project, 'functions'])}]",
            'slug: "/a-z-index"',
            'sidebar_label: "A–Z index"',
            "---",
            "",
            "# A to Z function index",
            "",
        ]
        by_letter: dict[str, list[Symbol]] = {}
        for sid, page in self.pages.items():
            s = page["symbol"]
            by_letter.setdefault(s.name.lstrip("_")[:1].upper() or "#", []).append(s)
        for letter in sorted(by_letter):
            fm += [f"## {escape_mdx_text(letter)}", ""]
            for s in sorted(by_letter[letter], key=lambda x: x.name.lower()):
                fm.append(f"- {self.page_link(s)} — `{md_cell(s.signature)}`")
            fm.append("")
        return "\n".join(fm)

    # -- top-level write ------------------------------------------------------
    def write_all(self, coverage_md_body: str, inventory: dict):
        docs = self.out
        for sub in ("functions", "files", "modules"):
            target = docs / sub
            if target.exists():
                shutil.rmtree(target)
            target.mkdir(parents=True, exist_ok=True)
        for extra in ("architecture.md", "a-z-index.md", "coverage.md"):
            p = docs / extra
            if p.exists():
                p.unlink()
        # function pages
        for sid in sorted(self.pages, key=lambda k: self.pages[k]["rel_doc"]):
            page = self.pages[sid]
            dest = docs / page["rel_doc"]
            dest.parent.mkdir(parents=True, exist_ok=True)
            dest.write_text(self.function_page(page["symbol"]), encoding="utf-8")
        cat = {"label": "Functions", "position": 2}
        (docs / "functions" / "_category_.json").write_text(json.dumps(cat, indent=2) + "\n", encoding="utf-8")
        for module in sorted({p["symbol"].module for p in self.pages.values()}):
            (docs / "functions" / module / "_category_.json").write_text(
                json.dumps({"label": module, "position": 1}, indent=2) + "\n", encoding="utf-8")
        # file pages (only generated-scope files with facts)
        file_modules = {}
        for rel in sorted(self.facts):
            content, rel_doc, module = self.file_page(rel, self.facts[rel])
            dest = docs / rel_doc
            dest.parent.mkdir(parents=True, exist_ok=True)
            dest.write_text(content, encoding="utf-8")
            file_modules[module] = file_modules.get(module, 0) + 1
        (docs / "files" / "_category_.json").write_text(
            json.dumps({"label": "Files", "position": 3}, indent=2) + "\n", encoding="utf-8")
        # module pages
        for module in sorted(file_modules):
            (docs / "modules" / f"{module}.md").write_text(
                self.module_page(module, self.facts), encoding="utf-8")
        (docs / "modules" / "_category_.json").write_text(
            json.dumps({"label": "Modules", "position": 4}, indent=2) + "\n", encoding="utf-8")
        # A-Z
        (docs / "a-z-index.md").write_text(self.az_page(), encoding="utf-8")
        # architecture
        (docs / "architecture.md").write_text(self.architecture_page(inventory), encoding="utf-8")
        # coverage page with front matter
        title = truncate_words(f"Documentation coverage report · {self.project}", 60)
        description = self._fit_description(coverage_md_body.splitlines()[2] if len(coverage_md_body.splitlines()) > 2 else f"Coverage report for the {self.project} documentation generation run.")
        cov = ("---\n"
               f"title: {yaml_quote(title)}\n"
               f"description: {yaml_quote(description)}\n"
               f"keywords: [{yaml_quote('coverage')}, {yaml_quote(self.project)}]\n"
               'slug: "/coverage"\n'
               'sidebar_label: "Coverage"\n'
               "---\n\n" + coverage_md_body)
        (docs / "coverage.md").write_text(cov, encoding="utf-8")

    def architecture_page(self, inventory: dict) -> str:
        modules = sorted({s.module for s in self.symbols})
        edges: dict[tuple, int] = {}
        by_id = {s.symbol_id: s for s in self.symbols}
        for r in self.refs:
            tgt = self.target_symbol(r)
            src = by_id.get(r.enclosing_id)
            if tgt and src and src.module != tgt.module:
                edges[(src.module, tgt.module)] = edges.get((src.module, tgt.module), 0) + 1
        lines_mermaid = ["```mermaid", "flowchart TD"]
        for area, count in sorted(inventory.get("per_top_level", {}).items()):
            lines_mermaid.append(f"    area_{slugify(area)}({escape_mdx_text(area)}<br/>{count} files)")
        for mod in modules:
            lines_mermaid.append(f"    mod_{slugify(mod)}[\"{escape_mdx_text(mod)} module<br/>(documented)\"]")
        for area in sorted(inventory.get("per_top_level", {}).items()):
            pass
        for (a, b), cnt in sorted(edges.items()):
            lines_mermaid.append(f"    mod_{slugify(a)} -->|{cnt} calls| mod_{slugify(b)}")
        lines_mermaid.append("```")
        title = truncate_words(f"Architecture overview · {self.project}", 60)
        description = self._fit_description(
            f"Architecture overview of {self.project}: the historic DOS, SONIC, WIN31 and WINHELP trees, "
            "the documented modules, and the detected cross-module call edges.")
        fm = [
            "---",
            f"title: {yaml_quote(title)}",
            f"description: {yaml_quote(description)}",
            f"keywords: [{', '.join(yaml_quote(k) for k in ['architecture', self.project, 'Windows 3.1'])}]",
            'slug: "/architecture"',
            'sidebar_label: "Architecture"',
            "---",
            "",
            "# Architecture overview",
            "",
            escape_mdx_text("This repository is the historic Windows 3.1 / DOS source tree: 16-bit MS C and MASM sources under WIN31 (apps, core, drivers, SDK), DOS device drivers, the SONIC multimedia stack, and WINHELP. It is built, historically, with Microsoft NMAKE and MS C 6.x (see each directory's MAKEFILE), not with CMake. The generated documentation covers the representative modules listed below; the inventory counts the whole tree."),
            "",
            "## Component map",
            "",
            *lines_mermaid,
            "",
            "## Top-level inventory",
            "",
            "| Tree | Files |",
            "| --- | --- |",
        ]
        for area, count in sorted(inventory.get("per_top_level", {}).items()):
            fm.append(f"| {md_cell(area)} | {count} |")
        fm += ["", "## Documented modules", ""]
        for mod in modules:
            fm.append(f"- [{md_cell(mod)}](/modules/{mod}) — {len([s for s in self.symbols if s.module == mod and s.kind != 'lambda'])} documented symbols")
        fm.append("")
        return "\n".join(fm)
