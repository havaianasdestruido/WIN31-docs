#!/usr/bin/env python3
"""Audit the merged static site against generated source metadata and snippets.

This complements Docusaurus generation validation and build_site's link/anchor
check.  It deliberately reads the merged HTML, not just the MDX scaffold.
"""
from __future__ import annotations

import argparse
import filecmp
import html as html_lib
import json
import os
import re
import sys
import xml.etree.ElementTree as ET
from html.parser import HTMLParser
from typing import Optional, Sequence

if __package__:
    from .config import Config, load_config
    from .build_site import route_output
else:
    sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
    from docgen.config import Config, load_config
    from docgen.build_site import route_output


TITLE_RE = re.compile(r"<title\b[^>]*>([\s\S]*?)</title\s*>", re.I)
DESCRIPTION_RE = re.compile(r"<meta\b(?=[^>]*\bname=[\"']description[\"'])[^>]*\bcontent=([\"'])(.*?)\1[^>]*>", re.I | re.S)
NAV_ROUTES = ("getting-started/", "architecture/", "a-z/", "coverage/", "search/")


class TextParser(HTMLParser):
    """Collect rendered text, preserving Prism's explicit line breaks."""

    def __init__(self):
        super().__init__(convert_charrefs=True)
        self.parts: list[str] = []

    def handle_data(self, data: str) -> None:
        self.parts.append(data)

    def handle_starttag(self, tag, attrs) -> None:
        if tag.lower() == "br":
            self.parts.append("\n")


def rendered_text(path: str) -> str:
    parser = TextParser()
    with open(path, encoding="utf-8") as fh:
        parser.feed(fh.read())
    parser.close()
    return "".join(parser.parts)


def metadata_text(text: str, pattern: re.Pattern, group: int = 1) -> str:
    match = pattern.search(text)
    if not match:
        return ""
    return html_lib.unescape(match.group(group))


