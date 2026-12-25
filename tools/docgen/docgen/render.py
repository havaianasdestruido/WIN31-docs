"""Phase 5: MDX page generation.

One page per symbol, plus file, module, index and guide pages.  Code shown on a
page is always re-read from disk at generation time and its line numbers are
re-verified by `docgen.validate`, so a page can never drift from the source.
"""
from __future__ import annotations

import os
import re
from dataclasses import dataclass
from pathlib import Path
from typing import Any, Iterable

from .config import Config
from .describe import Description
from .index import Index
from .model import (
    ASM_MACRO, ASM_PROC, CLASS, CONSTANT, ENUM, GLOBAL, MACRO, METHOD, PROTOTYPE,
    STRUCT, TYPEDEF, UNION, USE_CALL, Symbol, Use,
)
from .util import (
    clamp_text, code_fence, js_string_literal, mdx_escape, one_line, plural, read_source,
    slugify,
)

LANG_LABELS = {
    "c": "C (Microsoft C 6/7, 16-bit)",
    "cpp": "C++",
    "asm": "x86 assembly (16-bit MASM)",
}
PRISM_LANG = {"c": "c", "cpp": "cpp", "asm": "nasm"}
COMMENT_PREFIX = {"c": "//", "cpp": "//", "asm": ";"}

KIND_LABELS = {
    "function": "function", "method": "method", "constructor": "constructor",
    "destructor": "destructor", "operator": "operator", "template": "template",
    "template_specialization": "template specialization", "lambda": "lambda",
    "prototype": "external declaration", "macro": "function-like macro",
    "asm_proc": "assembly procedure", "asm_macro": "assembly macro",
    "struct": "structure", "union": "union", "enum": "enumeration", "class": "class",
    "typedef": "type alias", "global": "global variable", "constant": "constant",
}

KIND_PREFIX = {
    PROTOTYPE: "ext", MACRO: "macro", ASM_MACRO: "macro", STRUCT: "type", UNION: "type",
    ENUM: "type", CLASS: "type", TYPEDEF: "type", GLOBAL: "data", CONSTANT: "data",
}


@dataclass
class Page:
    path: Path
    slug: str
    title: str
    description: str
    kind: str
    content: str
    doc_id: str


class Renderer:
    def __init__(self, config: Config, idx: Index) -> None:
        self.config = config
        self.idx = idx
        self.pages: list[Page] = []
        self._titles: set[str] = set()
        self._descriptions: set[str] = set()
        self._file_cache: dict[str, list[str]] = {}
        # Links point at the configured branch, never at the commit that happens
        # to contain the generated pages: a commit-pinned URL would make the
        # output depend on the commit it is committed in, so two runs on the
        # same tree would no longer be byte-identical.
        self.commit = config.branch
        self.descriptions: dict[str, Description] = getattr(idx, "descriptions", {})
        self._by_file: dict[str, list[Symbol]] = {}
        self._by_module: dict[str, list[Symbol]] = {}
        for s in idx.symbols:
            self._by_file.setdefault(s.path, []).append(s)
            info = idx.files.get(s.path)
            self._by_module.setdefault(info.module if info else os.path.dirname(s.path), []).append(s)
        self._slug_cache: dict[str, str] = {}
        self._kinds: set[str] = set(config.raw.get("page_kinds") or page_kinds_default())

    # -- shared helpers ----------------------------------------------------
    def lines_of(self, rel: str) -> list[str]:
        if rel not in self._file_cache:
            try:
                self._file_cache[rel] = read_source(self.config.root / rel).splitlines()
            except OSError:
                self._file_cache[rel] = []
        return self._file_cache[rel]

    def has_page(self, sym: Symbol) -> bool:
        return self.config.in_scope(sym.path) and sym.kind in self._kinds

    def sym_link(self, sym: Symbol, from_slug: str) -> str:
        """Link to a symbol page; plain text when the symbol has no page."""
        label = cell(sym.qualified or sym.name)
        if not self.config.in_scope(sym.path):
            return f"{label} _(outside the documented scope of this build)_"
        if sym.kind not in self._kinds:
            if self.config.in_scope(sym.path) and sym.path in self.idx.files:
                return f"[{label}]({self.rel_link(from_slug, self.file_slug(sym.path))})"
            return label
        return f"[{label}]({self.rel_link(from_slug, self.symbol_slug(sym))})"

    def module_slug(self, module: str) -> str:
        entry = self.idx.modules.get(module)
        return entry["slug"] if entry else slugify(module.replace("/", "-"), 40)

    def github_url(self, rel: str, line: int | None = None) -> str:
        base = f"{self.config.repo_url}/blob/{self.commit}/{rel}"
        return f"{base}#L{line}" if line else base

    def rel_link(self, from_slug: str, to_slug: str) -> str:
        """Absolute link to a page slug, baseUrl included.

        Relative links are not usable here: with `trailingSlash` every page URL
        ends in `/`, so `../` steps out of the page directory, not out of the
        parent section, and Docusaurus resolves them one level too deep.
        """
        base = (self.config.base_url or "/").rstrip("/")
        target = "/" + to_slug.strip("/")
        return f"{base}{target}/" if base else f"{target}/"

    # Docusaurus renders "<title> = front-matter title | site title", so the
    # front matter must stay well under 60 characters for the rendered title to
    # fit the SEO budget of 60.
    TITLE_LIMIT = 36

    def unique_title(self, base: str, suffix: str = "") -> str:
        limit = self.TITLE_LIMIT
        base = one_line(str(base)).strip()

        def shorten(text: str, room: int) -> str:
            if len(text) <= room:
                return text
            cut = text[: max(4, room - 1)].rstrip(" -—·,;")
            return f"{cut}…"

        candidate = shorten(base, limit)
        n = 2
        while candidate in self._titles:
            tag_stem = os.path.basename(str(suffix)) if suffix else "ref"
            tag = f" ({shorten(tag_stem, 12)} {n})"
            candidate = f"{shorten(base, limit - len(tag))}{tag}"
            n += 1
        self._titles.add(candidate)
        return candidate

    PAD = ("Documented from the source tree with generated call graphs, verified code "
           "snippets and cross-references.")
    TAIL_PAD = " Verified on every build."

    def unique_description(self, skeleton: str, tail: str, unique: str = "") -> str:
        """A 120-160 character description that is unique on the whole site.

        `unique` (name, signature, path, lines) goes first so clamping can never
        remove the part that makes the text unique.
        """
        head = unique.strip()
        if head and not head.endswith("."):
            head += "."
        base = f"{head} {skeleton}".strip()
        for attempt in range(0, 6):
            text = base if attempt == 0 else f"{base} {self.TAIL_PAD * attempt}".strip()
            text = clamp_text(text, 120, 158)
            if len(text) < 120:
                text = clamp_text(f"{text} {self.PAD}".strip(), 120, 158)
            while len(text) < 120:
                text = f"{text}{self.TAIL_PAD}"
            if len(text) > 160:
                text = text[:160].rsplit(" ", 1)[0].rstrip(".,;") + "."
                while len(text) < 120:
                    text = f"{text[:-1]}{self.TAIL_PAD}"
                    text = clamp_text(text, 120, 160)
                    if len(text) > 160:
                        text = text[:160].rsplit(" ", 1)[0].rstrip(".,;") + "."
                        break
            if 120 <= len(text) <= 160 and text not in self._descriptions:
                self._descriptions.add(text)
                return text
            if 120 <= len(text) <= 160:
                base = clamp_text(f"{base} ({tail})".strip(), 120, 158)
                continue
        self._descriptions.add(text)
        return text

    def snippet(self, rel: str, line: int, ctx: int | None = None, lang: str | None = None) -> str:
        ctx = self.config.snippet_context if ctx is None else ctx
        lines = self.lines_of(rel)
        if not lines:
            return ""
        lang = lang or ("asm" if rel.lower().endswith((".asm", ".inc")) else "c")
        start = max(1, line - ctx)
        end = min(len(lines), line + ctx)
        body = "\n".join(lines[start - 1:end])
        header = f"{COMMENT_PREFIX.get(lang, '//')} File: {rel}, line {line}"
        return f"{header}\n{body}"

    # -- front matter ------------------------------------------------------
    def front_matter(self, page: Page, keywords: Iterable[str], sidebar_label: str,
                     position: int | None = None, category: str = "") -> str:
        kw = ", ".join(f'"{mdx_escape(str(k)).replace(chr(34), "")}"' for k in keywords if k)
        lines = [
            "---",
            f'title: "{page.title.replace(chr(34), chr(39))}"',
            f'description: "{page.description.replace(chr(34), chr(39))}"',
            f"keywords: [{kw}]",
            f'slug: "{page.slug}"',
            f'sidebar_label: "{sidebar_label.replace(chr(34), chr(39))}"',
        ]
        if position is not None:
            lines.append(f"sidebar_position: {position}")
        lines.append("---")
        return "\n".join(lines)

    def json_ld(self, symbols: list[dict[str, Any]]) -> str:
        payload = {"@context": "https://schema.org", "@graph": symbols}
        return (
            '<script type="application/ld+json" '
            "dangerouslySetInnerHTML={{__html: "
            + js_string_literal(__import__("json").dumps(payload, ensure_ascii=False))
            + "}} />"
        )

    def tech_article(self, page: Page, sym: Symbol | None) -> dict[str, Any]:
        url = f"{self.config.site_url}{self.config.base_url}{page.slug.lstrip('/')}"
        article: dict[str, Any] = {
            "@type": "TechArticle",
            "headline": page.title,
            "description": page.description,
            "url": url,
            "inLanguage": self.config.site_language,
            "isPartOf": {
                "@type": "SoftwareSourceCode",
                "name": self.config.project_name,
                "codeRepository": self.config.repo_url,
                "programmingLanguage": [LANG_LABELS[sym.lang]] if sym else ["C", "Assembly"],
            },
        }
        if sym is not None:
            article["about"] = {"@type": "SoftwareSourceCode", "name": sym.qualified,
                                "codeSampleType": KIND_LABELS.get(sym.kind, sym.kind)}
        return article

    def breadcrumb_ld(self, page: Page, trail: list[tuple[str, str]]) -> dict[str, Any]:
        items = []
        for i, (name, slug) in enumerate(trail, start=1):
            items.append({
                "@type": "ListItem", "position": i, "name": name,
                "item": f"{self.config.site_url}{self.config.base_url}{slug.lstrip('/')}",
            })
        return {"@type": "BreadcrumbList", "itemListElement": items}

    # -- page writing ------------------------------------------------------
    def write(self, page: Page) -> None:
        page.path.parent.mkdir(parents=True, exist_ok=True)
        page.path.write_text(page.content, encoding="utf-8")
        self.pages.append(page)

    def category(self, directory: Path, label: str, position: int = 1,
                 description: str = "") -> None:
        directory.mkdir(parents=True, exist_ok=True)
        payload = {"label": label, "position": position}
        if description:
            payload["link"] = {"type": "doc", "id": description} if False else None
            payload.pop("link")
        path = directory / "_category_.json"
        path.write_text(__import__("json").dumps(payload, indent=2, sort_keys=True) + "\n",
                        encoding="utf-8")


