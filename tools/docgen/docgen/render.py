"""Phase 5 primitives - MDX rendering.

Code shown on a page is always read back from disk through ``snippet``; nothing
is retyped.  Prose is escaped so that ``<``, ``>``, ``{`` and ``}`` can never
break the MDX compiler.
"""

from __future__ import annotations

import json
import re

from .util import (
    code_block,
    escape_mdx,
    escape_table,
    first_sentence,
    line_range,
    read_lines,
    truncate,
)

LANG_LABEL = {
    "c": "C",
    "cpp": "C++",
    "header": "C header",
    "asm": "x86 assembly",
}

FENCE_LANG = {
    "c": "c",
    "cpp": "cpp",
    "header": "c",
    "asm": "nasm",
}

COMMENT_PREFIX = {
    "c": "//",
    "cpp": "//",
    "header": "//",
    "asm": ";",
}


def front_matter(meta: dict) -> str:
    lines = ["---"]
    for key, value in meta.items():
        if value is None:
            continue
        if isinstance(value, (list, tuple)):
            lines.append("%s:" % key)
            for item in value:
                lines.append("  - \"%s\"" % str(item).replace('"', "'"))
        elif isinstance(value, bool):
            lines.append("%s: %s" % (key, "true" if value else "false"))
        elif isinstance(value, (int, float)):
            lines.append("%s: %s" % (key, value))
        else:
            text = str(value).replace('"', "'")
            lines.append('%s: "%s"' % (key, text))
    lines.append("---")
    return "\n".join(lines) + "\n"


def jsonld(head_items: list[dict]) -> str:
    """Structured data injected through <Head>.

    The JSON is passed as a JS string literal and set with
    ``dangerouslySetInnerHTML``: writing raw JSON between the tags would make MDX
    treat the braces as a JavaScript expression.
    """
    payload = json.dumps(head_items, sort_keys=True, separators=(",", ":"))
    payload = payload.replace("<", "\\u003c").replace(">", "\\u003e")
    literal = json.dumps(payload)
    return (
        '<Head>\n  <script type="application/ld+json" '
        "dangerouslySetInnerHTML={{__html: %s}} />\n</Head>\n" % literal
    )


def article_ld(cfg, title: str, description: str, path: str, keywords: list[str],
               kind: str = "TechArticle") -> dict:
    url = cfg.site_url.rstrip("/") + cfg.base_url.rstrip("/") + "/" + path.lstrip("/")
    return {
        "@context": "https://schema.org",
        "@type": kind,
        "headline": title,
        "description": description,
        "url": url,
        "inLanguage": cfg.site_language,
        "keywords": ", ".join(keywords),
        "isPartOf": {"@type": "WebSite", "name": cfg.project_name, "url": cfg.site_url},
        "publisher": {"@type": "Organization", "name": cfg.project_name},
    }


def breadcrumb_ld(cfg, trail: list[tuple[str, str]]) -> dict:
    items = []
    for position, (name, path) in enumerate(trail, start=1):
        url = cfg.site_url.rstrip("/") + cfg.base_url.rstrip("/") + "/" + path.lstrip("/")
        items.append({"@type": "ListItem", "position": position, "name": name, "item": url})
    return {"@context": "https://schema.org", "@type": "BreadcrumbList", "itemListElement": items}


def repo_link(cfg, path: str, line: int | None = None) -> str:
    if not cfg.repo_blob_url:
        return escape_mdx(path)
    url = cfg.repo_blob_url + path
    if line:
        url += "#L%d" % line
    return "[%s](%s)" % (escape_mdx(path), url)


def snippet(cfg, path: str, line: int, language: str, context: int | None = None) -> tuple[str, int]:
    """Extract a use-site snippet (5 lines by default) and its first line number."""
    context = cfg.usage_context_lines if context is None else context
    lines = read_lines(path)
    start = max(1, line - context)
    end = min(len(lines), line + context)
    body = [l.rstrip() for l in lines[start - 1:end]]
    return "\n".join(body), start


