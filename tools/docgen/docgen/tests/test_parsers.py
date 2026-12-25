"""Unit tests for the three parsers against small, hand-checked fixtures."""
from __future__ import annotations

import os
import sys
from pathlib import Path

import pytest

sys.path.insert(0, str(Path(__file__).resolve().parents[2]))

from docgen.lang import asmparse, tsparse  # noqa: E402
from docgen.lang.comments import (  # noqa: E402
    asm_header_block, clean_block, is_prototype_note, leading_comment, module_header,
    parse_comment_fields,
)
from docgen.model import ASM_MACRO, ASM_PROC, FUNCTION, GLOBAL, MACRO, PROTOTYPE, STRUCT, TYPEDEF  # noqa: E402
from docgen.util import clamp_text, code_fence, mdx_escape, slugify  # noqa: E402

FIX = Path(__file__).parent / "fixtures"


def read(name: str) -> str:
    return (FIX / name).read_bytes().decode("latin-1")


# ---------------------------------------------------------------------------
# util
# ---------------------------------------------------------------------------

def test_mdx_escape_escapes_jsx_metacharacters():
    assert mdx_escape("a<b>{c}") == "a&lt;b&gt;&#123;c&#125;"
    assert mdx_escape("plain text") == "plain text"


def test_code_fence_is_longer_than_inner_backticks():
    fence = code_fence("line with ``` inside", "c")
    assert fence.startswith("````c\n")
    assert fence.rstrip().endswith("````")


def test_slugify_is_stable_and_ascii():
    assert slugify("ICreatePolyPolygonRgn") == "icreatepolypolygonrgn"
    assert slugify("operator<<") == "operator"
    assert slugify("  ") == "item"


def test_clamp_text_respects_bounds():
    text = "x " * 200
    out = clamp_text(text, 120, 160)
    assert 100 <= len(out) <= 161


# ---------------------------------------------------------------------------
# C
# ---------------------------------------------------------------------------

@pytest.fixture(scope="module")
def c_result():
    return tsparse.parse("tests/fixtures/sample.c", read("sample.c"), "c", "tests")


def test_c_finds_all_definitions(c_result):
    res, info = c_result
    names = [s.name for s in res.symbols if s.kind == FUNCTION]
    for expected in ("Add", "Reset", "DebugOnly", "Helper", "UseHelper", "WithAsm"):
        assert expected in names, f"{expected} not parsed"
    assert info.lines == len(read("sample.c").splitlines())


def test_c_definition_lines_and_params(c_result):
    res, _ = c_result
    add = next(s for s in res.symbols if s.name == "Add" and s.kind == FUNCTION)
    expected = next(i for i, l in enumerate(read("sample.c").splitlines(), 1)
                    if l.startswith("int Add(int a, int b)"))
    assert add.line_start == expected
    assert [p.name for p in add.params] == ["a", "b"]
    assert add.return_type == "int"
    assert "Adds two numbers" in add.comment


def test_c_captures_code_hidden_behind_ifdef(c_result):
    res, _ = c_result
    debug = next(s for s in res.symbols if s.name == "DebugOnly")
    assert debug.conditions and "DEBUG" in debug.conditions[0]


def test_c_macro_and_types(c_result):
    res, _ = c_result
    kinds = {s.kind for s in res.symbols}
    assert MACRO in kinds and STRUCT in kinds and TYPEDEF in kinds and GLOBAL in kinds
    square = next(s for s in res.symbols if s.name == "SQUARE")
    assert [p.name for p in square.params] == ["x"]


def test_c_prototype_is_marked_undefined():
    res, _ = tsparse.parse("tests/fixtures/sample.h", read("sample.h"), "c", "tests")
    proto = next(s for s in res.symbols if s.name == "NotDefinedAnywhere")
    assert proto.kind == PROTOTYPE and proto.defined is False
    assert proto.linkage == "external"


def test_c_call_sites_have_paths_and_lines(c_result):
    res, _ = c_result
    calls = {(c["name"], c["line"]) for c in res.calls}
    assert ("Add", 65) in calls or any(c[0] == "Add" for c in calls)
    assert any(c["name"] == "Reset" for c in res.calls)
    for call in res.calls:
        assert call["path"] == "tests/fixtures/sample.c"
        assert call["line"] > 0


def test_c_inline_asm_is_flagged(c_result):
    res, _ = c_result
    with_asm = next(s for s in res.symbols if s.name == "WithAsm")
    assert with_asm.has_inline_asm is True


def test_c_module_header_notes(c_result):
    res, _ = c_result
    assert "Add" in res.routine_notes


# ---------------------------------------------------------------------------
# C++
# ---------------------------------------------------------------------------

