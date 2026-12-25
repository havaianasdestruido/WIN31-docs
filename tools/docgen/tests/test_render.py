"""Tests for the MDX rendering helpers."""

from __future__ import annotations

import os
import sys

sys.path.insert(0, os.path.join(os.path.dirname(__file__), ".."))

from docgen import render  # noqa: E402
from docgen.util import code_block, escape_mdx, fence_for, slugify  # noqa: E402


def test_escape_mdx_covers_all_mdx_syntax():
    assert escape_mdx("a < b && c > d {x}") == "a &lt; b &amp;&amp; c &gt; d &#123;x&#125;"


def test_escape_is_idempotent_for_plain_text():
    assert escape_mdx("plain text") == "plain text"


def test_fence_is_longer_than_any_backtick_run():
    code = "```\ninner\n```"
    fence = fence_for(code)
    assert len(fence) == 4
    block = code_block(code, "c")
    assert block.startswith("````c\n")


def test_code_block_never_rewrites_content():
    code = "\tmov\tax, bx\t; comment with `tick`"
    block = code_block(code, "nasm")
    assert code in block


def test_front_matter_lists():
    meta = {"title": "X", "keywords": ["a", "b"], "slug": "/x"}
    text = render.front_matter(meta)
    assert "keywords:" in text
    assert '  - "a"' in text
    assert text.startswith("---\n") and text.rstrip().endswith("---")


def test_jsonld_is_a_single_jsx_expression():
    payload = render.jsonld([{"@type": "TechArticle", "name": "a{b}"}])
    assert "dangerouslySetInnerHTML" in payload
    # the JSON must live inside a JS string literal, never as raw text between tags
    assert 'dangerouslySetInnerHTML={{__html: "' in payload
    # the script element is self-closing, so no raw JSON ever sits between tags
    assert "<script" in payload and "/>" in payload
    assert "></script>" not in payload
    assert payload.rstrip().endswith("</Head>")


def test_page_title_has_no_project_suffix():
    title = render.page_title("LocalAlloc", "WIN31/CORE/KERNEL", "Windows 3.1 Source")
    assert title == "LocalAlloc (KERNEL)"
    assert len(title) <= 55


def test_page_description_length():
    text = render.page_description("Short summary.", "Sample")
    assert 120 <= len(text) <= 160


def test_slugify_is_readable_and_safe():
    assert slugify("WIN31/CORE/KERNEL") == "win31-core-kernel"
    assert slugify("~Widget") == "dtor-widget"
    assert "/" not in slugify("a/b")


def test_snippet_reports_first_line(tmp_path):
    cfg = _cfg(str(tmp_path))
    path = tmp_path / "s.c"
    path.write_text("a\nb\nc\nd\ne\nf\n", encoding="utf-8")
    code, start = render.snippet(cfg, str(path), 4, "c")
    assert start == 2
    assert code.split("\n")[0] == "b"


def _cfg(root: str):
    class _C:
        usage_context_lines = 2

    return _C()