def use_example(cfg, root: str, relpath: str, line: int, language: str) -> str:
    """A fenced block whose first line states the file and line of the use."""
    import os

    code, start = snippet(cfg, os.path.join(root, relpath), line, language)
    prefix = COMMENT_PREFIX.get(language, "//")
    header = "%s File: %s, line %d" % (prefix, relpath, line)
    fence = FENCE_LANG.get(language, "c")
    return code_block(header + "\n" + code, fence)


def code_range(cfg, relpath: str, start_line: int, end_line: int, language: str) -> str:
    """Verbatim extract of an exact line range, as a safe fenced block."""
    import os

    lines = line_range(os.path.join(cfg.root, relpath), start_line, end_line)
    return code_block("\n".join(line.rstrip() for line in lines), FENCE_LANG.get(language, "c"))


def definition_block(cfg, character: dict, language: str) -> str:
    return code_range(cfg, character["file"], character["start_line"],
                      character["end_line"], language)


def table(headers: list[str], rows: list[list[str]]) -> str:
    out = ["| " + " | ".join(headers) + " |"]
    out.append("| " + " | ".join("---" for _ in headers) + " |")
    for row in rows:
        out.append("| " + " | ".join(escape_table(cell) if "[" not in cell else cell for cell in row) + " |")
    return "\n".join(out) + "\n"


def link(text: str, href: str) -> str:
    """Markdown link with escaped, descriptive text."""
    return "[%s](%s)" % (escape_mdx(text), href)


def heading(text: str, level: int) -> str:
    return "%s %s\n" % ("#" * level, escape_mdx(text))


def bullet_list(items: list[str]) -> str:
    if not items:
        return ""
    return "\n".join("- " + item for item in items) + "\n"


def details(summary: str, body: str) -> str:
    return (
        "<details>\n<summary>%s</summary>\n\n%s\n</details>\n"
        % (escape_mdx(summary), body)
    )


def anchor_id(text: str) -> str:
    return re.sub(r"[^a-z0-9]+", "-", text.lower()).strip("-")


def page_title(name: str, module: str, project: str, limit: int = 55) -> str:
    """Page title without the project name.

    Docusaurus appends "| <site title>" to every <title>, so repeating the
    project name here would produce it twice in the rendered tag.
    """
    return truncate("%s (%s)" % (name, module.split("/")[-1] or module), limit)


def page_description(summary: str, name: str, limit_low: int = 120, limit_high: int = 160) -> str:
    """Build a description between 120 and 160 characters."""
    text = " ".join(summary.split())
    if not text:
        text = "%s: behaviour derived by static analysis of the Windows 3.1 source." % name
    if len(text) < limit_low:
        padding = (
            " Signature, definition, callers and call sites for %s in the documented "
            "Windows 3.1 source tree." % name
        )
        text = (text + padding).strip()
    text = truncate(text, limit_high)
    if len(text) < limit_low:
        text = (text + " " + "%s: reference page generated from the source." % name).strip()
        text = truncate(text, limit_high)
    return text


def keywords_for(symbol: dict, project: str) -> list[str]:
    words = [symbol["name"], symbol["kind"].replace("_", " ")]
    words.extend(symbol.get("module", "").split("/")[:3])
    if symbol.get("class_name"):
        words.append(symbol["class_name"])
    words.extend([project, symbol["language"]])
    seen = []
    for word in words:
        if word and word not in seen:
            seen.append(word)
    return seen[:10]


def sidebar_label(name: str, limit: int = 40) -> str:
    return truncate(name, limit)


def summary_line(description: dict, symbol: dict) -> str:
    summary = description.get("summary") or ""
    if not summary:
        summary = "%s is defined in %s." % (symbol["name"], symbol["file"])
    return escape_mdx(summary)