@pytest.fixture(scope="module")
def cpp_result():
    return tsparse.parse("tests/fixtures/sample.cpp", read("sample.cpp"), "cpp", "tests")


def test_cpp_class_members(cpp_result):
    res, _ = cpp_result
    kinds = {s.kind for s in res.symbols if s.defined}
    assert "constructor" in kinds or "method" in kinds
    ctor = next(s for s in res.symbols if s.name == "Widget" and s.kind == "constructor")
    assert "Widget::Widget" in ctor.qualified


def test_cpp_destructor_and_operator(cpp_result):
    res, _ = cpp_result
    names = {s.name for s in res.symbols}
    assert "~Widget" in names
    assert any(n.startswith("operator") for n in names)


def test_cpp_template_and_lambda(cpp_result):
    res, _ = cpp_result
    twice = next(s for s in res.symbols if s.name == "Twice")
    assert twice.kind == "template"
    assert res.lambdas, "lambda inside UseLambda should be recorded"
    assert res.lambdas[0]["owner"] == "demo::UseLambda"


# ---------------------------------------------------------------------------
# assembly
# ---------------------------------------------------------------------------

@pytest.fixture(scope="module")
def asm_result():
    return asmparse.parse("tests/fixtures/sample.asm", read("sample.asm"), "tests")


def test_asm_dialect_detection(asm_result):
    scan, info = asm_result
    assert scan.dialect == "masm-cmacros"
    assert info.lang == "asm"


def test_asm_cproc_procedure(asm_result):
    scan, _ = asm_result
    proc = next(s for s in scan.symbols if s.name == "TestProc")
    assert proc.kind == ASM_PROC
    assert proc.linkage == "public"
    assert proc.asm.convention == "far"
    assert proc.asm.saved_regs == ["di", "si"]
    assert "cEnd macro" in proc.asm.return_insn
    assert proc.line_start < proc.line_end


def test_asm_plain_proc_and_stack_effect(asm_result):
    scan, _ = asm_result
    proc = next(s for s in scan.symbols if s.name == "TestPlain")
    assert proc.asm.return_insn.startswith("ret")
    assert proc.asm.stack_adjust == 2
    assert "bp" in proc.asm.regs_read


def test_asm_local_labels_are_not_entry_points(asm_result):
    scan, _ = asm_result
    proc = next(s for s in scan.symbols if s.name == "TestProc")
    assert "Leave_it" in proc.asm.labels
    assert not any(s.name == "Leave_it" for s in scan.symbols)


def test_asm_public_entry_point_label(asm_result):
    scan, _ = asm_result
    assert any(s.name == "EntryLabel" for s in scan.symbols)
    assert any(s.name == "DataTable" for s in scan.symbols)


def test_asm_macros(asm_result):
    scan, _ = asm_result
    macros = [s for s in scan.symbols if s.kind == ASM_MACRO]
    assert {m.name for m in macros} >= {"TESTMACRO", "enables"}
    testmacro = next(m for m in macros if m.name == "TESTMACRO")
    assert [p.name for p in testmacro.params] == ["reg", "value"]


def test_asm_externs_and_public(asm_result):
    scan, _ = asm_result
    assert "OtherProc" in scan.externs
    assert {"DataTable", "EntryLabel"} <= set(scan.public)


def test_asm_call_sites(asm_result):
    scan, _ = asm_result
    calls = {(c["name"], c["kind"]) for c in scan.calls}
    assert ("OtherProc", "call") in calls
    # a jump to a local label is control flow, not a call
    assert not any(name == "leave_it" for name, _ in calls)


def test_asm_structured_header_is_parsed(asm_result):
    scan, _ = asm_result
    proc = next(s for s in scan.symbols if s.name == "TestProc")
    fields = parse_comment_fields(proc.comment)
    assert fields["returns"].startswith("status")
    assert "device context" in fields["arguments"]
    assert fields["registers_preserved"].startswith("si")


def test_asm_header_block_finds_banners():
    lines = read("sample.asm").splitlines()
    row = next(i for i, l in enumerate(lines) if l.startswith("cProc"))
    block = clean_block(asm_header_block(lines, row))
    assert block.startswith("BOOL API TestProc")
    assert "Draws the test thing" in block


# ---------------------------------------------------------------------------
# comment helpers
# ---------------------------------------------------------------------------

def test_leading_comment_never_crosses_code():
    lines = ["int a;", "", "/* doc */", "", "int f(void)", "{"]
    assert "doc" in leading_comment(lines, 4)
    lines2 = ["int a;", "int b;", "int f(void)", "{"]
    assert leading_comment(lines2, 2) == ""


def test_module_header_extracts_routines():
    notes = module_header(read("sample.c").splitlines())
    assert "Add" in notes
    assert is_prototype_note(notes["Add"])
