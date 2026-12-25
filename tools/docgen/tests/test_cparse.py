"""Tests for the C/C++ parser (heuristic pass + tree-sitter pass)."""

from __future__ import annotations

import os
import sys

sys.path.insert(0, os.path.join(os.path.dirname(__file__), ".."))

from docgen import cparse, parse  # noqa: E402

FIXTURES = os.path.join(os.path.dirname(__file__), "fixtures")


def _load(name: str) -> str:
    with open(os.path.join(FIXTURES, name), "r", encoding="utf-8") as fh:
        return fh.read()


def test_mask_preserves_line_numbers():
    text = "int a;\n/* comment\n   spanning */\nint b; // tail\n"
    masked = cparse.mask_comments_and_strings(text)
    assert masked.count("\n") == text.count("\n")
    assert "comment" not in masked
    assert "int a;" in masked and "int b;" in masked


def test_preprocessor_lines_are_blanked():
    masked = cparse.mask_comments_and_strings("#define X {\nint y;\n")
    pp, directives = cparse.mask_preprocessor(masked)
    assert pp.count("\n") == masked.count("\n")
    assert "{".strip() not in pp
    assert 1 in directives


def test_heuristic_finds_c_definitions():
    masked, _ = cparse.mask_preprocessor(cparse.mask_comments_and_strings(_load("sample.c")))
    found = {d.name: d for d in cparse.scan_definitions(masked)}
    assert set(found) >= {"NumberMax", "RegisterCallback", "ScaleForDisplay", "WalkItems"}
    lines = _load("sample.c").split("\n")
    assert "NumberMax" in lines[found["NumberMax"].start_line - 1]
    assert "ScaleForDisplay" in lines[found["ScaleForDisplay"].start_line - 1]


def test_heuristic_does_not_report_struct_or_macro_as_function():
    masked, _ = cparse.mask_preprocessor(cparse.mask_comments_and_strings(_load("sample.c")))
    names = {d.name for d in cparse.scan_definitions(masked)}
    assert "ITEM" not in names
    assert "MAX" not in names


def test_tree_sitter_pass_agrees_on_names():
    defs, errors = cparse.tree_sitter_pass(_load("sample.c"), "c")
    names = {d["name"] for d in defs}
    assert {"NumberMax", "RegisterCallback", "WalkItems"} <= names
    assert errors >= 0


def test_parse_params_handles_pointer_and_function_pointer():
    params = cparse.parse_params("char FAR *lpName, UINT wFlags")
    assert params[0]["name"] == "lpName"
    assert "char" in params[0]["type"]
    assert params[1]["name"] == "wFlags"

    callback = cparse.parse_params("void (FAR PASCAL *pfn)(WORD)")
    assert callback[0]["name"] == "pfn"


def test_prototypes_are_declarations_without_a_body():
    text = "int Helper(int a);\nint WithBody(int a) { return a; }\n"
    masked = cparse.mask_comments_and_strings(text)
    pp, _ = cparse.mask_preprocessor(masked)
    protos = parse.scan_prototypes(pp, text.split("\n"))
    names = [p["name"] for p in protos]
    assert "Helper" in names
    assert "WithBody" not in names


def test_function_like_macros_are_indexed():
    text = _load("sample.c")
    macros = parse.scan_macros(text, "sample.c")
    names = {m["name"] for m in macros}
    assert "MAX" in names
    assert [m["params"] for m in macros if m["name"] == "MAX"] == [["a", "b"]]


def test_doc_comment_is_extracted():
    text = _load("sample.c")
    lines = text.split("\n")
    line = next(i for i, l in enumerate(lines, start=1) if "NumberMax" in l)
    comment = parse.extract_comment(lines, line)
    assert "larger of the two arguments" in comment


def test_kr_parameters_get_types():
    text = _load("sample.c")
    symbols, _protos, _macros, _stats = parse.parse_c_file(_FakeCfg(), _fake_source("sample.c"))
    kr = [s for s in symbols if s.name == "ScaleForDisplay"][0]
    types = {p["name"]: p["type"] for p in kr.params}
    assert "int" in types.get("value", "")
    assert "int" in types.get("factor", "")


def test_cpp_members_get_class_context():
    symbols, _p, _m, _s = parse.parse_c_file(_FakeCfg(), _fake_source("sample.cpp"))
    kinds = {(s.class_name, s.name, s.kind) for s in symbols}
    assert any(name == "Width" and kind == "method" for _cls, name, kind in kinds)
    assert any(kind == "destructor" for _cls, _name, kind in kinds)
    assert any(kind == "constructor" for _cls, _name, kind in kinds)


class _FakeCfg:
    root = FIXTURES


def _fake_source(name: str):
    from docgen.discovery import SourceFile

    path = os.path.join(FIXTURES, name)
    language = "cpp" if name.endswith(".cpp") else "c"
    return SourceFile(path=path, relpath=name, language=language,
                      ext=name.rsplit(".", 1)[-1], size=os.path.getsize(path),
                      lines=len(open(path, encoding="utf-8").read().split("\n")),
                      module="fixtures")
