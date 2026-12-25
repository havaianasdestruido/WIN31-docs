from pathlib import Path

import pytest

from docgen.asm_parser import parse_asm_file
from docgen.c_parser import _split_params, parse_c_file
from docgen.common import Language
from docgen.discovery import _looks_cpp
from docgen.independent import _c_candidates
from docgen.indexer import canonicalize
from docgen.tree_sitter_parser import available, recover_c_symbols
from docgen.validate import _LINK


ROOT = Path(__file__).resolve().parents[3]


def _names(symbols):
    return [symbol.qualified_name for symbol in symbols]


def _candidate_names(path, text):
    return [item["name"] for item in _c_candidates(path, path, text)]


def test_parameter_split_respects_nested_declarators_and_legacy_text():
    params = _split_params(
        "void (*callback)(int, char), int value = 1'000, "
        "char *text = \",\", /* don't split, here */ int last"
    )
    assert len(params) == 4
    assert "callback" in params[0]
    assert "1'000" in params[1]
    assert params[3].strip().endswith("int last")


def test_cpp_overloads_and_member_operators_keep_distinct_identities():
    text = """\
struct X {
  X();
  X operator+(const X& other);
  X& operator+=(const X& other);
  X& operator*=(const X& other);
  X& operator*=(int other);
};
X X::operator+(const X& other) { return X(); }
X& X::operator+=(const X& other) { return *this; }
X& X::operator*=(const X& other) { return *this; }
X& X::operator*=(int other) { return *this; }
int scale(int value);
int scale(long value);
int scale(int value) { return value; }
int scale(long value) { return value; }
"""
    raw = parse_c_file("operators.cpp", text, Language.CPP)
    assert "X::operator +" in _names(raw)
    assert "X::operator +=" in _names(raw)
    assert "X::operator *=" in _names(raw)
    canonical, _ = canonicalize(raw)
    operators = [s for s in canonical if s.qualified_name.startswith("X::operator")]
    assert len([s for s in operators if s.qualified_name == "X::operator *="]) == 2
    for symbol in operators:
        if symbol.is_definition and symbol.qualified_name in {
                "X::operator +", "X::operator +=", "X::operator *="}:
            assert symbol.declarations, symbol.qualified_name
    scales = [s for s in canonical if s.qualified_name == "scale" and s.is_definition]
    assert len(scales) == 2
    assert all(len(s.declarations) == 1 for s in scales)
    assert {tuple(p.type for p in s.params) for s in scales} == {
        ("int",), ("long",)
    }


def test_continued_literal_zero_and_conditional_branches_have_consistent_views():
    text = "\n".join([
        "#if 0 \\",
        " + 0",
        "hidden() { }",
        "#else",
        "visible() { }",
        "#endif",
        "#if 1",
        "also_visible() { }",
        "#else",
        "not_active() { }",
        "#endif",
        "#ifdef UNKNOWN",
        "first_variant() { }",
        "#else",
        "second_variant() { }",
        "#endif",
        "",
    ])
    path = "conditional.c"
    assert _names(parse_c_file(path, text, Language.C)) == [
        "visible", "also_visible", "first_variant", "second_variant"
    ]
    assert _candidate_names(path, text) == [
        "visible", "also_visible", "first_variant", "second_variant"
    ]


def test_nested_disabled_region_does_not_hide_following_definition():
    text = """\
#if 0
#if 1
hidden() { }
#endif
#endif
void visible() { }
"""
    assert _names(parse_c_file("nested.c", text, Language.C)) == ["visible"]
    assert _candidate_names("nested.c", text) == ["visible"]


def test_kr_definition_and_parameters_are_retained():
    text = """\
int add(a, b)
int a;
int b;
{
  return a + b;
}
"""
    symbols = parse_c_file("kr.c", text, Language.C)
    add = next(symbol for symbol in symbols if symbol.name == "add")
    assert add.is_definition
    assert [parameter.name for parameter in add.params] == ["a", "b"]
    assert add.line_end == 6


def test_discovery_does_not_confuse_c_identifiers_or_strings_with_cpp():
    assert not _looks_cpp("struct DOSERROR { int exterror; char class; };")
    assert not _looks_cpp('const char *message = "template <value>";')
    assert not _looks_cpp('#ifdef __cplusplus\nextern "C" {\n#endif\nvoid f(void);')
    assert _looks_cpp("struct X { X operator+(const X& other); };")
    assert _looks_cpp("class X { public: X(); };")


def test_matchcol_active_definition_survives_disabled_blocks():
    path = "WIN31/CORE/GDI/MATCHCOL.C"
    text = (ROOT / path).read_text(encoding="utf-8", errors="replace")
    symbols = parse_c_file(path, text, Language.C)
    assert "RgbToHsv" in _names(symbols)
    assert _candidate_names(path, text) == ["RgbToHsv"]


def test_tree_recovery_does_not_duplicate_split_kr_declarator():
    if not available():
        pytest.skip("optional tree-sitter wheels are not installed")
    text = """\
LPSTR _fastcall
PackBuffer(pProInfo, Count)
PROINFO *pProInfo;
int Count;
{
  return pProInfo;
}
"""
    path = "split-kr.c"
    symbols = parse_c_file(path, text, Language.C)
    before = len(symbols)
    recovered = recover_c_symbols(path, text, Language.C, symbols)
    assert len(symbols) == before
    assert recovered == []
    definitions = [s for s in symbols if s.name == "PackBuffer" and s.is_definition]
    assert len(definitions) == 1


def test_compound_shift_operators_are_recognized():
    text = """\
struct X {
  X& operator<<=(const X& other);
  X& operator>>=(const X& other);
};
"""
    names = _names(parse_c_file("shifts.cpp", text, Language.CPP))
    assert "X::operator <<=" in names
    assert "X::operator >>=" in names


def test_escaped_source_brackets_are_not_validation_links():
    assert not _LINK.search(r"\[SI\](at least one)")
    assert _LINK.search("[Home](functions/home)")


def test_nested_masm_procedures_have_independent_ranges():
    text = """\
Outer proc
Inner proc
  ret
Inner endp
  ret
Outer endp
After proc
  ret
After endp
"""
    symbols = parse_asm_file("nested.asm", text, Language.ASM)
    by_name = {symbol.name: symbol for symbol in symbols}
    assert set(by_name) == {"Outer", "Inner", "After"}
    assert by_name["Inner"].line_start == 2
    assert by_name["Inner"].line_end == 4
    assert by_name["Outer"].line_end == 6
    assert by_name["After"].line_start == 7
