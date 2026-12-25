"""Phase 5: deterministic Docusaurus Markdown generation.

All source excerpts are read from disk at generation time. Plain MDX text is
escaped, code fences are longer than any backtick run in the excerpt, and every
page receives stable slugs, canonical metadata and JSON-LD.
"""
from __future__ import annotations

import hashlib
import html
import json
import re
import shutil
from dataclasses import dataclass
from pathlib import Path
from urllib.parse import quote

try:
    from .common import Language, Symbol, SymbolKind, make_slug, sha256_text, short_hash
    from .descriptions import _safe_name
except ImportError:  # pragma: no cover
    from common import Language, Symbol, SymbolKind, make_slug, sha256_text, short_hash
    from descriptions import _safe_name


_SENSITIVE = [
    re.compile(r"(?i)(-----BEGIN (?:RSA |EC |OPENSSH )?PRIVATE KEY-----.*?-----END (?:RSA |EC |OPENSSH )?PRIVATE KEY-----)", re.DOTALL),
    re.compile(r"(?i)\b(password|passwd|secret|api[_-]?key|access[_-]?token|auth[_-]?token)\b(\s*[:=]\s*)([\"']?)([^\s\"',;}]+)"),
]


def redact_sensitive(text: str) -> tuple[str, int]:
    """Redact common credential forms and return (text, replacement count)."""
    count = 0
    for pattern in _SENSITIVE:
        def replace(match):
            nonlocal count
            count += 1
            if match.lastindex and match.lastindex >= 4:
                return match.group(1) + match.group(2) + match.group(3) + "[REDACTED]"
            return "[REDACTED PRIVATE KEY]"
        text = pattern.sub(replace, text)
    return text, count


def mdx_text(value) -> str:
    """Escape plain text for MDX without escaping generated Markdown syntax.

    Source comments can contain preprocessor directives, Markdown-looking
    links, and backticks. They are prose here, not generated Markdown, so escape
    those constructs as well as MDX braces.
    """
    text = str(value).replace("\x00", "")
    text = html.escape(text, quote=False)
    text = text.replace("{", "&#123;").replace("}", "&#125;")
    text = text.replace("`", "&#96;").replace("[", "\\[").replace("]", "\\]")
    text = re.sub(r"(?m)^#", r"\\#", text)
    return text


def cell(value) -> str:
    return mdx_text(value).replace("|", "\\|").replace("\n", " ")


def code_fence(code: str, language: str) -> str:
    longest = max((len(x) for x in re.findall(r"`+", code)), default=0)
    fence = "`" * max(3, longest + 2)
    return f"{fence}{language}\n{code}\n{fence}"


def _json_attribute(value: str) -> str:
    return html.escape(value, quote=True).replace("{", "&#123;").replace("}", "&#125;")


@dataclass
class PageRecord:
    path: str                 # URL path relative to baseUrl, without leading slash
    file: str                 # repo-relative generated Markdown path
    title: str
    description: str
    kind: str
    symbol_id: str = ""


