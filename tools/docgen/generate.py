"""Phase 5: deterministic Docusaurus Markdown/MDX page generation."""
from __future__ import annotations

import html
import json
import os
import re
import shutil
from collections import defaultdict
from typing import Dict, Iterable, List, Optional, Sequence, Tuple
from urllib.parse import quote

from .config import Config, short_hash
from .inventory import module_label, module_of
from .describe import clean_ws
from .symbols import (K_ASM_MACRO, K_ASM_PROC, K_ASM_ROUTINE, K_LAMBDA, K_MACRO_FUNC, LANG_ASM, FileInfo, Symbol, Use)
from .util import code_fence, context_snippet, mdx_escape, slugify, yaml_str


# Docusaurus creates one webpack module per MDX file.  Keep individual modules
# bounded even for functions with thousands of possible references.  The full
# structured use records are still written to static/reference-data.json.
MAX_LINKED_USES = 20
MAX_PLAIN_TEXT_USES = 200
MAX_SOURCE_EXAMPLES = 5
INDEX_PAGE_SIZE = 500
COMPACT_SIDEBAR_THRESHOLD = 200


def esc(s: object) -> str:
    return mdx_escape(str(s if s is not None else ""))


def attr(s: object) -> str:
    return html.escape(str(s if s is not None else ""), quote=True)


def lang_for(sym: Symbol) -> str:
    if sym.language == LANG_ASM:
        return "nasm"
    return "cpp" if sym.language == "c++" else "c"


def route_slug(prefix: str, value: str, stable: str) -> str:
    return "%s/%s-%s" % (prefix.strip("/"), slugify(value), short_hash(stable, n=10))


def fit_description(text: str, maximum: int = 160) -> str:
    text = clean_ws(text)
    if len(text) <= maximum:
        return text
    cut = text[:maximum - 1].rsplit(" ", 1)[0].rstrip(" .,;:")
    return cut + "."


def ensure_description_length(text: str) -> str:
    text = fit_description(text)
    additions = [
        " The page includes the source declaration, definition and indexed references.",
        " Source-linked metadata and reference context are provided on this page.",
        " The entry is generated from the indexed source and its existing comments.",
    ]
    i = 0
    while len(text) < 120 and i < len(additions):
        text += additions[i]
        i += 1
    return fit_description(text)


def append_suffix(text: str, suffix: str, maximum: int) -> str:
    """Append a discriminator without letting truncation erase it."""
    if len(text) + len(suffix) <= maximum:
        return text + suffix
    base = text[:max(0, maximum - len(suffix))].rstrip(" .,;:")
    return (base + suffix)[:maximum]