def audit_static_site(output_dir: str, pages: Sequence[dict], cfg: Config,
                      generated_site: Optional[str] = None) -> dict:
    errors: list[str] = []
    snippet_count = 0
    metadata_count = 0
    navigation_count = 0
    seen_routes: set[str] = set()
    expected_routes = {p["route"] for p in pages}

    for page in pages:
        route = page["route"]
        if route in seen_routes:
            errors.append("duplicate generated route in pages.json: " + route)
        seen_routes.add(route)
        relative = route_output(route)
        path = os.path.join(output_dir, *relative.split("/"))
        if not os.path.isfile(path):
            errors.append("missing merged HTML for %s -> %s" % (route, relative))
            continue
        with open(path, encoding="utf-8") as fh:
            source_html = fh.read()
        title = metadata_text(source_html, TITLE_RE)
        if page.get("title", "") not in title:
            errors.append("merged title mismatch for %s: %r" % (route, title[:160]))
        description = metadata_text(source_html, DESCRIPTION_RE, group=2)
        if page.get("description", "") not in description:
            errors.append("merged description mismatch for %s" % route)
        metadata_count += 1
        missing_nav = [item for item in NAV_ROUTES
                       if ('href="%s%s"' % (cfg.base_url, item)) not in source_html]
        if missing_nav:
            errors.append("missing global navigation on %s: %s" % (route, ",".join(missing_nav)))
        else:
            navigation_count += 1
        snippets = page.get("snippets", []) or []
        if snippets:
            text = rendered_text(path)
            for index, snippet in enumerate(snippets):
                snippet_count += 1
                code = snippet.get("code", "")
                if code not in text:
                    errors.append("missing rendered snippet %s[%d] at %s:%s" %
                                  (route, index, snippet.get("source_file", ""), snippet.get("source_line", "")))

    search_path = os.path.join(output_dir, "search-index.json")
    search_entries = []
    if not os.path.isfile(search_path):
        errors.append("missing merged search-index.json")
    else:
        with open(search_path, encoding="utf-8") as fh:
            search_entries = json.load(fh)
        search_routes = set()
        for entry in search_entries:
            url = entry.get("url", "")
            route = url.rstrip("/") or "/"
            if route in search_routes:
                errors.append("duplicate search route: " + route)
            search_routes.add(route)
            if route not in expected_routes:
                errors.append("search entry has no generated page: " + url)
            if not entry.get("title") or not entry.get("text"):
                errors.append("empty search entry: " + url)
        if len(search_entries) != len(pages):
            errors.append("search entry count %d does not match page count %d" % (len(search_entries), len(pages)))

    # The large data files are copied once after all batches.  When the
    # validated scaffold is available, compare bytes as well as parsing the
    # search index above; this detects stale or truncated merged data.
    static_data_matches: dict[str, bool] = {}
    if generated_site:
        for name in ("search-index.json", "reference-data.json", "search.js"):
            merged_path = os.path.join(output_dir, name)
            generated_path = os.path.join(generated_site, "static", name)
            if not os.path.isfile(merged_path):
                errors.append("missing merged static data: " + name)
            elif not os.path.isfile(generated_path):
                errors.append("missing generated static data: " + name)
            elif not filecmp.cmp(merged_path, generated_path, shallow=False):
                errors.append("merged static data differs from generated scaffold: " + name)
            else:
                static_data_matches[name] = True

    search_html_path = os.path.join(output_dir, "search", "index.html")
    if not os.path.isfile(search_html_path):
        errors.append("missing merged search page")
    else:
        with open(search_html_path, encoding="utf-8") as fh:
            search_html = fh.read()
        for required in ('id="docgen-search"', 'role="status"', 'src="../search.js"'):
            if required not in search_html:
                errors.append("search page is missing %s" % required)
        missing_nav = [item for item in NAV_ROUTES
                       if ('href="%s%s"' % (cfg.base_url, item)) not in search_html]
        if missing_nav:
            errors.append("search page is missing global navigation: %s" % ",".join(missing_nav))

    sitemap_path = os.path.join(output_dir, "sitemap.xml")
    sitemap_urls: set[str] = set()
    if not os.path.isfile(sitemap_path):
        errors.append("missing merged sitemap.xml")
    else:
        try:
            root = ET.parse(sitemap_path).getroot()
            sitemap_urls = {element.text or "" for element in root.iter() if element.tag.endswith("loc")}
        except Exception as exc:
            errors.append("cannot parse merged sitemap.xml: %s" % exc)
        expected_urls = set()
        for route in expected_routes | {"/search"}:
            expected_urls.add(cfg.url.rstrip("/") + (route.rstrip("/") + "/" if route != "/" else "/"))
        if sitemap_urls != expected_urls:
            errors.append("sitemap URL set differs from generated routes (missing=%d, unexpected=%d)" %
                          (len(expected_urls - sitemap_urls), len(sitemap_urls - expected_urls)))

    report = {
        "passed": not errors,
        "error_count": len(errors),
        "errors": sorted(set(errors))[:200],
        "pages_checked": len(pages),
        "metadata_checked": metadata_count,
        "navigation_checked": navigation_count,
        "snippets_checked": snippet_count,
        "search_entries_checked": len(search_entries),
        "search_page_checked": os.path.isfile(search_html_path),
        "sitemap_urls_checked": len(sitemap_urls),
        "static_data_matches": static_data_matches,
        "reference_data_checked": static_data_matches.get("reference-data.json", False),
        "generated_site": generated_site,
    }
    return report


def main(argv: Optional[Sequence[str]] = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--config", default="docgen.yaml")
    parser.add_argument("--pages", required=True)
    parser.add_argument("--output-dir", required=True, help="merged static site")
    parser.add_argument("--generated-site", help="optional MDX scaffold path recorded in the report")
    parser.add_argument("--report", required=True)
    args = parser.parse_args(argv)
    cfg = load_config(args.config)
    with open(args.pages, encoding="utf-8") as fh:
        pages = json.load(fh)
    result = audit_static_site(os.path.abspath(args.output_dir), pages, cfg, args.generated_site)
    os.makedirs(os.path.dirname(os.path.abspath(args.report)), exist_ok=True)
    with open(args.report, "w", encoding="utf-8", newline="\n") as fh:
        json.dump(result, fh, ensure_ascii=False, sort_keys=True, indent=1)
        fh.write("\n")
    print(json.dumps(result, indent=2, sort_keys=True))
    return 0 if result["passed"] else 1


if __name__ == "__main__":
    raise SystemExit(main())