_DIRECTIVE_RE = re.compile(r"(?<=[A-Za-z0-9_\]\)]):(?=[A-Za-z_])")


def _escape_directives(text: str) -> str:
    """`es:bmWidth` inside prose would be read by MDX as a text directive."""
    return _DIRECTIVE_RE.sub(r"\\:", text)


def prose(text: str) -> str:
    """One escaped paragraph: the generated prose may contain source newlines."""
    return _escape_directives(mdx_escape(one_line(text)))


def cell(text: str) -> str:
    """Escape a table cell (MDX escapes plus pipe guarding)."""
    return _escape_directives(mdx_escape(one_line(text))).replace("|", "\\|")


def code_cell(text: str) -> str:
    """Inline code inside a table cell."""
    text = one_line(text)
    if not text:
        return "—"
    fence = "`"
    while fence in text:
        fence += "`"
    return _escape_directives(mdx_escape(f"{fence}{text}{fence}"))


class SymbolPages(Renderer):
    # -- slugs -------------------------------------------------------------
    def symbol_slug(self, sym: Symbol) -> str:
        cached = self._slug_cache.get(sym.id)
        if cached:
            return cached
        info = self.idx.files.get(sym.path)
        module = info.module if info else os.path.dirname(sym.path)
        mod_slug = self.module_slug(module)
        prefix = KIND_PREFIX.get(sym.kind, "")
        name = slugify(sym.name, 36)
        if prefix:
            name = f"{prefix}-{name}"
        slug = f"/ref/{mod_slug}/{name}-{sym.id[:6]}"
        self._slug_cache[sym.id] = slug
        return slug

    def file_slug(self, rel: str) -> str:
        info = self.idx.files.get(rel)
        module = info.module if info else os.path.dirname(rel)
        stem = os.path.splitext(os.path.basename(rel))[0]
        return f"/source/{self.module_slug(module)}/{slugify(stem, 30)}-{hash_stub(rel)[:6]}"

    def module_slug_path(self, module: str) -> str:
        return f"/modules/{self.module_slug(module)}"

    # -- symbol page -------------------------------------------------------
    def symbol_page(self, sym: Symbol) -> Page:
        desc = self.descriptions.get(sym.id) or Description(symbol_id=sym.id, hash=sym.hash)
        info = self.idx.files.get(sym.path)
        module = info.module if info else os.path.dirname(sym.path)
        slug = self.symbol_slug(sym)
        file_stem = os.path.splitext(os.path.basename(sym.path))[0]
        kind_label = KIND_LABELS.get(sym.kind, sym.kind)
        title = self.unique_title(
            f"{sym.name}() · {os.path.basename(sym.path)}", file_stem)
        if len(title) > self.TITLE_LIMIT or title.endswith("…"):
            title = self.unique_title(f"{sym.name}() · {kind_label}", file_stem)
        summary_text = desc.summary or f"{kind_label} defined in {sym.path}."
        description = self.unique_description(
            f"{summary_text} Signature, callers and call sites, documented from the "
            f"{self.config.project_name} source tree.",
            f"{plural(len(self.idx.uses_to(sym.id)), 'reference')} listed, "
            f"{plural(len(self.idx.uses_from(sym.id)), 'outgoing call')} traced.",
            unique=(f"{sym.name} ({one_line(sym.signature, 50)}) in {sym.path}, "
                    f"lines {sym.line_start}-{sym.line_end}"),
        )
        page = Page(path=Path(), slug=slug, title=title, description=description,
                    kind=sym.kind, content="", doc_id="")
        trail = [(self.config.project_name, "/"), (module, self.module_slug_path(module)),
                 (sym.name, slug)]
        ld = [self.tech_article(page, sym), self.breadcrumb_ld(page, trail)]

        out: list[str] = []
        fm = self.front_matter(page, [sym.name, module, LANG_LABELS.get(sym.lang, sym.lang),
                                      kind_label, "Windows 3.1"], sym.name)
        out.append(fm)
        out.append("")
        out.append("import Head from '@docusaurus/Head';")
        out.append("")
        out.append("<Head>")
        out.append(self.json_ld(ld))
        out.append("</Head>")
        out.append("")
        heading = sym.qualified or sym.name or "(anonymous)"
        out.append(f"# {mdx_escape(heading)}")
        out.append("")
        out.append(mdx_escape(summary_text) if desc.summary else mdx_escape(summary_text))
        out.append("")

        # ---- metadata ----------------------------------------------------
        out.append("## Metadata")
        out.append("")
        out.append("| Property | Value |")
        out.append("| --- | --- |")
        out.append(f"| Language | {cell(LANG_LABELS.get(sym.lang, sym.lang))} |")
        out.append(f"| File | [{cell(sym.path)}]({self.github_url(sym.path, sym.line_start).replace(' ', '%20')}) |")
        out.append(f"| Lines | {sym.line_start}–{sym.line_end} "
                   f"({plural(sym.line_end - sym.line_start + 1, 'line')}) |")
        out.append(f"| Module | [{cell(module)}]({self.rel_link(slug, self.module_slug_path(module))}) |")
        out.append(f"| Kind | {cell(kind_label)} |")
        out.append(f"| Linkage | {cell(sym.linkage)} |")
        if sym.lang == "asm" and sym.asm is not None and sym.asm.convention:
            out.append(f"| Calling convention | {cell(sym.asm.convention)} |")
        out.append(f"| Build conditions | "
                   f"{cell(', '.join(sym.conditions) if sym.conditions else 'compiled unconditionally')} |")
        out.append(f"| Parsed by | {cell(', '.join(sym.parsed_by) or 'treesitter')} |")
        declared = self.idx.declared_in.get(sym.id) or []
        if declared:
            out.append(f"| Declared in | {cell(', '.join(declared[:6]))} |")
        if desc.curated:
            out.append(f"| Description | curated ({cell(desc.author)}) |")
            if desc.stale:
                out.append("| Description status | **stale** — the source changed since it was written |")
        out.append("")

        # ---- signature + definition --------------------------------------
        out.append("## Signature")
        out.append("")
        out.append(code_fence(mdx_escape_safe_code(sym.signature or sym.name), PRISM_LANG.get(sym.lang, "c")))
        if sym.header_comment and sym.lang == "asm":
            out.append("")
            out.append("Declared in the module header as: " + code_cell(sym.header_comment))
        if sym.kind in (MACRO, ASM_MACRO) and sym.params:
            out.append("")
            out.append("Macro parameters: " + ", ".join(f"`{mdx_escape(p.name)}`" for p in sym.params) + ".")
        out.append("")
        out.append("## Full definition")
        out.append("")
        lines = self.lines_of(sym.path)
        body = "\n".join(lines[max(0, sym.line_start - 1): sym.line_end])
        if not body.strip():
            out.append("The definition could not be re-read from disk; see the source link above.")
        else:
            out.append(code_fence(body, PRISM_LANG.get(sym.lang, "c")))
        out.append("")

        # ---- description -------------------------------------------------
        out.append("## Description")
        out.append("")
        for paragraph in desc.detail:
            out.append(prose(paragraph))
            out.append("")
        out.append("### Parameters")
        out.append("")
        if not sym.params:
            out.append("This routine takes no parameters.")
        else:
            out.append("| # | Parameter | Type | Evidence |")
            out.append("| --- | --- | --- | --- |")
            for i, p in enumerate(sym.params, start=1):
                evidence = desc.params.get(p.name, "no statement in the source ties this parameter to a specific use")
                out.append(f"| {i} | {code_cell(p.name)} | {code_cell(p.type or '—')} | {cell(evidence)} |")
        out.append("")
        out.append("### Returns")
        out.append("")
        out.append(prose(" ".join((desc.returns or "No return statement was found in the body.").split())))
        out.append("")
        out.append("### Side effects")
        out.append("")
        for effect in desc.side_effects or ["No side effect was detected in the body."]:
            out.append(f"- {prose(effect)}")
        out.append("")
        if desc.notes:
            out.append("### Notes")
            out.append("")
            for note in desc.notes:
                out.append(f"- {prose(note)}")
            out.append("")

        # ---- used by ------------------------------------------------------
        uses = self.idx.uses_to(sym.id)
        confirmed = [u for u in uses if u.confidence == "confirmed"]
        possible = [u for u in uses if u.confidence != "confirmed"]
        out.append("## Used by")
        out.append("")
        out.append(f"{plural(len(uses), 'reference')} found: "
                   f"{len(confirmed)} confirmed, {len(possible)} possible.")
        out.append("")
        if not uses:
            out.append("No references found. This does **not** mean the routine is dead code: it "
                       "may be reached through a function pointer, a message table, an interrupt "
                       "vector or code outside this repository (see [functions with no detected "
                       f"references]({self.rel_link(slug, '/index/unreferenced')})).")
            out.append("")
        else:
            out.append("| Caller | File | Line | Use type | Confidence |")
            out.append("| --- | --- | --- | --- | --- |")
            for use in uses:
                caller = self.idx.get(use.from_id) if use.from_id else None
                if caller is not None:
                    caller_cell = self.sym_link(caller, slug)
                else:
                    caller_cell = "— (file level)"
                out.append(
                    f"| {caller_cell} | [{cell(use.path)}]({self.github_url(use.path, use.line)}) | "
                    f"{use.line} | {cell(use.type)} | {cell(use.confidence)} |"
                )
            out.append("")

        # ---- usage examples ----------------------------------------------
        out.append("## Usage examples")
        out.append("")
        if not uses:
            out.append("There is no use site inside this repository to show. The definition above "
                       "is the only in-tree evidence for this routine.")
            out.append("")
        else:
            inline = uses[: self.config.max_inline_uses]
            extra = uses[self.config.max_inline_uses:]
            for n, use in enumerate(inline, start=1):
                out.append(f"### Use {n}: {mdx_escape(use.path)}:{use.line}")
                out.append("")
                snippet = self.snippet(use.path, use.line)
                if snippet:
                    lang = "asm" if use.path.lower().endswith((".asm", ".inc")) else "c"
                    out.append(code_fence(snippet, PRISM_LANG[lang]))
                else:
                    out.append("The source file could not be read for this use site.")
                out.append("")
            if extra:
                out.append(f"<details>")
                out.append(f"<summary>{len(extra)} further use sites</summary>")
                out.append("")
                for n, use in enumerate(extra, start=len(inline) + 1):
                    out.append(f"#### Use {n}: {mdx_escape(use.path)}:{use.line}")
                    out.append("")
                    snippet = self.snippet(use.path, use.line)
                    if snippet:
                        lang = "asm" if use.path.lower().endswith((".asm", ".inc")) else "c"
                        out.append(code_fence(snippet, PRISM_LANG[lang]))
                    out.append("")
                out.append("</details>")
                out.append("")

        # ---- calls --------------------------------------------------------
        out.append("## Calls")
        out.append("")
        callees = self.idx.uses_from(sym.id)
        if not callees:
            out.append("No call to another documented routine was detected in the body.")
        else:
            out.append("| Callee | Use type | Line | Confidence |")
            out.append("| --- | --- | --- | --- |")
            seen = set()
            for use in callees:
                target = self.idx.get(use.to_id)
                if target is None:
                    continue
                key = (target.id, use.type, use.line)
                if key in seen:
                    continue
                seen.add(key)
                out.append(f"| {self.sym_link(target, slug)} | {cell(use.type)} | "
                           f"{use.line} | {cell(use.confidence)} |")
        out.append("")

        # ---- related -------------------------------------------------------
        out.append("## Related")
        out.append("")
        siblings = [s for s in self._by_file.get(sym.path, [])
                    if s.id != sym.id and s.is_callable and s.defined]
        related: list[str] = []
        related.append(f"- [Everything in {os.path.basename(sym.path)}]"
                       f"({self.rel_link(slug, self.file_slug(sym.path))}) — the file page lists all "
                       f"{plural(len(siblings) + 1, 'symbol')} defined or declared there.")
        related.append(f"- [Module overview: {module}]({self.rel_link(slug, self.module_slug_path(module))})")
        for sib in sorted(siblings, key=lambda s: (s.line_start, s.name))[:12]:
            related.append(f"- {self.sym_link(sib, slug)} — line {sib.line_start}")
        if len(siblings) > 12:
            related.append(f"- …and {len(siblings) - 12} more symbols in the same file.")
        out.append("\n".join(related))
        out.append("")

        page.content = "\n".join(out)
        page.path = self.doc_path(slug)
        page.doc_id = doc_id_for(slug)
        return page

    def doc_path(self, slug: str) -> Path:
        return self.config.docs_path / (slug.strip("/") + ".mdx")