class PageGenerator:
    def __init__(self, config: dict, root: Path, index, descriptions: dict,
                 references: list, coverage: dict | None = None):
        self.config = config
        self.root = root
        self.index = index
        self.descriptions = descriptions
        self.references = references
        self.coverage = coverage or {}
        output = config["output"]
        self.docs_dir = root / output["docs_dir"]
        self.doc_prefix = output["docs_dir"].rstrip("/") + "/"
        self.static_dir = root / output["static_dir"]
        self.project = config["project_name"]
        self.repo_url = config["repo_url"].rstrip("/")
        self.commit = config["commit"]
        self.site_url = config["site_url"].rstrip("/")
        self.base_url = "/" + config["base_url"].strip("/") + "/"
        self.language = config.get("site_language", "en")
        self.records: list[PageRecord] = []
        self.snippets: list[dict] = []
        self.symbol_slugs: dict[str, str] = {}
        self.file_slugs: dict[str, str] = {}
        self.module_slugs: dict[str, str] = {}
        self._titles: set[str] = set()
        self._descriptions: set[str] = set()
        self.redactions = 0
        self._prepare_slugs()

    # ------------------------------------------------------------------ URLs
    def _prepare_slugs(self):
        for sym in self.index.symbols:
            base = make_slug(sym.qualified_name or sym.name, max_len=55) or "symbol"
            self.symbol_slugs[sym.id] = f"{base}-{make_slug(sym.id, max_len=45)}"
        for file in sorted(self.index.all_files):
            base = make_slug(Path(file).name, max_len=45) or "file"
            self.file_slugs[file] = f"{base}-{short_hash(file, 10)}"
        modules = sorted({self.module_for(file) for file in self.index.all_files})
        for module in modules:
            base = make_slug(module, max_len=55) or "module"
            self.module_slugs[module] = f"{base}-{short_hash(module, 10)}"

    @staticmethod
    def module_for(file: str) -> str:
        parent = str(Path(file).parent).replace("\\", "/")
        return parent if parent not in ("", ".") else "."

    def absolute_url(self, path: str = "") -> str:
        suffix = path.strip("/")
        if not suffix or suffix == "index":
            return self.site_url + self.base_url
        # Static assets are files, not documentation routes.
        if "." in Path(suffix).name:
            return self.site_url + self.base_url + suffix
        return self.site_url + self.base_url + suffix + "/"

    def source_url(self, sym: Symbol) -> str:
        path = quote(sym.file.replace("\\", "/"), safe="/")
        return f"{self.repo_url}/blob/{self.commit}/{path}#L{sym.line_start}-L{sym.line_end}"

    def symbol_url(self, sym_or_id) -> str:
        sid = sym_or_id if isinstance(sym_or_id, str) else sym_or_id.id
        slug = self.symbol_slugs.get(sid)
        return self.absolute_url(f"functions/{slug}") if slug else self.absolute_url("a-z")

    def file_url(self, file: str) -> str:
        return self.absolute_url(f"files/{self.file_slugs[file]}")

    def module_url(self, module: str) -> str:
        return self.absolute_url(f"modules/{self.module_slugs[module]}")

    # -------------------------------------------------------------- metadata
    def _title(self, name: str, kind: str, sid: str = "") -> str:
        base = f"{name} — {self.project}" if kind == "function" else f"{name} — {self.project}"
        base = re.sub(r"\s+", " ", base).strip()
        if len(base) > 60:
            base = base[:59].rstrip() + "…"
        candidate = base
        if candidate in self._titles:
            suffix = short_hash(sid or name, 6)
            candidate = f"{base[:52]}… {suffix}"
        self._titles.add(candidate)
        return candidate

    def _description(self, summary: str, name: str, file: str, sid: str) -> str:
        base = f"{summary} Source: {file}. Includes the extracted declaration, references and usage examples."
        base = re.sub(r"\s+", " ", base).strip()
        if len(base) < 120:
            base += " Source excerpts are read directly from the repository."
        if len(base) > 158:
            base = base[:157].rstrip() + "…"
        candidate = base
        if candidate in self._descriptions:
            suffix = f" Ref {short_hash(sid, 6)}."
            candidate = (base[:158 - len(suffix)]).rstrip() + suffix
        self._descriptions.add(candidate)
        return candidate

    def _record(self, path: str, file: str, title: str, description: str,
                kind: str, symbol_id: str = "") -> PageRecord:
        record = PageRecord(path, file, self._title(title, kind, symbol_id),
                            self._description(description, title, file, symbol_id), kind, symbol_id)
        self.records.append(record)
        return record

    def _front_matter(self, record: PageRecord, keywords: list[str]) -> str:
        values = {
            "title": record.title,
            "description": record.description,
            "keywords": keywords,
            "slug": "/" + record.path,
            "sidebar_label": record.title.split(" — ")[0],
        }
        if record.path == "index":
            values["slug"] = "/"
        lines = ["---"]
        for key in ("title", "description", "slug", "sidebar_label"):
            lines.append(f"{key}: {json.dumps(values[key], ensure_ascii=False)}")
        lines.append("keywords:")
        lines.extend(f"  - {json.dumps(k, ensure_ascii=False)}" for k in keywords)
        lines.append("---")
        return "\n".join(lines)

    def _head(self, record: PageRecord, sym: Symbol | None = None) -> str:
        url = self.absolute_url(record.path)
        image = self.absolute_url("img/social-card.svg")
        source = self.source_url(sym) if sym else self.repo_url
        graph = [
            {"@type": "TechArticle", "headline": record.title,
             "description": record.description, "mainEntityOfPage": url,
             "inLanguage": self.language, "isPartOf": {"@id": self.absolute_url()}},
            {"@type": "BreadcrumbList", "itemListElement": [
                {"@type": "ListItem", "position": 1, "name": "Home", "item": self.absolute_url()},
                {"@type": "ListItem", "position": 2, "name": record.kind, "item": url},
            ]},
            {"@type": "SoftwareSourceCode", "name": sym.qualified_name if sym else record.title,
             "codeRepository": self.repo_url, "url": source,
             "programmingLanguage": sym.language.value if sym else "C/C++/Assembly",
             "description": record.description},
        ]
        json_ld = json.dumps({"@context": "https://schema.org", "@graph": graph},
                             ensure_ascii=False, separators=(",", ":")).replace("<", "\\u003c")
        attrs = {
            "og:title": record.title, "og:description": record.description,
            "og:url": url, "og:image": image, "og:type": "article",
            "twitter:card": "summary_large_image", "twitter:title": record.title,
            "twitter:description": record.description, "twitter:image": image,
        }
        lines = ["import Head from '@docusaurus/Head';", "", "<Head>",
                 f'  <link rel="canonical" href="{_json_attribute(url)}" />']
        lines.extend(f'  <meta property="{key}" content="{_json_attribute(value)}" />'
                     if key.startswith("og:") else
                     f'  <meta name="{key}" content="{_json_attribute(value)}" />'
                     for key, value in attrs.items())
        lines.append('  <script type="application/ld+json">{JSON.stringify(' + json_ld + ')}</script>')
        lines.extend(["</Head>", ""])
        return "\n".join(lines)

    # --------------------------------------------------------------- excerpts
    def _source_lines(self, file: str) -> list[str]:
        path = self.root / file
        if not path.exists():
            return []
        return path.read_text(encoding="utf-8", errors="replace").splitlines()

    def _snippet(self, sym: Symbol, file: str, line: int) -> tuple[str, dict]:
        lines = self._source_lines(file)
        if not lines or line < 1 or line > len(lines):
            return "", {}
        start = max(1, line - 2)
        end = min(len(lines), line + 2)
        raw_context = "\n".join(lines[start - 1:end])
        context, redactions = redact_sensitive(raw_context)
        self.redactions += redactions
        comment = "//" if sym.language in (Language.C, Language.CPP) else ";"
        code = f"{comment} File: {file}, line {line}\n{context}"
        language = "c" if sym.language == Language.C else "cpp" if sym.language == Language.CPP else "nasm"
        manifest = {
            "symbol_id": sym.id, "file": file, "line": line,
            "context_start": start, "context_end": end,
            "code_sha256": sha256_text(code), "needle": sym.name,
            "language": sym.language.value,
        }
        self.snippets.append(manifest)
        return code_fence(code, language), manifest

    # ------------------------------------------------------------ function pages
    def _refs_for(self, sym: Symbol) -> list[tuple]:
        refs = list(sym.callers)
        return sorted(set(refs), key=lambda r: (r[2], r[3], r[0] or "", r[4].value if hasattr(r[4], "value") else str(r[4])))

    def _link_symbol(self, sid: str, name: str) -> str:
        if sid in self.symbol_slugs:
            return f"[{cell(name)}]({self.symbol_url(sid)})"
        return cell(name)

    def _function_page(self, sym: Symbol):
        slug = self.symbol_slugs[sym.id]
        path = f"functions/{slug}"
        file = f"{self.doc_prefix}{path}.md"
        desc = self.descriptions.get(sym.id, {})
        summary = desc.get("summary") or f"{sym.kind.value} {sym.name}."
        record = self._record(path, file, sym.qualified_name, summary,
                              "function", sym.id)
        keywords = [sym.name, sym.language.value, self.project, sym.dialect or "source"]
        parts = [self._front_matter(record, keywords), self._head(record, sym), ""]
        parts += [f"# {mdx_text(sym.qualified_name)}", "", mdx_text(summary), ""]
        parts += ["[Home](" + self.absolute_url() + ") · [A–Z index](" + self.absolute_url("a-z") + ")", ""]
        parts += ["## Metadata", "", "| Field | Value |", "|---|---|"]
        metadata = [
            ("Language", sym.language.value + (f" / {sym.dialect}" if sym.dialect else "")),
            ("Source", f"[{sym.file}]({self.source_url(sym)})"),
            ("Lines", f"{sym.line_start}–{sym.line_end}"),
            ("Module", f"[{self.module_for(sym.file)}]({self.module_url(self.module_for(sym.file))})"),
            ("Linkage", sym.linkage or "unknown"),
            ("Build conditions", "; ".join(sym.conditions) if sym.conditions else "none recorded"),
            ("Stable ID", sym.id),
        ]
        parts.extend(f"| {cell(k)} | {v if k == 'Source' or k == 'Module' else cell(v)} |" for k, v in metadata)
        parts += ["", "## Signature", "", code_fence(sym.signature, "c" if sym.language == Language.C else "nasm"), "",
                  "## Full definition", ""]
        if sym.external:
            parts += ["This is an external declaration; no definition was found in the indexed corpus.", ""]
        definition, definition_redactions = redact_sensitive(sym.definition)
        self.redactions += definition_redactions
        parts += [code_fence(definition, "c" if sym.language == Language.C else "nasm"), ""]
        if sym.variants:
            parts += ["### Additional source variants", ""]
            for variant in sym.variants:
                parts += [f"**{cell(variant['file'])}:{variant['line']}**", "",
                          code_fence(variant.get("definition", variant["signature"]),
                                     "c" if sym.language == Language.C else "nasm"), ""]
        parts += ["## Description", "", mdx_text(desc.get("behavior", "")), "",
                  "### Parameters", ""]
        parts.extend(f"- {mdx_text(p)}" for p in desc.get("params", []))
        parts += ["", "### Returns", "", mdx_text(desc.get("returns", "")), "",
                  "### Side effects", ""]
        parts.extend(f"- {mdx_text(p)}" for p in desc.get("side_effects", []))
        for heading, key in (("Global state", "global_state"), ("Errors", "errors"),
                             ("Memory ownership", "memory_ownership"),
                             ("Thread and interrupt safety", "thread_interrupt_safety"),
                             ("Complexity", "complexity")):
            parts += ["", f"### {heading}", "", mdx_text(desc.get(key, ""))]
        parts += ["", "### Notes", ""]
        parts.extend(f"- {mdx_text(p)}" for p in desc.get("notes", []))

        refs = self._refs_for(sym)
        parts += ["", "## Used by", ""]
        if not refs:
            parts += ["No references found. This does not establish that the function is dead code.", ""]
        else:
            table = ["| Caller | File and line | Use | Confidence |", "|---|---|---|---|"]
            for caller_id, caller_name, ref_file, line, use, confidence in refs[:20]:
                caller = self._link_symbol(caller_id, caller_name) if caller_id else cell(caller_name)
                table.append(f"| {caller} | [{cell(ref_file)}]({self.repo_url}/blob/{self.commit}/{quote(ref_file, safe='/')}#L{line}) | {cell(use.value if hasattr(use, 'value') else use)} | {cell(confidence.value if hasattr(confidence, 'value') else confidence)} |")
            parts += table
            if len(refs) > 20:
                parts += ["", f"<details><summary>Additional use sites ({len(refs) - 20})</summary>", "",
                          "| Caller | File and line | Use | Confidence |", "|---|---|---|---|"]
                for caller_id, caller_name, ref_file, line, use, confidence in refs[20:]:
                    caller = self._link_symbol(caller_id, caller_name) if caller_id else cell(caller_name)
                    parts.append(f"| {caller} | {cell(ref_file)}:{line} | {cell(use.value if hasattr(use, 'value') else use)} | {cell(confidence.value if hasattr(confidence, 'value') else confidence)} |")
                parts += ["", "</details>"]
        parts += ["", "## Usage examples", ""]
        if not refs:
            parts += ["No use-site excerpts were detected.", ""]
        for number, (_, _, ref_file, line, _, _) in enumerate(refs, start=1):
            snippet, _ = self._snippet(sym, ref_file, line)
            if not snippet:
                continue
            parts += [f"### Use site {number}: `{cell(ref_file)}:{line}`", "", snippet, ""]

        parts += ["## Calls", ""]
        callees = sorted(set(sym.callees), key=lambda r: (r[1], r[0]))
        if not callees:
            parts += ["No callees detected by the lexical cross-reference pass.", ""]
        else:
            seen: set[tuple] = set()
            for callee_id, name, ref_file, line, use, confidence in callees:
                key = (callee_id, name)
                if key in seen:
                    continue
                seen.add(key)
                parts.append(f"- {self._link_symbol(callee_id, name)} — {cell(use.value if hasattr(use, 'value') else use)}, {cell(confidence.value if hasattr(confidence, 'value') else confidence)}")
        related = [s for s in self.index.by_file.get(sym.file, []) if s.id != sym.id]
        related.sort(key=lambda s: (s.line_start, s.qualified_name))
        parts += ["", "## Related", ""]
        if not related:
            parts.append("No other indexed symbols in this file.")
        else:
            for other in related[:16]:
                parts.append(f"- {self._link_symbol(other.id, other.qualified_name)} — {cell(other.kind.value)} at line {other.line_start}")
            if len(related) > 16:
                parts.append(f"- {len(related) - 16} additional related symbols are linked from the file page.")
        parts += ["", "---", "", f"[File page]({self.file_url(sym.file)}) · [Module]({self.module_url(self.module_for(sym.file))}) · [A–Z index]({self.absolute_url('a-z')})", ""]
        self._write(file, "\n".join(parts))

    # --------------------------------------------------------------- indexes
    def _write(self, repo_relative: str, content: str):
        path = self.root / repo_relative
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(content, encoding="utf-8", newline="\n")

    def _file_page(self, file: str):
        slug = self.file_slugs[file]
        path = f"files/{slug}"
        symbols = sorted(self.index.by_file.get(file, []), key=lambda s: (s.line_start, s.qualified_name))
        language = symbols[0].language.value if symbols else "Source"
        record = self._record(path, f"{self.doc_prefix}{path}.md", file,
                              f"Source file {file} with {len(symbols)} indexed symbols.", "file")
        parts = [self._front_matter(record, [file, language, self.project]),
                 self._head(record), "", f"# File: {mdx_text(file)}", "",
                 mdx_text(f"{language} source file with {len(symbols)} indexed functions, declarations and macros."),
                 "", f"[Repository source]({self.repo_url}/blob/{self.commit}/{quote(file, safe='/')}) · [Module]({self.module_url(self.module_for(file))})", "",
                 "## Indexed symbols", "", "| Symbol | Kind | Lines |", "|---|---|---|"]
        for sym in symbols:
            parts.append(f"| {self._link_symbol(sym.id, sym.qualified_name)} | {cell(sym.kind.value)} | {sym.line_start}–{sym.line_end} |")
        if not symbols:
            parts.append("| No function-like symbols detected | — | — |")
        parts += ["", "---", "", f"[All files]({self.absolute_url('files')}) · [A–Z index]({self.absolute_url('a-z')})", ""]
        self._write(f"{self.doc_prefix}{path}.md", "\n".join(parts))

    def _module_page(self, module: str):
        slug = self.module_slugs[module]
        path = f"modules/{slug}"
        files = sorted(f for f in self.index.all_files if self.module_for(f) == module)
        count = sum(len(self.index.by_file.get(f, [])) for f in files)
        record = self._record(path, f"{self.doc_prefix}{path}.md", module,
                              f"Module {module} containing {len(files)} source files and {count} indexed symbols.", "module")
        parts = [self._front_matter(record, [module, self.project]), self._head(record), "",
                 f"# Module: {mdx_text(module)}", "",
                 mdx_text(f"This module contains {len(files)} source files and {count} indexed symbols."),
                 "", "## Files", "", "| File | Indexed symbols |", "|---|---|"]
        for file in files:
            parts.append(f"| [{cell(file)}]({self.file_url(file)}) | {len(self.index.by_file.get(file, []))} |")
        parts += ["", "---", "", f"[Architecture]({self.absolute_url('architecture')}) · [All modules]({self.absolute_url('modules')})", ""]
        self._write(f"{self.doc_prefix}{path}.md", "\n".join(parts))

    def _index_pages(self):
        # A–Z index links every symbol, making every generated page reachable.
        record = self._record("a-z", f"{self.doc_prefix}a-z.md", "A to Z symbol index",
                              "Alphabetical index of every indexed function, external declaration and macro.", "index")
        groups: dict[str, list[Symbol]] = {}
        for sym in self.index.symbols:
            letter = (sym.qualified_name[:1].upper() or "#")
            if not letter.isalpha():
                letter = "#"
            groups.setdefault(letter, []).append(sym)
        parts = [self._front_matter(record, ["index", self.project]), self._head(record), "",
                 "# A to Z symbol index", "",
                 mdx_text("Every generated function, external declaration and macro page is linked below."),
                 "", f"[Home]({self.absolute_url()}) · [Architecture]({self.absolute_url('architecture')}) · [Coverage]({self.absolute_url('coverage')})", ""]
        for letter in sorted(groups):
            values = sorted(groups[letter], key=lambda s: (s.qualified_name, s.file, s.line_start))
            parts += [f"## {letter}", "", "<details>", f"<summary>{letter} — {len(values)} symbols</summary>", ""]
            for sym in values:
                parts.append(f"- {self._link_symbol(sym.id, sym.qualified_name)} — {cell(sym.kind.value)}, {cell(sym.file)}:{sym.line_start}")
            parts += ["", "</details>", ""]
        self._write(f"{self.doc_prefix}a-z.md", "\n".join(parts))

        for kind, title, slugs, urls in (
            ("files", "File index", self.file_slugs, self.file_url),
            ("modules", "Module index", self.module_slugs, self.module_url),
        ):
            rec = self._record(kind, f"{self.doc_prefix}{kind}.md", title,
                               f"Index of all generated {kind} pages.", "index")
            items = sorted(slugs)
            content = [self._front_matter(rec, [kind, self.project]), self._head(rec), "",
                       f"# {title}", "", "| Name | Link |", "|---|---|"]
            for item in items:
                content.append(f"| {cell(item)} | [{cell(item)}]({urls(item)}) |")
            content += ["", f"[Home]({self.absolute_url()})", ""]
            self._write(rec.file, "\n".join(content))

    def _static_pages(self):
        pages = [
            ("index", "WIN31 source documentation",
             "Deterministic source-level documentation for the Windows 3.1 C and assembly corpus.",
             "# Welcome to the WIN31 source documentation\n\n"
             "This site is generated directly from the repository's C and assembly source. "
             "Every indexed function has a stable page with its original declaration, references and source excerpts.\n\n"
             f"[Getting started]({self.absolute_url('getting-started')}) · [Architecture]({self.absolute_url('architecture')}) · [A–Z index]({self.absolute_url('a-z')}) · [Coverage]({self.absolute_url('coverage')})"),
            ("getting-started", "Getting started and build guide",
             "Regenerate and build the deterministic WIN31 source documentation site.",
             "# Getting started and build guide\n\n"
             "## Regenerate\n\n"
             "From the repository root, install the Python requirements and run:\n\n"
             + code_fence("python -m docgen --config docgen.yaml", "bash") + "\n\n"
             "## Build the site\n\n"
             + code_fence("npm --prefix docs-site ci\nnpm --prefix docs-site run build", "bash") + "\n\n"
             "The generator never modifies the original C or assembly sources. The repository uses per-module "
             "16-bit Microsoft MAKEFILEs; there is no single canonical target build command. See the architecture "
             "and coverage pages for parser limitations and degraded files.\n\n"
             f"[Architecture]({self.absolute_url('architecture')}) · [Coverage]({self.absolute_url('coverage')})"),
            ("architecture", "Architecture and source dialects",
             "Architecture of the deterministic WIN31 documentation pipeline and its assembly dialects.",
             "# Architecture and source dialects\n\n"
             "The pipeline discovers source files, lexes C/C++ and assembly without changing them, builds a stable "
             "symbol index, records cross-references, caches descriptions and emits Docusaurus pages.\n\n"
             "```mermaid\nflowchart LR\n  A[Source corpus] --> B[Discovery and inventory]\n  B --> C[C/C++ and assembly parsers]\n  C --> D[Symbol index]\n  D --> E[Cross-references]\n  E --> F[Descriptions and pages]\n  F --> G[Docusaurus build]\n```\n\n"
             "MASM `PROC/ENDP`, WIN16 `cProc/cEnd`, GAS/TMS `.globl`, NASM `global`, and function-like macros are "
             "handled separately. Local jump labels are not promoted to functions without direct-call evidence.\n\n"
             f"[Getting started]({self.absolute_url('getting-started')}) · [A–Z index]({self.absolute_url('a-z')})"),
            ("coverage", "Coverage, validation and limitations",
             "Generated function counts, reference confidence, degraded files and known documentation limitations.",
             "# Coverage, validation and limitations\n\n"
             + mdx_text(json.dumps(self.coverage, indent=2, sort_keys=True)) + "\n\n"
             f"[A–Z index]({self.absolute_url('a-z')}) · [Getting started]({self.absolute_url('getting-started')})"),
        ]
        for path, title, description, body in pages:
            rec = self._record(path, f"{self.doc_prefix}{path}.md", title, description, "page")
            front = self._front_matter(rec, [self.project, "documentation"])
            self._write(rec.file, front + "\n" + self._head(rec) + "\n" + body + "\n")

    def update_coverage(self, coverage: dict):
        """Refresh only the coverage page after validation, without new records."""
        self.coverage = coverage
        record = next((r for r in self.records if r.path == "coverage"), None)
        if record is None:
            return
        body = ("# Coverage, validation and limitations\n\n"
                + mdx_text(json.dumps(coverage, indent=2, sort_keys=True)) + "\n\n"
                + f"[A–Z index]({self.absolute_url('a-z')}) · [Getting started]({self.absolute_url('getting-started')})")
        self._write(record.file, self._front_matter(record, [self.project, "documentation"])
                    + "\n" + self._head(record) + "\n" + body + "\n")

    def generate(self):
        if self.docs_dir.exists():
            shutil.rmtree(self.docs_dir)
        self.docs_dir.mkdir(parents=True, exist_ok=True)
        self.static_dir.mkdir(parents=True, exist_ok=True)
        total = len(self.index.symbols)
        for number, sym in enumerate(self.index.symbols, 1):
            self._function_page(sym)
            if number % 1000 == 0:
                print(f"  generated {number}/{total} symbol pages")
        for file in sorted(self.index.all_files):
            self._file_page(file)
        for module in sorted(self.module_slugs):
            self._module_page(module)
        self._index_pages()
        self._static_pages()
        search = [{"title": r.title, "description": r.description,
                   "url": self.absolute_url(r.path), "kind": r.kind}
                  for r in sorted(self.records, key=lambda r: (r.kind, r.path))]
        (self.static_dir / "search-index.json").write_text(
            json.dumps(search, ensure_ascii=False, sort_keys=True) + "\n", encoding="utf-8")
        manifest = {
            "pages": [vars(r) for r in sorted(self.records, key=lambda r: r.path)],
            "snippets": sorted(self.snippets, key=lambda s: (s["symbol_id"], s["file"], s["line"])),
            "redactions": self.redactions,
            "symbol_count": total,
            "symbols": [
                {"id": s.id, "name": s.qualified_name, "file": s.file,
                 "line": s.line_start, "line_end": s.line_end, "kind": s.kind.value,
                 "language": s.language.value, "source_hash": s.source_hash,
                 "is_definition": s.is_definition}
                for s in sorted(self.index.symbols, key=lambda s: (s.file, s.line_start, s.id))
            ],
        }
        manifest_path = self.root / self.config["output"].get(
            "manifest_file", "tools/docgen/generated-manifest.json")
        manifest_path.write_text(json.dumps(manifest, ensure_ascii=False, sort_keys=True) + "\n",
                                 encoding="utf-8")
        return manifest