class SiteGenerator:
    def __init__(self, cfg: Config, symbols: Sequence[Symbol], file_infos: Sequence[FileInfo], xref: dict,
                 descriptions: dict):
        self.cfg = cfg
        self.bounded_output = bool(getattr(cfg, "bounded_output", False))
        self.linked_limit = MAX_LINKED_USES if self.bounded_output else None
        self.plain_limit = MAX_PLAIN_TEXT_USES if self.bounded_output else None
        self.example_limit = MAX_SOURCE_EXAMPLES if self.bounded_output else None
        # Lambdas are indexed as child symbols for source/xref metadata, but do
        # not get standalone pages: their definitions render on the parent page.
        self.all_symbols = sorted(symbols, key=lambda s: (s.file, s.line, s.id))
        self.symbols = [s for s in self.all_symbols if s.kind != K_LAMBDA]
        for sym in self.all_symbols:
            if not sym.module:
                sym.module = module_of(sym.file)
            if not sym.module_label:
                sym.module_label = module_label(sym.module)
        self.file_infos = sorted(file_infos, key=lambda f: f.path)
        self.asm_files = {f.path for f in self.file_infos if f.language == LANG_ASM}
        self.xref = xref
        self.descriptions = descriptions
        self.by_id = {s.id: s for s in self.symbols}
        self.children_by_parent: Dict[str, List[Symbol]] = defaultdict(list)
        for child in self.all_symbols:
            if child.parent:
                self.children_by_parent[child.parent].append(child)
        self.by_file: Dict[str, List[Symbol]] = defaultdict(list)
        for s in self.symbols:
            self.by_file[s.file].append(s)
        self.docs_dir = os.path.join(cfg.docs_site_abs, "docs")
        self.static_dir = os.path.join(cfg.docs_site_abs, "static")
        os.makedirs(self.docs_dir, exist_ok=True)
        os.makedirs(self.static_dir, exist_ok=True)
        self.source_cache: Dict[str, Tuple[List[str], str]] = {}
        self.pages: List[dict] = []
        self.used_titles: set = set()
        self.used_descriptions: set = set()
        self.used_slugs: set = set()
        self.symbol_routes: Dict[str, str] = {}
        self.file_routes: Dict[str, str] = {}
        self.module_routes: Dict[str, str] = {}
        self.search_entries: List[dict] = []

    def source(self, path: str) -> Tuple[List[str], str]:
        if path not in self.source_cache:
            full = os.path.join(self.cfg.root, path)
            try:
                with open(full, "rb") as fh:
                    from .util import decode_source
                    text, _ = decode_source(fh.read())
            except Exception:
                text = ""
            self.source_cache[path] = (text.split("\n"), text)
        return self.source_cache[path]

    def source_link(self, path: str, line: int, end: Optional[int] = None) -> str:
        anchor = "#L%d" % line if not end or end == line else "#L%d-L%d" % (line, end)
        return "%s/blob/%s/%s%s" % (self.cfg.repo_url.rstrip("/"), self.cfg.commit_hash, quote(path), anchor)

    def symbol_route(self, sym: Symbol) -> str:
        if sym.id not in self.symbol_routes:
            self.symbol_routes[sym.id] = "/" + route_slug("functions", sym.name, sym.id)
        return self.symbol_routes[sym.id]

    def file_route(self, path: str) -> str:
        if path not in self.file_routes:
            self.file_routes[path] = "/" + route_slug("files", path, path)
        return self.file_routes[path]

    def module_route(self, module: str) -> str:
        if module not in self.module_routes:
            self.module_routes[module] = "/" + route_slug("modules", module, module)
        return self.module_routes[module]

    def link_symbol(self, sym: Symbol, label: Optional[str] = None) -> str:
        return "[%s](%s/)" % (esc(label or sym.qualified_name), self.symbol_route(sym))

    def link_file(self, path: str, label: Optional[str] = None) -> str:
        return "[%s](%s/)" % (esc(label or path), self.file_route(path))

    def link_module(self, module: str, label: Optional[str] = None) -> str:
        return "[%s](%s/)" % (esc(label or module), self.module_route(module))

    def front_matter(self, title: str, description: str, keywords: Sequence[str], slug: str, sidebar_label: str) -> str:
        title = fit_description(clean_ws(title), maximum=80)
        description = ensure_description_length(description)
        slug = slug.rstrip("/") or "/"  # Docusaurus uses slug / for the documentation home page.
        if slug in self.used_slugs:
            raise ValueError("duplicate generated route/slug: %s" % slug)
        # Resolve title/description collisions without truncating away the discriminator.
        title_base = title
        title_counter = 0
        while title in self.used_titles:
            suffix = " · " + short_hash(slug + ("|" + str(title_counter) if title_counter else ""), n=8)
            title = append_suffix(title_base, suffix, 80)
            title_counter += 1
        description_base = description
        description_counter = 0
        while description in self.used_descriptions:
            suffix = " Ref " + short_hash(slug + ("|" + str(description_counter) if description_counter else ""), n=8)
            description = append_suffix(description_base, suffix, 160)
            description_counter += 1
        self.used_titles.add(title)
        self.used_descriptions.add(description)
        self.used_slugs.add(slug)
        self._last_front = {"title": title, "description": description, "slug": slug}
        return "\n".join([
            "---",
            "title: " + yaml_str(title),
            "description: " + yaml_str(description),
            "keywords: " + json.dumps(list(keywords), ensure_ascii=False),
            "slug: " + yaml_str(slug),
            "sidebar_label: " + yaml_str(sidebar_label),
            "---",
        ])

    def json_ld(self, route: str, title: str, description: str, code: str = "", language: str = "") -> dict:
        url = self.cfg.url.rstrip("/") + route + "/"
        breadcrumbs = [
            {"@type": "ListItem", "position": 1, "name": "Home", "item": self.cfg.url.rstrip("/") + "/"},
            {"@type": "ListItem", "position": 2, "name": title, "item": url},
        ]
        article = {
            "@context": "https://schema.org", "@type": "TechArticle", "headline": title, "description": description,
            "url": url, "inLanguage": self.cfg.site_language, "isPartOf": {"@type": "WebSite", "name": self.cfg.project_name,
                                                                            "url": self.cfg.url},
        }
        if code:
            article["softwareSourceCode"] = {"@type": "SoftwareSourceCode", "code": code, "programmingLanguage": language,
                                              "target": self.cfg.repo_url}
        return {"@context": "https://schema.org", "@graph": [
            article,
            {"@type": "BreadcrumbList", "itemListElement": breadcrumbs},
        ]}

    def write_page(self, route: str, body: str, title: str, description: str, keywords: Sequence[str],
                   sidebar_label: str, symbol_id: str = "", code: str = "", language: str = "",
                   search_text: str = "") -> str:
        slug = route.rstrip("/") or "/"
        front = self.front_matter(title, description, keywords, slug, sidebar_label)
        actual = self._last_front
        title = actual["title"]
        description = actual["description"]
        slug = actual["slug"]
        url = self.cfg.url.rstrip("/") + (route.rstrip("/") or "") + "/"
        ld = self.json_ld(route, title, description, code, language)
        # JSON.stringify evaluates to an object at build time and emits a JSON-LD object,
        # rather than a JSON string containing escaped quotes.  Escape '<' for HTML safety.
        ld_json = json.dumps(ld, ensure_ascii=False, sort_keys=True).replace("<", "\\u003c")
        ld_expression = "JSON.stringify(" + ld_json + ")"
        head = "\n".join([
            "import Head from '@docusaurus/Head';",
            "",
            "<Head>",
            '  <link rel="canonical" href="%s" />' % attr(url),
            '  <meta property="og:title" content="%s" />' % attr(title),
            '  <meta property="og:description" content="%s" />' % attr(description),
            '  <meta property="og:url" content="%s" />' % attr(url),
            '  <meta property="og:image" content="%s" />' % attr(self.cfg.url.rstrip("/") + "/img/social.svg"),
            '  <meta name="twitter:card" content="summary_large_image" />',
            '  <script type="application/ld+json">{%s}</script>' % ld_expression,
            "</Head>",
            "",
        ])
        relative = route.strip("/") or "index"
        path = os.path.join(self.docs_dir, relative + ".mdx")
        os.makedirs(os.path.dirname(path), exist_ok=True)
        with open(path, "w", encoding="utf-8", newline="\n") as fh:
            fh.write(front + "\n\n" + head + body.rstrip() + "\n")
        self.pages.append({"route": route.rstrip("/") or "/", "path": os.path.relpath(path, self.cfg.docs_site_abs).replace(os.sep, "/"),
                           "title": title, "description": description, "slug": slug, "symbol_id": symbol_id,
                           "snippets": getattr(self, "_current_snippets", [])})
        self._current_snippets = []
        self.search_entries.append({"title": title, "url": route.rstrip("/") or "/", "text": clean_ws(search_text or body)[:200000]})
        return path

    def breadcrumbs(self, items: Sequence[Tuple[str, str]]) -> str:
        # Use explicit absolute routes; Docusaurus checks them at build time.
        parts = ["[Home](%s)" % "/"]
        for label, route in items:
            parts.append("[%s](%s/)" % (esc(label), route.rstrip("/") or "/"))
        return '<nav aria-label="Breadcrumb">\n\n' + " › ".join(parts) + "\n\n</nav>"

    def code_block(self, text: str, language: str) -> str:
        fence = code_fence(text)
        return "%s%s\n%s\n%s" % (fence, language, text, fence)

    def caller_route(self, symbol_id: str) -> str:
        symbol = self.by_id.get(symbol_id)
        if symbol is None:
            # Resolve through a child lambda to its parent function page.
            symbol = next((s for s in self.all_symbols if s.id == symbol_id and s.parent in self.by_id), None)
            if symbol is not None:
                symbol = self.by_id.get(symbol.parent)
        return self.symbol_route(symbol) if symbol is not None else ""

    def render_used_by(self, uses: Sequence[Use], start: int = 0, end: Optional[int] = None) -> str:
        selected = list(uses[start:end])
        if not selected:
            return "No references found. This does not imply that the function is unused or dead code."
        rows = ["| Caller | Use site | Use type | Confidence |", "|---|---|---|---|"]
        for u in selected:
            caller = self.by_id.get(u.caller)
            caller_text = self.link_symbol(caller, u.caller_name) if caller else esc(u.caller_name or "File scope")
            site = "[%s:%d](%s)" % (esc(u.file), u.line, self.source_link(u.file, u.line))
            rows.append("| %s | %s | %s | %s |" % (caller_text, site, esc(u.use_type), esc(u.confidence)))
        return "\n".join(rows)

    def render_plain_uses(self, uses: Sequence[Use], start: int, end: int) -> str:
        """Render a bounded, non-MDX list of additional source locations.

        These rows are deliberately plain text inside a fence.  A table containing
        thousands of Markdown links creates a very large MDX AST and can exhaust
        webpack's heap.  The complete records remain available in reference-data.json.
        """
        selected = list(uses[start:end])
        if not selected:
            return ""
        rows = ["Caller | Source | Use type | Confidence"]
        for u in selected:
            caller = clean_ws(u.caller_name or u.caller or "File scope")
            rows.append("%s | %s:%d | %s | %s" % (caller, u.file, u.line, u.use_type, u.confidence))
        return self.code_block("\n".join(rows), "text")

    def reference_data_link(self, label: str = "complete structured reference data") -> str:
        # Docusaurus treats pathname:// as an explicit regular-HTML-link escape
        # hatch, so a static JSON file is not mistaken for a missing route.
        return "[%s](pathname:///reference-data.json)" % esc(label)

    def render_examples(self, uses: Sequence[Use], start: int = 0, end: Optional[int] = None) -> str:
        selected = list(uses[start:end])
        if not selected:
            return "No use sites were detected, so there are no source-context examples to extract."
        out = []
        for u in selected:
            lines, text = self.source(u.file)
            if not lines or u.line < 1 or u.line > len(lines):
                out.append("### Use site: `%s:%d`\n\nThe indexed use site is outside the decoded source range; no snippet is fabricated." % (esc(u.file), u.line))
                continue
            first, context = context_snippet(lines, u.line, before=2, after=3)
            language = "nasm" if u.file in self.asm_files else "c"
            comment = ("; " if language == "nasm" else "// ") + "File: %s, line %d" % (u.file, u.line)
            code = comment + "\n" + context
            out.append("### Use site: `%s` at `%s:%d`\n\n%s" % (esc(u.caller_name), esc(u.file), u.line,
                                                                  self.code_block(code, language)))
            self._current_snippets.append({"page": self.caller_route(u.caller),
                                           "source_file": u.file, "source_line": u.line, "first_line": first,
                                           "code": context, "comment": comment})
        return "\n\n".join(out)

    def render_function(self, sym: Symbol) -> None:
        route = self.symbol_route(sym)
        desc = self.descriptions.get(sym.id, {})
        uses = [Use.from_dict(x) for x in self.xref.get("uses_by_target", {}).get(sym.id, [])]
        callees = [self.by_id[x] for x in self.xref.get("callees", {}).get(sym.id, []) if x in self.by_id]
        related = [x for x in self.by_file.get(sym.file, []) if x.id != sym.id and (not sym.cls or x.cls == sym.cls)]
        related.sort(key=lambda x: (x.name, x.line, x.id))
        title = "%s — %s — %s" % (sym.name, clean_ws(sym.signature)[:42], self.cfg.project_short_name)
        description = "%s Source: %s:%d." % (desc.get("summary", sym.name), sym.file, sym.line)
        self._current_snippets = []
        parts: List[str] = []
        parts.append(self.breadcrumbs([("Functions", "/functions"), (sym.name, route)]))
        parts.append("# %s" % esc(sym.name))
        parts.append(esc(desc.get("summary", "")))
        parts.append("## Metadata\n\n" + "\n".join([
            "- **Language:** %s" % esc(sym.language),
            "- **Source:** [%s:%d%s](%s)" % (esc(sym.file), sym.line, "–%d" % sym.end_line if sym.end_line != sym.line else "",
                                               self.source_link(sym.file, sym.line, sym.end_line)),
            "- **Module:** %s" % self.link_module(sym.module, sym.module_label or sym.module),
            "- **Linkage:** %s" % esc(sym.linkage),
            "- **Build conditions:** %s" % (esc(", ".join(sym.conditions)) if sym.conditions else "No preprocessor condition recorded"),
            "- **Parser:** %s%s" % (esc(", ".join(sym.parsers)), " (**degraded mode**)" if sym.degraded else ""),
        ]))
        signature = sym.signature or sym.decl or sym.name
        parts.append("## Signature\n\n" + self.code_block(signature, lang_for(sym)))
        if sym.definition:
            parts.append("## Full definition\n\n" + self.code_block(sym.definition, lang_for(sym)))
        else:
            parts.append("## Full definition\n\nNo definition is present in the indexed tree; this is an external declaration.")
        for lambda_id in sym.lambdas:
            lambda_sym = next((s for s in self.all_symbols if s.id == lambda_id), None)
            if lambda_sym is None:
                continue
            lambda_source = "No source excerpt is available for this lambda."
            if lambda_sym.definition:
                lambda_source = self.code_block(lambda_sym.definition, lang_for(lambda_sym))
            parts.append("### Lambda defined at %s:%d\n\n%s" %
                         (esc(lambda_sym.file), lambda_sym.line, lambda_source))
        description_parts = [esc(desc.get("details", ""))]
        params = desc.get("parameters", [])
        if params:
            rows = ["| Parameter | Type | Description |", "|---|---|---|"]
            for p in params:
                rows.append("| `%s` | %s | %s |" % (esc(p.get("name", "")), esc(p.get("type", "")), esc(p.get("description", ""))))
            description_parts.append("### Parameters\n\n" + "\n".join(rows))
        else:
            description_parts.append("### Parameters\n\nNo parameters are declared in the indexed source.")
        for heading, key in [("Returns", "returns"), ("Side effects", "side_effects"), ("Errors", "errors"),
                             ("Memory ownership", "memory_ownership"), ("Thread and interrupt safety", "thread_safety"),
                             ("Complexity", "complexity"), ("Notes", "notes")]:
            if desc.get(key):
                description_parts.append("### %s\n\n%s" % (heading, esc(desc[key])))
        if sym.language == LANG_ASM:
            asm_lines = ["### Assembly details", "",
                         "- **Calling convention/flags:** %s" % esc(sym.calling_convention or "not recorded"),
                         "- **Registers read (lexical scan):** %s" % esc(", ".join(sym.registers_used) or "none identified"),
                         "- **Registers written (lexical scan):** %s" % esc(", ".join(sym.registers_clobbered) or "none identified"),
                         "- **Stack/return text:** %s" % esc(sym.stack_effect or "not recorded")]
            description_parts.append("\n".join(asm_lines))
        parts.append("## Description\n\n" + "\n\n".join(description_parts))
        linked_end = len(uses) if self.linked_limit is None else min(len(uses), self.linked_limit)
        plain_end = len(uses) if self.plain_limit is None else min(len(uses), self.plain_limit)
        example_end = len(uses) if self.example_limit is None else min(len(uses), self.example_limit)
        parts.append("## Used by\n\n" + self.render_used_by(uses, 0, linked_end))
        if len(uses) > linked_end and plain_end > linked_end:
            parts.append("<details>\n\n<summary>Additional source locations (%d shown)</summary>\n\n%s\n\n</details>" %
                         (plain_end - linked_end, self.render_plain_uses(uses, linked_end, plain_end)))
        if len(uses) > plain_end:
            parts.append("The remaining %d use sites are not expanded inline. %s; their source paths, lines, callers and confidence values are retained in that file." %
                         (len(uses) - plain_end, self.reference_data_link()))
        parts.append("## Usage examples\n\n" + self.render_examples(uses, 0, example_end))
        if len(uses) > example_end:
            parts.append("Only the first %d use sites have inline source examples. The other %d source locations are listed above or retained in %s; no behavior is inferred from an omitted example." %
                         (example_end, len(uses) - example_end, self.reference_data_link()))
        if callees:
            parts.append("## Calls\n\n" + "\n".join("- %s" % self.link_symbol(c) for c in callees))
        elif sym.indirect_calls:
            parts.append("## Calls\n\nNo direct callee could be resolved. Indirect call expressions recorded in the body: %s." %
                         esc(", ".join(str(x.get("expr", "")) for x in sym.indirect_calls)))
        else:
            parts.append("## Calls\n\nNo indexed direct callees were found in this definition.")
        if related:
            parts.append("## Related\n\n" + "\n".join("- %s" % self.link_symbol(x) for x in related))
        else:
            parts.append("## Related\n\nNo other indexed function shares this file or class.")
        body = "\n\n".join(parts)
        search_text = " ".join([sym.qualified_name, sym.signature, sym.definition, desc.get("details", ""), desc.get("summary", "")])
        self.write_page(route, body, title, description, [sym.name, sym.language, self.cfg.project_short_name],
                        sym.name, symbol_id=sym.id, code=signature, language=lang_for(sym), search_text=search_text)

    def render_file(self, fi: FileInfo) -> None:
        route = self.file_route(fi.path)
        syms = self.by_file.get(fi.path, [])
        title = "File %s — %s" % (fi.path, self.cfg.project_short_name)
        description = "Source file %s: %d lines, %s; indexed functions, declarations and build metadata." % (fi.path, fi.lines, fi.language)
        self._current_snippets = []
        parts = [self.breadcrumbs([("Files", "/files"), (fi.path, route)]), "# File: %s" % esc(fi.path),
                 "## Metadata\n\n" + "\n".join([
                     "- **Source:** [%s](%s)" % (esc(fi.path), self.source_link(fi.path, 1)),
                     "- **Module:** %s" % self.link_module(fi.module, fi.module_label),
                     "- **Language/role:** %s / %s" % (esc(fi.language), esc(fi.role)),
                     "- **Lines:** %d; **encoding:** %s" % (fi.lines, esc(fi.encoding)),
                     "- **Parser:** %s%s" % (esc(", ".join(fi.parsed_by)), " (**degraded mode**)" if fi.degraded else ""),
                 ])]
        if fi.notes:
            parts.append("## Parser notes\n\n" + "\n".join("- " + esc(n) for n in fi.notes))
        parts.append("## Functions and declarations\n\n" + ("\n".join("- %s — line %d" % (self.link_symbol(s), s.line) for s in syms) if syms else "No function definitions or external declarations were indexed in this file."))
        for heading, key in [("Global data", "globals"), ("Structures and classes", "structs"), ("Enumerations", "enums"),
                             ("Typedefs", "typedefs"), ("Includes", "include_names"), ("Preprocessor conditions", "conditions")]:
            values = getattr(fi, key, []) or []
            if not values:
                continue
            if key == "globals":
                content = "\n".join("- `%s` — %s" % (esc(x.get("name", "")), esc(x.get("type", ""))) for x in values)
            elif key in ("structs", "enums", "typedefs"):
                content = "\n".join("- %s" % self.data_link(key[:-1] if key != "structs" else "struct", x, fi) for x in values)
            elif key == "include_names":
                content = "\n".join("- `%s` (line %d)" % (esc(x.get("name", "")), x.get("line", 0)) for x in values)
            else:
                content = "\n".join("- `%s`" % esc(x) for x in values)
            parts.append("## %s\n\n%s" % (heading, content))
        body = "\n\n".join(parts)
        self.write_page(route, body, title, description, [fi.path, fi.language, self.cfg.project_short_name], fi.path,
                        search_text=" ".join([fi.path] + [s.definition for s in syms]))

    def data_route(self, kind: str, item: dict, fi: FileInfo) -> str:
        name = item.get("name", "unnamed")
        # Parser metadata can contain repeated records at one line.  Include the declaration
        # text so distinct declarations cannot overwrite one another; identical records are
        # deduplicated by render_data_pages below.
        stable = "%s|%s|%s|%d|%s" % (kind, name, fi.path, item.get("line", 0),
                                      short_hash(item.get("text", ""), n=12))
        return "/" + route_slug(kind + "s", name, stable)

    def data_link(self, kind: str, item: dict, fi: FileInfo) -> str:
        return "[%s](%s/)" % (esc(item.get("name", "")), self.data_route(kind, item, fi))

    def render_data_pages(self) -> None:
        seen_routes = set()
        for fi in self.file_infos:
            for kind, key in [("struct", "structs"), ("enum", "enums"), ("typedef", "typedefs"), ("global", "globals")]:
                for item in getattr(fi, key, []) or []:
                    name = item.get("name", "")
                    if not name:
                        continue
                    route = self.data_route(kind, item, fi)
                    if route in seen_routes:
                        continue
                    seen_routes.add(route)
                    title = "%s %s — %s" % (kind.capitalize(), name, self.cfg.project_short_name)
                    description = "%s %s declared in %s at line %d; source declaration and containing file are linked."
                    description %= (kind, name, fi.path, item.get("line", 0))
                    text = item.get("text", "")
                    self._current_snippets = []
                    body = "\n\n".join([
                        self.breadcrumbs([("Files", "/files"), (fi.path, self.file_route(fi.path)), (name, route)]),
                        "# %s: %s" % (kind.capitalize(), esc(name)),
                        "## Metadata\n\n- **Containing file:** %s\n- **Source line:** [%d](%s)\n- **Kind:** %s" %
                        (self.link_file(fi.path), item.get("line", 0), self.source_link(fi.path, item.get("line", 0)), esc(kind)),
                        "## Declaration\n\n" + (self.code_block(text, "cpp" if fi.language == "c++" else "c") if text else "No declaration text was recovered."),
                        "## Containing file functions\n\n" + "\n".join("- %s" % self.link_symbol(s) for s in self.by_file.get(fi.path, [])),
                    ])
                    self.write_page(route, body, title, description, [name, kind, fi.path], name, code=text,
                                    language="c", search_text=name + " " + text)

    def render_module(self, module: str) -> None:
        route = self.module_route(module)
        files = [f for f in self.file_infos if f.module == module]
        syms = [s for s in self.symbols if s.module == module]
        label = files[0].module_label if files else module
        title = "Module %s — %s" % (label, self.cfg.project_short_name)
        description = "Module %s contains %d indexed source files and %d functions or assembly routines." % (label, len(files), len(syms))
        self._current_snippets = []
        body = "\n\n".join([
            self.breadcrumbs([("Modules", "/modules"), (label, route)]), "# Module: %s" % esc(label),
            "## Contents\n\n" + "\n".join("- %s" % self.link_file(f.path) for f in files),
            "## Functions and routines\n\n" + "\n".join("- %s — %s" % (self.link_symbol(s), esc(s.file)) for s in syms),
        ])
        self.write_page(route, body, title, description, [module, self.cfg.project_short_name], label,
                        search_text=label + " " + " ".join(s.definition for s in syms))

    def write_paginated_index(self, route: str, title: str, description: str, keywords: Sequence[str],
                              sidebar_label: str, items: Sequence[Tuple[str, str, str]], intro: str,
                              search_prefix: str) -> None:
        """Write an index as bounded MDX modules without dropping any entries.

        Each item is (optional heading, rendered Markdown line, search text).  The
        first page keeps the original route; later pages use /page/N routes.
        """
        chunks = [list(items[start:start + INDEX_PAGE_SIZE])
                  for start in range(0, len(items), INDEX_PAGE_SIZE)] or [[]]
        total = len(chunks)
        self._current_snippets = []
        for index, chunk in enumerate(chunks):
            page_route = route if index == 0 else "%s/page/%d" % (route, index + 1)
            page_title = title if index == 0 else "%s — page %d" % (title, index + 1)
            page_description = description if index == 0 else "%s Page %d of %d." % (description, index + 1, total)
            if index == 0:
                breadcrumbs = self.breadcrumbs([])
            else:
                breadcrumbs = self.breadcrumbs([(title, route), ("Page %d" % (index + 1), page_route)])
            parts = [breadcrumbs, "# %s" % esc(title)]
            if intro:
                parts.append(intro)
            if total > 1:
                navigation = ["Page %d of %d." % (index + 1, total)]
                if index > 0:
                    previous = route if index == 1 else "%s/page/%d" % (route, index)
                    navigation.append("[Previous](%s/)" % previous)
                if index + 1 < total:
                    navigation.append("[Next](%s/page/%d/)" % (route, index + 2))
                parts.append(" ".join(navigation))
            groups: List[Tuple[str, List[str]]] = []
            for heading, markdown, _search in chunk:
                if not groups or groups[-1][0] != heading:
                    groups.append((heading, []))
                groups[-1][1].append(markdown)
            for heading, lines in groups:
                if heading:
                    parts.append("## %s" % esc(heading))
                parts.append("\n".join(lines))
            search_text = search_prefix + " " + " ".join(item[2] for item in chunk)
            self.write_page(page_route, "\n\n".join(parts), page_title, page_description, keywords,
                            sidebar_label, search_text=search_text)

    def render_indexes(self, report: dict) -> None:
        self._current_snippets = []
        home = "\n\n".join([
            self.breadcrumbs([]), "# Windows 3.1 Source Tree documentation", "",
            "This site is generated from the C and x86 assembly source in the repository. Every indexed function or assembly routine has a source-linked page.",
            "## Start here\n\n- [Getting started and build notes](/getting-started/)\n- [Architecture and parser pipeline](/architecture/)\n- [A–Z function index](/a-z/)\n- [Coverage and validation report](/coverage/)\n- [Modules](/modules/) and [files](/files/)",
            "## Source-derived documentation\n\nStatements not supported directly by source or comments are marked **Inferred**. No dead-code claim is made from an empty reference list.",
        ])
        self.write_page("/", home, "Windows 3.1 Source Tree — source documentation",
                        "Generated documentation for the Windows 3.1 C and assembly source tree, with source-linked functions, references and build notes.",
                        [self.cfg.project_short_name, "Windows 3.1", "source documentation"], "Home", search_text=home)
        getting = "\n\n".join([
            self.breadcrumbs([]), "# Getting started and build notes",
            "## Documentation pipeline\n\n```bash\nPYTHONPATH=tools python -m docgen --config docgen.yaml\n```\n\nThe command discovers source files, parses C/C++ and assembly, builds references and descriptions, validates the index, and writes the Docusaurus content.",
            "## Website\n\n```bash\nnpm --prefix docs-site ci\nnpm --prefix docs-site run build\n```\n\nThe original product build uses the Microsoft C/ MASM/NMAKE tool chain recorded in `INVENTORY.md`. The original build command is not executable in this Linux environment; parser flags are synthesized and degraded files are reported.",
            "## Source links\n\nSource links point to the commit recorded in `docgen.yaml` (or the current Git HEAD). Code blocks are read from disk by the generator; they are not retyped.",
        ])
        self.write_page("/getting-started", getting, "Getting started and build notes — Windows 3.1",
                        "Build and regeneration instructions for the Windows 3.1 source documentation pipeline and Docusaurus website.",
                        ["build", "documentation", self.cfg.project_short_name], "Getting started", search_text=getting)
        architecture = "\n\n".join([
            self.breadcrumbs([]), "# Architecture and parser pipeline",
            "```mermaid\nflowchart LR\n  C[C and C++ sources] --> T[tree-sitter index]\n  T --> F[independent lexical scan]\n  A[MASM GAS NASM sources] --> P[assembly index]\n  F --> X[cross-reference graph]\n  P --> X\n  X --> D[deterministic MDX pages]\n```",
            "## Stages\n\n1. Discovery inventories source, build and documentation files.\n2. C/C++ parsing uses tree-sitter with a lexical fallback for Microsoft C extensions and inactive preprocessor branches.\n3. Assembly parsing recognizes MASM procedures/macros and explicit GAS/NASM global function labels.\n4. Cross references separate confirmed direct uses from possible indirect or normalized uses.\n5. Descriptions merge authored JSON overrides with deterministic source-derived text.\n6. Validation checks page coverage, source snippets, metadata uniqueness and links.",
        ])
        self.write_page("/architecture", architecture, "Architecture and parser pipeline — Windows 3.1",
                        "Architecture of the deterministic C C++ assembly documentation pipeline, including parsing, references and validation stages.",
                        ["architecture", "parsers", self.cfg.project_short_name], "Architecture", search_text=architecture)
        groups: Dict[str, List[Symbol]] = defaultdict(list)
        for s in self.symbols:
            groups[(s.name[:1].upper() if s.name[:1].isalpha() else "#")].append(s)
        az_items: List[Tuple[str, str, str]] = []
        for letter in sorted(groups):
            for s in sorted(groups[letter], key=lambda x: (x.name.lower(), x.file, x.line, x.id)):
                az_items.append((letter, "- %s — `%s:%d`" % (self.link_symbol(s), esc(s.file), s.line), s.qualified_name))
        self.write_paginated_index(
            "/a-z", "A–Z function index", "Alphabetical index of every indexed C function, external declaration, assembly procedure and macro in the source tree.",
            ["function index", self.cfg.project_short_name], "A–Z index", az_items, "", "A-Z")
        function_items = [
            ("", "- %s — %s" % (self.link_symbol(s), esc(s.file)), s.name)
            for s in sorted(self.symbols, key=lambda x: (x.name.lower(), x.file, x.line, x.id))
        ]
        self.write_paginated_index(
            "/functions", "Functions and routines", "Complete indexed list of C functions, external declarations, assembly procedures and macros with source locations.",
            ["functions", self.cfg.project_short_name], "Functions", function_items,
            "All function and routine pages are also linked from the [A–Z index](/a-z/).", "functions")
        file_items = [("", "- %s" % self.link_file(f.path), f.path) for f in self.file_infos]
        self.write_paginated_index(
            "/files", "Source files", "Index of every parsed C header C source and assembly file in the Windows 3.1 source tree.",
            ["files", self.cfg.project_short_name], "Files", file_items, "", "files")
        modules = sorted({f.module for f in self.file_infos})
        module_items = [("", "- %s" % self.link_module(m), m) for m in modules]
        self.write_paginated_index(
            "/modules", "Modules", "Module index for the Windows 3.1 applications core drivers DOS SONIC and Help source trees.",
            ["modules", self.cfg.project_short_name], "Modules", module_items, "", "modules")
        stats = report.get("xref", {}).get("stats", {})
        if self.bounded_output:
            reference_rendering = ("up to %d linked rows, %d plain-text source locations and %d source examples per function page" %
                                   (MAX_LINKED_USES, MAX_PLAIN_TEXT_USES, MAX_SOURCE_EXAMPLES))
        else:
            reference_rendering = "all indexed use sites and source examples are rendered inline"
        coverage = "\n\n".join([
            self.breadcrumbs([]), "# Coverage and validation report",
            "## Indexed functions\n\n- **Function and routine pages:** %d" % len(self.symbols),
            "- **Confirmed references:** %d" % stats.get("confirmed_uses", 0),
            "- **Possible references:** %d" % stats.get("possible_uses", 0),
            "- **Files parsed in degraded mode:** %d" % sum(1 for f in self.file_infos if f.degraded),
            "- **Functions with no detected references:** %d (not a dead-code claim)" % stats.get("no_references_found", 0),
            "- **Reference rendering:** %s. The complete target-use records are in %s." %
            (reference_rendering, self.reference_data_link()),
            "## Validation\n\nSee `COVERAGE.md` and `build/docgen/validation.json` for the checks actually run and any failures. Lighthouse scores are reported only when a browser measurement was run.",
        ])
        self.write_page("/coverage", coverage, "Coverage and validation report — Windows 3.1",
                        "Coverage counts, reference confidence totals, degraded parser files and validation status for the generated source documentation.",
                        ["coverage", "validation", self.cfg.project_short_name], "Coverage", search_text=coverage)

    def write_sidebars(self) -> None:
        """Write a deterministic sidebar without huge autogenerated payloads."""
        overview = ["index", "getting-started", "architecture", "a-z", "coverage"]
        items = [json.dumps(x) for x in overview]
        page_counts: Dict[str, int] = defaultdict(int)
        first_routes: Dict[str, str] = {}
        for page in self.pages:
            parts = page.get("path", "").replace(os.sep, "/").split("/")
            if len(parts) > 2 and parts[0] == "docs":
                directory = parts[1]
                page_counts[directory] += 1
                first_routes.setdefault(directory, page.get("route", "/"))
        directories = [
            ("functions", "Functions and routines", True),
            ("files", "Source files", True),
            ("modules", "Modules", True),
            ("structs", "Structures and classes", False),
            ("enums", "Enumerations", False),
            ("typedefs", "Typedefs", False),
            ("globals", "Global data", False),
        ]
        for directory, label, has_index in directories:
            if not os.path.isdir(os.path.join(self.docs_dir, directory)):
                continue
            if page_counts.get(directory, 0) > COMPACT_SIDEBAR_THRESHOLD:
                # Autogeneration here would serialize every document into the
                # version props.  The paginated index/first entry remains a
                # real navigation link without that quadratic payload.
                href = "/%s/" % directory if has_index else first_routes[directory].rstrip("/") + "/"
                suffix = "index" if has_index else "first entry"
                items.append(json.dumps({"type": "link", "label": "%s (%s)" % (label, suffix), "href": href},
                                        ensure_ascii=False))
                continue
            link = ",link:{type:'doc',id:'%s'}" % directory if has_index else ""
            items.append("{type:'category',label:'%s'%s,items:[{type:'autogenerated',dirName:'%s'}]}" %
                         (label, link, directory))
        text = ("import type {SidebarsConfig} from '@docusaurus/plugin-content-docs';\n\n"
                "const sidebars: SidebarsConfig = {\n  docs: [\n    " + ",\n    ".join(items) + ",\n  ],\n};\n\nexport default sidebars;\n")
        with open(os.path.join(self.cfg.docs_site_abs, "sidebars.ts"), "w", encoding="utf-8", newline="\n") as fh:
            fh.write(text)

    def generate(self, report: dict) -> dict:
        # docs/ is entirely generated by this pipeline.  Rebuild it so a smaller
        # pilot or a changed source selection cannot leave stale routes behind.
        if os.path.isdir(self.docs_dir):
            shutil.rmtree(self.docs_dir)
        os.makedirs(self.docs_dir, exist_ok=True)
        self.pages = []
        self.search_entries = []
        self.used_titles = set()
        self.used_descriptions = set()
        self.used_slugs = set()
        self.symbol_routes = {}
        self.file_routes = {}
        self.module_routes = {}
        self._current_snippets = []
        # Routes are assigned before any page links are rendered.
        for s in self.symbols:
            self.symbol_route(s)
        for f in self.file_infos:
            self.file_route(f.path)
        for m in sorted({f.module for f in self.file_infos}):
            self.module_route(m)
        for s in self.symbols:
            self.render_function(s)
        for f in self.file_infos:
            self.render_file(f)
        self.render_data_pages()
        for m in sorted({f.module for f in self.file_infos}):
            self.render_module(m)
        self.render_indexes(report)
        with open(os.path.join(self.static_dir, "search-index.json"), "w", encoding="utf-8", newline="\n") as fh:
            json.dump(sorted(self.search_entries, key=lambda x: x["url"]), fh, ensure_ascii=False, sort_keys=True)
            fh.write("\n")
        # Keep every target-use record available without putting thousands of
        # Markdown links and source snippets into each function's MDX module.
        reference_data = {
            "stats": self.xref.get("stats", {}),
            "uses_by_target": self.xref.get("uses_by_target", {}),
            "unresolved": self.xref.get("unresolved", []),
        }
        with open(os.path.join(self.static_dir, "reference-data.json"), "w", encoding="utf-8", newline="\n") as fh:
            json.dump(reference_data, fh, ensure_ascii=False, sort_keys=True, separators=(",", ":"))
            fh.write("\n")
        self.write_sidebars()
        os.makedirs(self.cfg.out_dir_abs, exist_ok=True)
        with open(os.path.join(self.cfg.out_dir_abs, "pages.json"), "w", encoding="utf-8", newline="\n") as fh:
            json.dump(sorted(self.pages, key=lambda p: p["route"]), fh, ensure_ascii=False, sort_keys=True, indent=1)
            fh.write("\n")
        return {"pages": len(self.pages), "function_pages": len(self.symbols), "file_pages": len(self.file_infos),
                "search_entries": len(self.search_entries),
                "reference_data_uses": sum(len(v) for v in self.xref.get("uses_by_target", {}).values()),
                "reference_data_unresolved": len(self.xref.get("unresolved", [])),
                "bounded_output": self.bounded_output,
                "inline_reference_limits": {"linked_uses": self.linked_limit, "plain_text_uses": self.plain_limit,
                                             "source_examples": self.example_limit, "index_entries": INDEX_PAGE_SIZE}}
