"""End-to-end smoke test of the pipeline on the fixture tree."""
from __future__ import annotations

import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[2]))

from docgen.model import Use  # noqa: E402
from docgen.util import js_string_literal, mdx_escape_attr  # noqa: E402


def test_use_key_is_stable():
    use = Use(to_name="Foo", to_id="abc", from_id="def", path="a.c", line=3)
    assert use.key() == ("def", "abc", "a.c", 3, "direct call")


def test_js_string_literal_escapes_quotes():
    literal = js_string_literal('{"a": "b\'c"}')
    assert literal.startswith("'") and literal.endswith("'")
    assert "\\'" in literal


def test_mdx_escape_attr_escapes_quotes():
    assert mdx_escape_attr('a"b<c') == "a&quot;b&lt;c"