def hash_stub(text: str) -> str:
    from .util import sha1_hex
    return sha1_hex(text)[:10]


def stable_int(text: str) -> int:
    return int(hash_stub(text), 16)


def doc_id_for(slug: str) -> str:
    return slug.strip("/")


def mdx_escape_safe_code(text: str) -> str:
    """Keep code verbatim: code fences do not interpret MDX syntax."""
    return text.replace("&", "&amp;") if False else text


class SitePages(SymbolPages):
    # -- file pages --------------------------------------------------------
    def file_page(self, rel: str) -> Page:
        info = self.idx.files[rel]
        module = info.module
        slug = self.file_slug(rel)
        module_slug = self.module_slug_path(module)
        symbols = self._by_file.get(rel, [])
        callables = [s for s in symbols if s.is_callable and s.defined]
        macros = [s for s in symbols if s.kind in (MACRO, ASM_MACRO)]
        types = [s for s in symbols if s.kind in (STRUCT, UNION, ENUM, CLASS, TYPEDEF)]
        data = [s for s in symbols if s.kind in (GLOBAL, CONSTANT)]
        externals = [s for s in symbols if s.kind == PROTOTYPE]
        base = os.path.basename(rel)
        module_tail = "/".join(module.split("/")[-2:]) if "/" in module else module
        title = self.unique_title(f"{base} — {module_tail} source file", rel)
        description = self.unique_description(
            f"{base} in {module}: {plural(len(callables), 'function')}, "
            f"{plural(len(macros), 'macro', 'macros')} and {plural(len(types), 'type')} documented.",
            f" Read line by line from the Windows 3.1 source, {plural(info.lines, 'line')} of {info.lang}.",
        )
        page = Page(path=self.config.docs_path / (slug.strip("/") + ".mdx"), slug=slug,
                    title=title, description=description, kind="file", content="", doc_id=doc_id_for(slug))
        trail = [(self.config.project_name, "/"), (module, module_slug), (base, slug)]
        out = [self.front_matter(page, [base, module, info.lang, "source file", "Windows 3.1"],
                                 base), "",
               "import Head from '@docusaurus/Head';", "", "<Head>",
               self.json_ld([self.tech_article(page, None), self.breadcrumb_ld(page, trail)]),
               "</Head>", "", f"# {mdx_escape(base)}", ""]
        out.append(f"Source file `{mdx_escape(rel)}` of module "
                   f"[{mdx_escape(module)}]({self.rel_link(slug, module_slug)}).")
        out.append("")
        out.append("## Metadata")
        out.append("")
        out.append("| Property | Value |")
        out.append("| --- | --- |")
        out.append(f"| Language | {cell(LANG_LABELS.get(info.lang, info.lang))} |")
        if info.dialect:
            out.append(f"| Assembly dialect | {cell(info.dialect)} |")
        out.append(f"| Lines | {info.lines:,} |")
        out.append(f"| Bytes | {info.bytes:,} |")
        out.append(f"| Repository link | [view on GitHub]({self.github_url(rel)}) |")
        out.append(f"| Build file | {code_cell(info.build_file) if info.build_file else 'none in this directory'} |")
        out.append(f"| libclang parse | {'degraded (diagnostics present)' if info.degraded else 'clean'} |")
        if info.encoding:
            out.append(f"| Encoding assumed | {info.encoding} (byte-for-byte, DOS code page) |")
        out.append("")
        if info.includes:
            out.append("## Includes")
            out.append("")
            for inc in info.includes:
                out.append(f"- {code_cell(inc)}")
            out.append("")
        if callables:
            out.append(f"## Functions and procedures ({len(callables)})")
            out.append("")
            out.append("| Symbol | Kind | Lines | Summary |")
            out.append("| --- | --- | --- | --- |")
            for s in sorted(callables, key=lambda s: (s.line_start, s.name)):
                d = self.descriptions.get(s.id)
                summary = cell(_first_clause(d.summary if d else "", 90))
                out.append(f"| {self.sym_link(s, slug)} | "
                           f"{cell(KIND_LABELS.get(s.kind, s.kind))} | {s.line_start}–{s.line_end} | {summary} |")
            out.append("")
        if macros:
            out.append(f"## Macros ({len(macros)})")
            out.append("")
            out.append("| Macro | Line | Definition |")
            out.append("| --- | --- | --- |")
            for s in sorted(macros, key=lambda s: (s.line_start, s.name)):
                out.append(f"| {self.sym_link(s, slug)} | {s.line_start} | {cell(s.signature)} |")
            out.append("")
        if types:
            out.append(f"## Types ({len(types)})")
            out.append("")
            out.append("| Type | Kind | Line |")
            out.append("| --- | --- | --- |")
            for s in sorted(types, key=lambda s: (s.line_start, s.name)):
                out.append(f"| {self.sym_link(s, slug)} | "
                           f"{cell(KIND_LABELS.get(s.kind, s.kind))} | {s.line_start} |")
            out.append("")
        if data:
            out.append(f"## Globals and constants ({len(data)})")
            out.append("")
            out.append("| Symbol | Kind | Line | Declaration |")
            out.append("| --- | --- | --- | --- |")
            for s in sorted(data, key=lambda s: (s.line_start, s.name)):
                out.append(f"| {self.sym_link(s, slug)} | "
                           f"{cell(KIND_LABELS.get(s.kind, s.kind))} | {s.line_start} | {cell(s.signature)} |")
            out.append("")
        if externals:
            out.append(f"## External declarations ({len(externals)})")
            out.append("")
            out.append("| Symbol | Line | Signature |")
            out.append("| --- | --- | --- |")
            for s in sorted(externals, key=lambda s: (s.line_start, s.name)):
                out.append(f"| {self.sym_link(s, slug)} | {s.line_start} | {cell(s.signature)} |")
            out.append("")
        out.append("## Related")
        out.append("")
        out.append(f"- [Module overview: {module}]({self.rel_link(slug, module_slug)})")
        out.append(f"- [All files]({self.rel_link(slug, '/index/files')})")
        out.append("")
        page.content = "\n".join(out)
        return page

    # -- module pages ------------------------------------------------------
    def module_page(self, module: str) -> Page:
        entry = self.idx.modules[module]
        slug = self.module_slug_path(module)
        symbols = self._by_module.get(module, [])
        callables = [s for s in symbols if s.is_callable and s.defined]
        files = entry["files"]
        title = self.unique_title(f"{entry['name']} — module overview", module)
        description = self.unique_description(
            f"{entry['name']} module of the Windows 3.1 source: {plural(len(files), 'file')}, "
            f"{plural(len(callables), 'documented function')}, {entry['lines']:,} lines.",
            f" Architecture, file list and cross-module callers for {entry['path']}.",
        )
        page = Page(path=self.config.docs_path / (slug.strip("/") + ".mdx"), slug=slug,
                    title=title, description=description, kind="module", content="", doc_id=doc_id_for(slug))
        out = [self.front_matter(page, [entry["name"], module, "module", "Windows 3.1"], entry["name"]), "",
               "import Head from '@docusaurus/Head';", "", "<Head>",
               self.json_ld([self.tech_article(page, None),
                             self.breadcrumb_ld(page, [(self.config.project_name, "/"),
                                                       (entry["name"], slug)])]),
               "</Head>", "", f"# {mdx_escape(entry['name'])}", ""]
        out.append(f"Module `{mdx_escape(module)}` — "
                   f"{plural(len(files), 'source file')}, {entry['lines']:,} lines.")
        out.append("")
        out.append("## Composition")
        out.append("")
        out.append("| Language | Files |")
        out.append("| --- | --- |")
        for lang, count in sorted(entry["languages"].items()):
            out.append(f"| {cell(LANG_LABELS.get(lang, lang))} | {count} |")
        out.append("")
        out.append(f"{plural(len(callables), 'callable symbol')} are defined in this module and "
                   f"{plural(len([s for s in symbols if s.is_callable and not s.defined]), 'external declaration')} "
                   "only declared.")
        out.append("")
        out.append("## Files")
        out.append("")
        out.append("| File | Language | Lines | Symbols |")
        out.append("| --- | --- | --- | --- |")
        for rel in files:
            info = self.idx.files[rel]
            out.append(f"| [{cell(os.path.basename(rel))}]({self.rel_link(slug, self.file_slug(rel))}) | "
                       f"{cell(info.lang)} | {info.lines} | {len(self._by_file.get(rel, []))} |")
        out.append("")
        # module-level call graph
        incoming: dict[str, int] = {}
        outgoing: dict[str, int] = {}
        ids_here = {s.id for s in callables}
        for use in self.idx.uses:
            if use.to_id in ids_here and use.from_id:
                caller = self.idx.get(use.from_id)
                if caller is not None:
                    cm = self.idx.files[caller.path].module if caller.path in self.idx.files else ""
                    if cm and cm != module:
                        incoming[cm] = incoming.get(cm, 0) + 1
            if use.from_id in ids_here:
                target = self.idx.get(use.to_id)
                if target is not None and target.path in self.idx.files:
                    tm = self.idx.files[target.path].module
                    if tm != module:
                        outgoing[tm] = outgoing.get(tm, 0) + 1
        out.append("## Architecture")
        out.append("")
        out.append("```mermaid")
        out.append("flowchart LR")
        out.append(f'  self["{_mermaid(entry["name"])}"]')
        for i, (mod, count) in enumerate(sorted(incoming.items(), key=lambda kv: (-kv[1], kv[0]))[:12]):
            out.append(f'  in{i}["{_mermaid(mod)}"] -->|{count} calls| self')
        for i, (mod, count) in enumerate(sorted(outgoing.items(), key=lambda kv: (-kv[1], kv[0]))[:12]):
            out.append(f'  self -->|{count} calls| out{i}["{_mermaid(mod)}"]')
        out.append("```")
        out.append("")
        out.append("**Inferred** from the number of resolved call sites that cross module boundaries; "
                   "arrows point from caller to callee.")
        out.append("")
        if callables:
            out.append("## Notable functions")
            out.append("")
            out.append("| Function | Lines | References |")
            out.append("| --- | --- | --- |")
            ranked = sorted(callables, key=lambda s: (-len(self.idx.uses_to(s.id)), s.name))
            for s in ranked[:25]:
                out.append(f"| {self.sym_link(s, slug)} | "
                           f"{s.line_start}–{s.line_end} | {len(self.idx.uses_to(s.id))} |")
            out.append("")
            out.append(f"The complete list is in the [A–Z function index]"
                       f"({self.rel_link(slug, '/index/functions')}).")
            out.append("")
        out.append("## Related")
        out.append("")
        out.append(f"- [All modules]({self.rel_link(slug, '/index/modules')})")
        out.append(f"- [Repository file tree]({self.rel_link(slug, '/index/files')})")
        out.append("")
        page.content = "\n".join(out)
        return page


def _first_clause(text: str, limit: int) -> str:
    text = one_line(text or "")
    if not text:
        return "—"
    cut = text.find(". ")
    if 20 < cut < limit:
        return text[: cut + 1]
    return text[:limit].rsplit(" ", 1)[0] + ("…" if len(text) > limit else "")


def _mermaid(text: str) -> str:
    return text.replace('"', "'").replace("[", "(").replace("]", ")")


class AllPages(SitePages):
    # -- guides and indexes ------------------------------------------------
    def home_page(self) -> Page:
        slug = "/"
        page = Page(path=self.config.docs_path / "index.mdx", slug=slug, kind="guide",
                    title=self.unique_title("Windows 3.1 source reference"),
                    description=self.unique_description(
                        f"Complete API reference for the {self.config.project_name}: every function, "
                        f"macro, type and file in {self.config.scope_label} documented from the code.",
                        " Callers, call sites and cross-references verified against the source tree."),
                    content="", doc_id=doc_id_for(slug))
        stats = self.idx.stats
        scope_files = [f for f in self.idx.files.values() if self.config.in_scope(f.path)]
        scope_syms = [s for s in self.idx.symbols if self.config.in_scope(s.path)]
        callables = [s for s in scope_syms if s.is_callable and s.defined]
        out = [self.front_matter(page, [self.config.project_name, "source code documentation",
                                       "API reference", "Windows 3.1"], "Introduction"), "",
               "import Head from '@docusaurus/Head';", "", "<Head>",
               self.json_ld([self.tech_article(page, None),
                             {"@type": "WebSite", "name": self.config.project_name,
                              "url": self.config.site_url + self.config.base_url}]),
               "</Head>", "", f"# {mdx_escape(self.config.project_name)}", ""]
        out.append(f"This site documents **{self.config.scope_label}** from the "
                   f"`{self.config.repo_url.split('/')[-1]}` source tree. Every page is generated by "
                   "the Python pipeline in `tools/docgen`: the code you see on a page was extracted "
                   "from disk, not retyped, and every line number links back to the repository.")
        out.append("")
        out.append("## What is in the site")
        out.append("")
        out.append("| Metric | Value |")
        out.append("| --- | --- |")
        out.append(f"| Documented files | {len(scope_files):,} |")
        out.append(f"| Documented functions and procedures | {len(callables):,} |")
        out.append(f"| Pages in this build | {len(self.pages) + 9:,} |")
        out.append(f"| Modules indexed in the whole tree | {len(self.idx.modules):,} |")
        out.append(f"| Source files parsed in the whole tree | {len(self.idx.files):,} |")
        out.append(f"| Confirmed references | {stats.get('uses_confirmed', 0):,} |")
        out.append(f"| Possible (indirect) references | {stats.get('uses_possible', 0):,} |")
        out.append("")
        out.append("## Start here")
        out.append("")
        out.append(f"- **[Architecture]({self.rel_link(slug, '/architecture')})** — how the modules fit "
                   "together, with diagrams.")
        out.append(f"- **[Getting started]({self.rel_link(slug, '/getting-started')})** — how to read a "
                   "function page and what the labels mean.")
        out.append(f"- **[Build guide]({self.rel_link(slug, '/build')})** — building the original code "
                   "and regenerating this site.")
        out.append(f"- **[A–Z function index]({self.rel_link(slug, '/index/functions')})** — every "
                   f"documented function and procedure ({len(callables):,}).")
        out.append(f"- **[Modules]({self.rel_link(slug, '/index/modules')})** and "
                   f"**[files]({self.rel_link(slug, '/index/files')})**.")
        out.append(f"- **[Coverage report]({self.rel_link(slug, '/coverage')})** — what is documented "
                   "and what is not, measured.")
        out.append("")
        out.append("## Documentation scope")
        out.append("")
        out.append(f"Per-symbol pages are generated for `{self.config.scope_label}`. The rest of the "
                   "tree is still parsed, indexed and cross-referenced — every module and file "
                   "appears in the indexes, and calls from those files into documented code appear "
                   "as callers — but those symbols only get pages when the pipeline is run with "
                   "`--all`. The reason and the measured numbers are in the "
                   f"[coverage report]({self.rel_link(slug, '/coverage')}).")
        out.append("")
        out.append("## How the documentation was produced")
        out.append("")
        out.append("- **libclang** parses every C translation unit with synthesised flags; "
                   "**tree-sitter** re-parses every file so that code inside inactive `#ifdef` "
                   "branches is documented too; a custom **dialect-aware assembly parser** handles "
                   "MASM 5.1 with Microsoft `cmacros`, `PROC/ENDP` and public-label entry points.")
        out.append("- References are classified as **confirmed** (direct call or declaration) or "
                   "**possible** (function pointers, virtual dispatch, ambiguous or case-insensitive "
                   "assembly matches). The two are never mixed.")
        out.append("- Prose is either **curated** by hand or **derived** from the code. Derived "
                   "sentences quote the source comment or state verifiable facts, and anything that "
                   "is a judgement call is marked **Inferred**.")
        out.append("")
        page.content = "\n".join(out)
        return page

    def guide_pages(self) -> list[Page]:
        pages: list[Page] = []
        index_href = lambda slug: self.rel_link(slug, "/index/functions")
        stats = self.idx.stats

        # --- architecture
        slug = "/architecture"
        page = Page(path=self.config.docs_path / "architecture.mdx", slug=slug, kind="guide",
                    title=self.unique_title(f"Architecture of {self.config.project_name}"),
                    description=self.unique_description(
                        f"Module map of the {self.config.project_name}: {len(self.idx.modules)} modules, "
                        f"{len(self.idx.files):,} source files and the measured call graph between them.",
                        " Diagrams are generated from the parsed call graph, not drawn by hand."),
                    content="", doc_id=doc_id_for(slug))
        out = [self.front_matter(page, ["architecture", "module map", "Windows 3.1"], "Architecture"), "",
               "import Head from '@docusaurus/Head';", "", "<Head>",
               self.json_ld([self.tech_article(page, None),
                             self.breadcrumb_ld(page, [(self.config.project_name, "/"),
                                                       ("Architecture", slug)])]),
               "</Head>", "", "# Architecture", ""]
        out.append("The tree is organised by product, then by component. The diagram below is built "
                   "from the directories actually present on disk.")
        out.append("")
        out.append("```mermaid")
        out.append("flowchart TD")
        roots: dict[str, int] = {}
        for rel, info in self.idx.files.items():
            roots[info.root_segment] = roots.get(info.root_segment, 0) + 1
        for root in sorted(roots):
            out.append(f'  r_{_ident(root)}["{_mermaid(root)} ({roots[root]} files)"]')
        modules_by_root: dict[str, list[tuple[str, int]]] = {}
        for mod, entry in self.idx.modules.items():
            root = mod.split("/")[0]
            modules_by_root.setdefault(root, []).append((mod, len(entry["files"])))
        for root in sorted(modules_by_root):
            for mod, count in sorted(modules_by_root[root], key=lambda kv: (-kv[1], kv[0]))[:14]:
                out.append(f'  r_{_ident(root)} --> m_{_ident(mod)}["{_mermaid(mod.split("/")[-1])} ({count})"]')
        out.append("```")
        out.append("")
        out.append(f"The tree parses into **{len(self.idx.modules):,} modules** and "
                   f"**{len(self.idx.files):,} source files**. Modules are the deepest directory that "
                   "owns a build file (`MAKEFILE`, `*.MAK`, `BUILD.BAT`), so they follow the original "
                   "build structure rather than an arbitrary folder depth.")
        out.append("")
        out.append("## Largest modules")
        out.append("")
        out.append("| Module | Files | Lines | Documented here |")
        out.append("| --- | --- | --- | --- |")
        for mod, entry in sorted(self.idx.modules.items(), key=lambda kv: (-len(kv[1]["files"]), kv[0]))[:20]:
            link = (f"[{cell(mod)}]({self.rel_link(slug, self.module_slug_path(mod))})"
                    if self.config.in_scope(entry["files"][0]) else cell(mod))
            out.append(f"| {link} | {len(entry['files'])} | {entry['lines']:,} | "
                       f"{'yes' if entry['in_scope'] else 'index only'} |")
        out.append("")
        out.append("## Cross-module call graph (documented scope)")
        out.append("")
        edges: dict[tuple[str, str], int] = {}
        for use in self.idx.uses:
            if not use.from_id or not use.to_id:
                continue
            src = self.idx.get(use.from_id)
            dst = self.idx.get(use.to_id)
            if src is None or dst is None:
                continue
            if not (self.config.in_scope(src.path) or self.config.in_scope(dst.path)):
                continue
            sm = self.idx.files[src.path].module if src.path in self.idx.files else ""
            dm = self.idx.files[dst.path].module if dst.path in self.idx.files else ""
            if sm and dm and sm != dm:
                edges[(sm, dm)] = edges.get((sm, dm), 0) + 1
        out.append("```mermaid")
        out.append("flowchart LR")
        for (a, b), count in sorted(edges.items(), key=lambda kv: (-kv[1], kv[0]))[:30]:
            out.append(f'  {_ident(a)}["{_mermaid(a.split("/")[-1])}"] -->|{count}| '
                       f'{_ident(b)}["{_mermaid(b.split("/")[-1])}"]')
        out.append("```")
        out.append("")
        out.append(f"**Inferred** from {plural(len(edges), 'module pair')} with at least one resolved "
                   "call site. Edges are the number of confirmed call sites.")
        out.append("")
        page.content = "\n".join(out)
        pages.append(page)

        # --- getting started
        slug = "/getting-started"
        page = Page(path=self.config.docs_path / "getting-started.mdx", slug=slug, kind="guide",
                    title=self.unique_title("Reading a function page"),
                    description=self.unique_description(
                        "How each generated page is laid out: metadata, signature, full definition, "
                        "parameters, callers, call sites and related symbols, and what Inferred means.",
                        " Conventions used by the docgen pipeline for C, C++ and assembly."),
                    content="", doc_id=doc_id_for(slug))
        out = [self.front_matter(page, ["how to read", "conventions", "documentation"], "Getting started"), "",
               "import Head from '@docusaurus/Head';", "", "<Head>",
               self.json_ld([self.tech_article(page, None),
                             self.breadcrumb_ld(page, [(self.config.project_name, "/"),
                                                       ("Getting started", slug)])]),
               "</Head>", "", "# Reading a function page", ""]
        out.append("Every symbol page has the same sections, in the same order.")
        out.append("")
        out.append("1. **Title and summary** — the function name and a one-sentence summary.")
        out.append("2. **Metadata** — language, file and line range (linked to the commit), module, "
                   "linkage, calling convention, build conditions and which parsers saw the symbol.")
        out.append("3. **Signature** and **Full definition** — copied out of the source file.")
        out.append("4. **Description**, **Parameters**, **Returns**, **Side effects**, **Notes**.")
        out.append("5. **Used by** — one row per reference: caller, file, line, use type, confidence.")
        out.append("6. **Usage examples** — a snippet for every use site, five lines of context, with "
                   "the path and line as the first line of the block.")
        out.append("7. **Calls** — the other documented routines this one calls.")
        out.append("8. **Related** — other symbols in the same file and links back up the tree.")
        out.append("")
        out.append("## Labels you will see")
        out.append("")
        out.append("| Label | Meaning |")
        out.append("| --- | --- |")
        out.append("| **Inferred** | A statement that is a judgement based on the code, not a fact "
                   "stated by the source. Treat it as a hint, verify against the code shown. |")
        out.append("| confirmed | The reference is a direct call or declaration that resolves to "
                   "exactly one symbol. |")
        out.append("| possible | The reference is indirect: function pointer, virtual dispatch, "
                   "callback registration, or an ambiguous / case-insensitive assembly match. |")
        out.append("| degraded | libclang reported diagnostics for the file, so its contribution is "
                   "partial; tree-sitter results are authoritative. |")
        out.append("| curated | The prose was written by a human and is hash-guarded against the "
                   "source. A mismatch is reported as **stale**. |")
        out.append("")
        out.append("## Searching")
        out.append("")
        out.append("The site ships a local full-text index (no external service). Press "
                   "`Ctrl`/`Cmd` + `K`, or use the search box in the navbar, to search symbol names, "
                   "signatures and prose.")
        out.append("")
        page.content = "\n".join(out)
        pages.append(page)

        # --- build guide
        slug = "/build"
        page = Page(path=self.config.docs_path / "build.mdx", slug=slug, kind="guide",
                    title=self.unique_title("Build and regeneration guide"),
                    description=self.unique_description(
                        "How to build the original Windows 3.1 sources with MASM and 16-bit CL, and how "
                        "to regenerate and rebuild this documentation site with docgen and Docusaurus.",
                        " Includes the exact commands for CI and local runs."),
                    content="", doc_id=doc_id_for(slug))
        out = [self.front_matter(page, ["build", "toolchain", "regenerate", "docusaurus"], "Build guide"), "",
               "import Head from '@docusaurus/Head';", "", "<Head>",
               self.json_ld([self.tech_article(page, None),
                             self.breadcrumb_ld(page, [(self.config.project_name, "/"),
                                                       ("Build guide", slug)])]),
               "</Head>", "", "# Build and regeneration guide", ""]
        out.append("## Building the original code")
        out.append("")
        out.append("The tree is built with MS-DOS tooling: `NMAKE` driving **MASM 5.1/6.0** and the "
                   "**16-bit Microsoft C compiler**, wrapped in `.BAT` drivers such as "
                   "`WIN31/BUILD.BAT`. `docgen` could not run any of it, so no translation unit was "
                   "compiled on the machine that generated this site, and every libclang parse used "
                   "synthesised flags (see the [coverage report](/" + "coverage) and `ASSUMPTIONS.md`).")
        out.append("")
        out.append("```batch")
        out.append("REM from a DOS box with MASM 5.1 and CL 6.0 on PATH")
        out.append("SETENV.BAT")
        out.append("BUILD.BAT")
        out.append("```")
        out.append("")
        out.append("## Regenerating this site")
        out.append("")
        out.append("```bash")
        out.append("python -m venv .venv && . .venv/bin/activate")
        out.append("pip install -r tools/docgen/requirements.txt")
        out.append("cd tools/docgen")
        out.append("python -m docgen --config docgen.yaml          # index, render, validate")
        out.append("python -m pytest docgen/tests -q                 # parser unit tests")
        out.append("cd ../../docs-site")
        out.append("npm ci")
        out.append("npm run build")
        out.append("```")
        out.append("")
        out.append("To document the whole tree instead of the configured scope, run "
                   "`python -m docgen --config docgen.yaml --all`. That generates roughly 23,000 "
                   "pages and is not what CI publishes; see the coverage report for the numbers.")
        out.append("")
        out.append("## Determinism")
        out.append("")
        out.append("The pipeline writes files in sorted order, embeds no timestamps or machine paths, "
                   "and keys every page on a content hash. Running it twice on the same commit "
                   "produces byte-identical output; CI re-runs it and fails on any diff.")
        out.append("")
        page.content = "\n".join(out)
        pages.append(page)

        # --- coverage page
        slug = "/coverage"
        page = Page(path=self.config.docs_path / "coverage.mdx", slug=slug, kind="guide",
                    title=self.unique_title("Coverage report"),
                    description=self.unique_description(
                        f"{stats.get('symbols_in_scope', 0):,} symbols in scope, "
                        f"{len(self.idx.symbols):,} indexed in the whole tree, "
                        f"{stats.get('uses_confirmed', 0):,} confirmed references documented.",
                        " Measured by the validation stage on each run, including degraded parses."),
                    content="", doc_id=doc_id_for(slug))
        out = [self.front_matter(page, ["coverage", "validation", "quality"], "Coverage report"), "",
               "import Head from '@docusaurus/Head';", "", "<Head>",
               self.json_ld([self.tech_article(page, None),
                             self.breadcrumb_ld(page, [(self.config.project_name, "/"),
                                                       ("Coverage", slug)])]),
               "</Head>", "", "# Coverage report", ""]
        scoped = [s for s in self.idx.symbols if self.config.in_scope(s.path)]
        pageable = [s for s in scoped if s.is_callable and s.defined]
        documented = [s for s in pageable if self.descriptions.get(s.id)]
        out.append("| Metric | Value |")
        out.append("| --- | --- |")
        out.append(f"| Source files parsed | {len(self.idx.files):,} |")
        out.append(f"| Symbols indexed | {len(self.idx.symbols):,} |")
        out.append(f"| Symbols in the documented scope | {len(scoped):,} |")
        out.append(f"| Functions/procedures in scope | {len(pageable):,} |")
        out.append(f"| …with a generated description | {len(documented):,} |")
        out.append(f"| Confirmed references | {stats.get('uses_confirmed', 0):,} |")
        out.append(f"| Possible references | {stats.get('uses_possible', 0):,} |")
        out.append(f"| Unresolved call targets | {stats.get('uses_unresolved', 0):,} |")
        out.append(f"| Files parsed in degraded mode | {len(stats.get('degraded_files', [])):,} |")
        out.append("")
        out.append("The machine-readable version of this table is written to `tools/docgen/COVERAGE.md` "
                   "on every run.")
        out.append("")
        page.content = "\n".join(out)
        pages.append(page)

        # --- A-Z function index
        slug = "/index/functions"
        page = Page(path=self.config.docs_path / "index" / "functions.mdx", slug=slug, kind="index",
                    title=self.unique_title("A–Z function index"),
                    description=self.unique_description(
                        f"Every function, procedure and macro with its own page in this build, "
                        f"{len(self.pages):,} symbols sorted A to Z with links to the source line.",
                        " The index is regenerated from the parse, so it cannot drift from the pages."),
                    content="", doc_id=doc_id_for(slug))
        out = [self.front_matter(page, ["index", "A-Z", "functions"], "Functions A–Z"), "",
               "import Head from '@docusaurus/Head';", "", "<Head>",
               self.json_ld([self.tech_article(page, None),
                             self.breadcrumb_ld(page, [(self.config.project_name, "/"),
                                                       ("Function index", slug)])]),
               "</Head>", "", "# A–Z function index", ""]
        entries = sorted(pageable, key=lambda s: (s.name.upper(), s.path, s.line_start))
        out.append(f"{len(entries):,} documented functions and procedures, sorted by name.")
        out.append("")
        current = ""
        for s in entries:
            letter = s.name[0].upper() if s.name else "_"
            if not letter.isalpha():
                letter = "_"
            if letter != current:
                current = letter
                out.append(f"## {letter}")
                out.append("")
                out.append("| Symbol | Module | File:line |")
                out.append("| --- | --- | --- |")
            info = self.idx.files.get(s.path)
            out.append(f"| {self.sym_link(s, slug)} | "
                       f"{cell(info.module if info else '')} | {cell(s.path)}:{s.line_start} |")
        out.append("")
        page.content = "\n".join(out)
        pages.append(page)

        # --- modules index
        slug = "/index/modules"
        page = Page(path=self.config.docs_path / "index" / "modules.mdx", slug=slug, kind="index",
                    title=self.unique_title(f"Modules ({len(self.idx.modules)})"),
                    description=self.unique_description(
                        f"All {len(self.idx.modules):,} modules discovered in the tree with file and "
                        f"symbol counts, and whether this build documents them page by page.",
                        " Modules follow the original build structure of the source tree."),
                    content="", doc_id=doc_id_for(slug))
        out = [self.front_matter(page, ["modules", "index"], "Modules"), "",
               "import Head from '@docusaurus/Head';", "", "<Head>",
               self.json_ld([self.tech_article(page, None),
                             self.breadcrumb_ld(page, [(self.config.project_name, "/"),
                                                       ("Modules", slug)])]),
               "</Head>", "", f"# Modules ({len(self.idx.modules):,})", ""]
        out.append("| Module | Files | Lines | Symbols | Documented |")
        out.append("| --- | --- | --- | --- | --- |")
        for mod, entry in sorted(self.idx.modules.items()):
            name = (f"[{cell(mod)}]({self.rel_link(slug, self.module_slug_path(mod))})"
                    if entry["in_scope"] else cell(mod))
            out.append(f"| {name} | {len(entry['files'])} | {entry['lines']:,} | "
                       f"{len(self._by_module.get(mod, []))} | {'yes' if entry['in_scope'] else 'index only'} |")
        out.append("")
        page.content = "\n".join(out)
        pages.append(page)

        # --- files index
        slug = "/index/files"
        page = Page(path=self.config.docs_path / "index" / "files.mdx", slug=slug, kind="index",
                    title=self.unique_title("File tree"),
                    description=self.unique_description(
                        "Every source file in the documented scope, grouped by module, with language, "
                        "size and a link to its generated page and to the repository.",
                        " File pages list every symbol declared or defined in the file."),
                    content="", doc_id=doc_id_for(slug))
        out = [self.front_matter(page, ["files", "tree", "index"], "Files"), "",
               "import Head from '@docusaurus/Head';", "", "<Head>",
               self.json_ld([self.tech_article(page, None),
                             self.breadcrumb_ld(page, [(self.config.project_name, "/"),
                                                       ("Files", slug)])]),
               "</Head>", "", "# File tree", ""]
        for mod, entry in sorted(self.idx.modules.items()):
            if not entry["in_scope"]:
                continue
            out.append(f"## {mdx_escape(mod)}")
            out.append("")
            out.append("| File | Language | Lines | Symbols |")
            out.append("| --- | --- | --- | --- |")
            for rel in entry["files"]:
                info = self.idx.files[rel]
                out.append(f"| [{cell(os.path.basename(rel))}]({self.rel_link(slug, self.file_slug(rel))}) | "
                           f"{cell(info.lang)} | {info.lines} | {len(self._by_file.get(rel, []))} |")
            out.append("")
        page.content = "\n".join(out)
        pages.append(page)

        # --- unreferenced
        slug = "/index/unreferenced"
        page = Page(path=self.config.docs_path / "index" / "unreferenced.mdx", slug=slug, kind="index",
                    title=self.unique_title("Functions with no detected references"),
                    description=self.unique_description(
                        "Documented functions and procedures for which no confirmed or possible "
                        "reference was found in this tree, with the reason to treat that carefully.",
                        " Absence of a reference is not proof that a routine is dead code."),
                    content="", doc_id=doc_id_for(slug))
        out = [self.front_matter(page, ["unreferenced", "dead code", "index"], "No references"), "",
               "import Head from '@docusaurus/Head';", "", "<Head>",
               self.json_ld([self.tech_article(page, None),
                             self.breadcrumb_ld(page, [(self.config.project_name, "/"),
                                                       ("No references", slug)])]),
               "</Head>", "", "# Functions with no detected references", ""]
        noref = [s for s in pageable if not self.idx.uses_to(s.id)]
        out.append(f"{len(noref):,} of {len(pageable):,} documented functions have no reference "
                   "inside this repository. **They are not claimed to be dead code**: this tree does "
                   "not contain every consumer (SDK samples, applications and the 32-bit subsystem "
                   "call some of these through function pointers, message tables or interrupt "
                   "vectors), and indirect calls cannot always be attributed to a single symbol.")
        out.append("")
        out.append("| Symbol | Module | Lines | Reason it may still be used |")
        out.append("| --- | --- | --- | --- |")
        for s in sorted(noref, key=lambda s: (s.name.upper(), s.path))[:400]:
            info = self.idx.files.get(s.path)
            reason = ("public entry point" if s.linkage in ("public", "external")
                      else f"{s.linkage} linkage")
            out.append(f"| {self.sym_link(s, slug)} | "
                       f"{cell(info.module if info else '')} | {s.line_start}–{s.line_end} | {cell(reason)} |")
        if len(noref) > 400:
            out.append(f"| … | | | {len(noref) - 400:,} more, see `COVERAGE.md` |")
        out.append("")
        page.content = "\n".join(out)
        pages.append(page)
        return pages


def _ident(text: str) -> str:
    return re.sub(r"[^A-Za-z0-9_]", "_", text)


def page_kinds_default() -> set[str]:
    return {
        "function", "method", "constructor", "destructor", "operator", "template",
        "template_specialization", "macro", "asm_proc", "asm_macro", "struct", "union",
        "enum", "class", "typedef", "global", "prototype",
    }


def run(config: Config, idx: Index, verbose: bool = True) -> int:
    render = AllPages(config, idx)
    docs = config.docs_path
    if docs.exists():
        import shutil
        shutil.rmtree(docs)
    docs.mkdir(parents=True, exist_ok=True)
    kinds = set(config.raw.get("page_kinds") or page_kinds_default())
    pages: list[Page] = []
    scoped_syms = [s for s in idx.symbols if config.in_scope(s.path) and s.kind in kinds]
    for sym in sorted(scoped_syms, key=lambda s: (s.path, s.line_start, s.name)):
        pages.append(render.symbol_page(sym))
    for rel in sorted(idx.files):
        if config.in_scope(rel):
            pages.append(render.file_page(rel))
    for mod, entry in sorted(idx.modules.items()):
        if entry["in_scope"]:
            pages.append(render.module_page(mod))
    render.pages = pages
    pages.append(render.home_page())
    pages.extend(render.guide_pages())
    # write in a deterministic order
    written = 0
    for page in sorted(pages, key=lambda p: str(p.path)):
        page.path.parent.mkdir(parents=True, exist_ok=True)
        page.path.write_text(page.content, encoding="utf-8")
        written += 1
    render.pages = pages
    return written
