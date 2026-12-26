"""Lexical helpers shared by the C and C++ parsers.

All functions here operate on the *decoded* source text whose line numbers are identical to the file on disk
(see util.decode_source).  Nothing in this module ever rewrites the source shown to the user; it only produces
parallel, same-length "masked" copies used by the parsers.
"""
from __future__ import annotations

import re
from typing import Dict, List, Optional, Tuple

IDENT_RE = re.compile(r"[A-Za-z_][A-Za-z0-9_]*")

# Microsoft C 5.1/6.0 and Windows SDK qualifier keywords which are not understood by tree-sitter / clang
# in the way the original compiler understood them.  They are blanked out (replaced by spaces of the same
# length) in the masked text used for parsing.
MS_QUALIFIERS = [
    "FAR", "NEAR", "HUGE", "far", "near", "huge",
    "PASCAL", "pascal", "CDECL", "cdecl", "_cdecl", "__cdecl", "_pascal", "__pascal",
    "_far", "_near", "_huge", "__far", "__near", "__huge",
    "_loadds", "_saveregs", "_export", "EXPORT", "_export_",
    "WINAPI", "CALLBACK", "APIENTRY", "API", "EXPENTRY", "WINGDIPAPI", "GDIAPI",
    "_pascal_", "_Cdecl", "__stdcall", "_stdcall", "__fastcall", "_fastcall", "__export", "_calleesaves",
    "INTERRUPT", "interrupt", "LOADDS", "_CRTAPI1", "_CRTAPI2", "WINAPIV", "STDMETHODCALLTYPE",
    "FASTCALL", "fastcall", "_export", "EXPORT", "STATIC", "PUBLIC", "PRIVATE", "GLOBAL", "LOCAL",
    "_loadds", "_saveregs", "_based", "__based", "FARINTERNAL", "INTERNAL", "export", "EXPORTS",
    "__cdecl", "__pascal", "__fortran", "__syscall", "__loadds", "__saveregs",
]
_MS_QUAL_RE = re.compile(r"\b(?:" + "|".join(re.escape(k) for k in MS_QUALIFIERS) + r")\b")

STORAGE_KEYWORDS = {"static", "extern", "register", "auto", "volatile", "const", "__inline", "_inline", "inline",
                    "far", "near", "huge", "pascal", "cdecl"}
TYPE_KEYWORDS = {"void", "char", "short", "int", "long", "float", "double", "signed", "unsigned", "struct", "union",
                 "enum", "const", "volatile", "static", "extern", "register", "auto", "__inline", "_inline", "inline",
                 "__int64", "__int32", "__int16", "__int8", "wchar_t", "bool", "class", "__w64", "typedef",
                 "WINAPI", "CALLBACK", "PASCAL", "FAR", "NEAR", "HUGE", "cdecl", "pascal", "far", "near", "huge"}

TYPEDEF_BUILTINS = {
    # Windows / DOS basic scalar typedefs needed for parameter-type heuristics when headers are unavailable
    "BOOL", "BYTE", "WORD", "DWORD", "INT", "UINT", "LONG", "ULONG", "SHORT", "USHORT", "CHAR", "UCHAR",
    "HANDLE", "HWND", "HDC", "HINSTANCE", "HMODULE", "HMENU", "HICON", "HCURSOR", "HBRUSH", "HPEN", "HFONT",
    "HBITMAP", "HRGN", "HSTR", "HGLOBAL", "HLOCAL", "FARPROC", "NEARPROC", "LPSTR", "LPCSTR", "LPVOID", "PSTR",
    "NPSTR", "LPINT", "LPLONG", "LPWORD", "LPDWORD", "LPRECT", "LPMSG", "LPPOINT", "LPPAINTSTRUCT", "LPWNDCLASS",
    "LPARAM", "WPARAM", "LRESULT", "DWORD_PTR", "COLORREF", "INT_PTR", "VOID", "GLOBALHANDLE", "LOCALHANDLE",
    "LPBYTE", "LPBOOL", "LPWORD", "LPDWORD", "HDWP", "HRSRC", "HTASK", "HTHREAD", "HFILE", "HCOLORSPACE", "HPALETTE",
    "HPEN", "HGDIOBJ", "LPARAM", "WPARAM", "ATOM", "LPHANDLE", "PUINT", "LPARAM", "HACCEL", "HDROP", "HDESK", "HWINSTA",
    "LPARAM", "LPDEVMODE", "LPLOGFONT", "LPLOGBRUSH", "LPLOGPEN", "LPSIZE", "PVOID", "LPARAM", "LPSTR", "LPARAM",
    "size_t", "time_t", "va_list", "jmp_buf", "FILE", "DIR", "off_t", "mode_t", "dev_t", "ino_t", "uid_t", "gid_t",
    "FARP", "NEARP", "BYTEFAR", "LONG32", "DWORD32", "WPARAM32", "LRESULT32", "INT32", "UINT32", "PINT", "PLONG",
    "PSHORT", "PWORD", "PBYTE", "PDWORD", "LPVOID", "LPARAM", "WPARAM", "HDC", "PENWINPROC", "LPUINT", "LPSTR",
    "LPBYTE", "WORD", "LONG", "GLOBALHANDLE", "FARPROC", "KEY", "LRECT", "COLOR", "LPMSG", "HINSTANCE", "HDC",
}

# Types that begin with these prefixes are Windows handles / pointer typedefs by convention (marked Inferred).
WIN_TYPE_PREFIXES = ("H", "LP", "NP", "P", "L", "LPF", "UINT", "INT", "WORD", "DWORD", "BYTE", "BOOL", "COLORREF",
                     "LRESULT", "WPARAM", "LPARAM", "FARPROC", "NEARPROC")


def blank_comments_and_strings(text: str) -> Tuple[str, List[Tuple[int, int, str]]]:
    """Return a copy of `text` where comments and string/char literal contents are replaced by spaces.

    Newlines are preserved so that every line keeps its original number and columns.  The second result is the
    list of comments found: (start_offset, end_offset, raw_text) where the offsets are into the original text.
    """
    out = list(text)
    comments: List[Tuple[int, int, str]] = []
    i = 0
    n = len(text)
    while i < n:
        c = text[i]
        if c == "/" and i + 1 < n and text[i + 1] == "/":
            j = text.find("\n", i)
            if j == -1:
                j = n
            comments.append((i, j, text[i:j]))
            for k in range(i, j):
                out[k] = " "
            i = j
        elif c == "/" and i + 1 < n and text[i + 1] == "*":
            j = text.find("*/", i + 2)
            if j == -1:
                j = n
            else:
                j += 2
            comments.append((i, j, text[i:j]))
            for k in range(i, j):
                if out[k] != "\n":
                    out[k] = " "
            i = j
        elif c == '"' or c == "'":
            quote = c
            j = i + 1
            while j < n:
                ch = text[j]
                if ch == "\\" and j + 1 < n:
                    j += 2
                    continue
                if ch == quote or ch == "\n":
                    break
                j += 1
            end = min(j + 1, n) if j < n and text[j] == quote else j
            # keep the quotes, blank the contents (so that '"' counting and line structure stay intact)
            for k in range(i + 1, max(i + 1, end - 1)):
                if out[k] != "\n":
                    out[k] = " "
            i = end
        else:
            i += 1
    return "".join(out), comments


def blank_directives(text_nc: str) -> str:
    """Blank preprocessor directive lines (lines whose first non-blank char is '#') keeping newlines."""
    lines = text_nc.split("\n")
    res = []
    cont = False
    for ln in lines:
        stripped = ln.lstrip(" \t")
        if cont or stripped.startswith("#"):
            cont = ln.rstrip().endswith("\\")
            res.append(" " * len(ln))
        else:
            cont = False
            res.append(ln)
    return "\n".join(res)


def blank_qualifiers(text_nc: str, extra: Optional[List[str]] = None) -> str:
    """Blank Microsoft-specific qualifier keywords (same length, so offsets and columns are preserved)."""
    if extra:
        pat = re.compile(r"\b(?:" + "|".join(re.escape(k) for k in list(MS_QUALIFIERS) + list(extra)) + r")\b")
    else:
        pat = _MS_QUAL_RE
    return pat.sub(lambda m: " " * len(m.group(0)), text_nc)


def _blank_range(chars: List[str], start: int, end: int) -> None:
    for i in range(max(0, start), min(len(chars), end)):
        if chars[i] != "\n":
            chars[i] = " "


def blank_inline_asm(text: str) -> str:
    """Blank Microsoft/GCC inline assembly in the parser copy, preserving all line positions.

    The outer C braces remain intact.  This is important for old Microsoft C files where an `_asm { ... }`
    block otherwise causes tree-sitter to absorb following function definitions into an ERROR node.
    """
    chars = list(text)
    pattern = re.compile(r"\b(?:__asm__|__asm|_asm)\b")
    for match in pattern.finditer(text):
        start = match.start()
        if chars[start] == " " and text[start:match.end()].strip() == "":
            continue
        pos = match.end()
        while pos < len(text) and text[pos].isspace():
            pos += 1
        end = -1
        if pos < len(text) and text[pos] == "{":
            depth = 0
            for j in range(pos, len(text)):
                if text[j] == "{":
                    depth += 1
                elif text[j] == "}":
                    depth -= 1
                    if depth == 0:
                        end = j + 1
                        break
        elif pos < len(text) and text[pos] == "(":
            depth = 0
            for j in range(pos, len(text)):
                if text[j] == "(":
                    depth += 1
                elif text[j] == ")":
                    depth -= 1
                    if depth == 0:
                        end = j + 1
                        if end < len(text) and text[end] == ";":
                            end += 1
                        break
        if end < 0:
            end = text.find("\n", start)
            if end < 0:
                end = len(text)
        _blank_range(chars, start, end)
    return "".join(chars)


def blank_ms_extensions(text: str) -> str:
    """Blank balanced Microsoft extension expressions such as _based(...) and __declspec(...)."""
    chars = list(text)
    pattern = re.compile(r"\b(?:__declspec|_based|__based|_segname|__segname|__attribute__)\s*\(")
    for match in pattern.finditer(text):
        pos = text.find("(", match.start(), match.end())
        depth = 0
        end = -1
        for j in range(pos, len(text)):
            if text[j] == "(":
                depth += 1
            elif text[j] == ")":
                depth -= 1
                if depth == 0:
                    end = j + 1
                    break
        if end >= 0:
            _blank_range(chars, match.start(), end)
    return "".join(chars)


def offset_line_starts(text: str) -> List[int]:
    starts = [0]
    for m in re.finditer(r"\n", text):
        starts.append(m.end())
    return starts


def line_col_to_offset(line_starts: List[int], text: str, line: int, col: int) -> int:
    return line_starts[line - 1] + col


def offset_to_line(line_starts: List[int], off: int) -> int:
    import bisect
    return bisect.bisect_right(line_starts, off)


def find_matching(text: str, pos: int, open_ch: str = "(", close_ch: str = ")") -> int:
    """Given pos at an opening bracket, return the index of the matching closing bracket or -1."""
    depth = 0
    n = len(text)
    i = pos
    while i < n:
        c = text[i]
        if c == open_ch:
            depth += 1
        elif c == close_ch:
            depth -= 1
            if depth == 0:
                return i
        i += 1
    return -1


class CondTracker:
    """Tracks the preprocessor conditional stack for each line of a C source file.

    `conds[line]` is the list of conditions (outermost first) that must hold for the line to be compiled, written in
    a normalised form such as `defined(DEBUG)`, `!defined(NDEBUG)`, `defined(OS2) || defined(WIN32)`.  Lines inside
    `#else`/`#elif` branches get the negated / alternative condition.  This is a lexical tracking of the source text
    and deliberately does not evaluate the conditions; code inside inactive branches is indexed as well.
    """

    def __init__(self, lines: List[str]):
        self.conds: List[List[str]] = [[] for _ in range(len(lines) + 2)]
        self.cond_active: List[Optional[bool]] = [None for _ in range(len(lines) + 2)]
        self.used_names: List[str] = []
        stack: List[dict] = []
        unknown_always_false = {"__cplusplus"}  # true in C++ builds only

        def current() -> List[str]:
            out = []
            for fr in stack:
                out.append(fr["cond"])
            return out

        for idx, raw in enumerate(lines):
            ln = idx + 1
            m = re.match(r"^\s*#\s*(\w+)(.*)$", raw)
            if m:
                kw = m.group(1)
                rest = m.group(2).split("//")[0].rstrip()
                # strip trailing block comments
                rest = re.sub(r"/\*.*?\*/", "", rest).strip()
                if kw in ("ifdef", "ifndef", "if"):
                    if kw == "ifdef":
                        cond = "defined(%s)" % rest.strip().split()[0] if rest.strip() else "defined(?)"
                    elif kw == "ifndef":
                        cond = "!defined(%s)" % (rest.strip().split()[0] if rest.strip() else "?")
                    else:
                        cond = normalize_cpp_cond(rest)
                    stack.append({"cond": cond, "taken": [cond], "else": False})
                    for nm in re.findall(r"[A-Za-z_][A-Za-z0-9_]*", rest):
                        if nm not in ("defined", "defined(", "if", "ifdef", "ifndef"):
                            if nm not in self.used_names:
                                self.used_names.append(nm)
                    self.conds[ln] = current()
                    continue
                elif kw == "elif" and stack:
                    rest = re.sub(r"/\*.*?\*/", "", m.group(2).split("//")[0]).strip()
                    cond = normalize_cpp_cond(rest)
                    stack[-1]["cond"] = "!((%s)) && (%s)" % (" || ".join("(%s)" % t for t in stack[-1]["taken"]), cond)
                    stack[-1]["taken"].append(cond)
                    stack[-1]["else"] = False
                    self.conds[ln] = current()
                    continue
                elif kw == "else" and stack:
                    stack[-1]["cond"] = "!(%s)" % (" || ".join("(%s)" % t for t in stack[-1]["taken"]))
                    stack[-1]["else"] = True
                    self.conds[ln] = current()
                    continue
                elif kw == "endif" and stack:
                    self.conds[ln] = current()
                    stack.pop()
                    continue
            self.conds[ln] = current()
        # active branch evaluation for a plain C build (no optional macros defined)
        stack2: List[dict] = []
        for idx, raw in enumerate(lines):
            ln = idx + 1
            m = re.match(r"^\s*#\s*(\w+)(.*)$", raw)
            if m:
                kw = m.group(1)
                rest = re.sub(r"/\*.*?\*/", "", m.group(2).split("//")[0]).strip()
                if kw in ("ifdef", "ifndef", "if"):
                    val = self._eval_simple(kw, rest, unknown_always_false)
                    stack2.append({"val": val, "decided": val is True})
                    self.cond_active[ln] = None
                    continue
                elif kw == "elif" and stack2:
                    fr = stack2[-1]
                    if fr["decided"]:
                        fr["val"] = False
                    else:
                        val = self._eval_simple("if", rest, unknown_always_false)
                        fr["val"] = val
                        fr["decided"] = val is True
                    continue
                elif kw == "else" and stack2:
                    fr = stack2[-1]
                    if fr["decided"]:
                        fr["val"] = False
                    else:
                        fr["val"] = True if fr["val"] is False else None
                        fr["decided"] = True
                    continue
                elif kw == "endif" and stack2:
                    stack2.pop()
                    continue
            if not stack2:
                self.cond_active[ln] = True
            elif any(fr["val"] is False for fr in stack2):
                self.cond_active[ln] = False
            elif all(fr["val"] is True for fr in stack2):
                self.cond_active[ln] = True
            else:
                self.cond_active[ln] = None

    @staticmethod
    def _eval_simple(kw: str, rest: str, known_false: set) -> Optional[bool]:
        """Evaluate simple conditions assuming no optional macro is defined. None = unknown."""
        rest = rest.strip()
        if kw == "ifdef":
            return False if rest.split()[0] not in ("__STDC__",) else True
        if kw == "ifndef":
            return True if rest.split()[0] not in ("__STDC__",) else False
        r = re.sub(r"\s+", " ", rest)
        if re.fullmatch(r"0+", r):
            return False
        if re.fullmatch(r"0*1", r):
            return True
        if r == "defined(__cplusplus)" or r == "defined __cplusplus":
            return False
        if re.fullmatch(r"(!\s*)?defined\s*\(?\s*[A-Za-z_][A-Za-z0-9_]*\s*\)?", r):
            neg = r.startswith("!")
            return True if neg else False
        if re.fullmatch(r"(!\s*)?defined\s*\(?\s*__STDC__\s*\)?", r):
            return not r.startswith("!")
        return None


def normalize_cpp_cond(rest: str) -> str:
    r = re.sub(r"\s+", " ", rest).strip()
    # MACRO (bare identifier used as condition) -> defined(MACRO) when not a numeric or expression operator
    if re.fullmatch(r"[A-Za-z_][A-Za-z0-9_]*", r) and r not in ("true", "false"):
        return "defined(%s)" % r
    # defined X -> defined(X)
    r = re.sub(r"\bdefined\s+([A-Za-z_][A-Za-z0-9_]*)", r"defined(\1)", r)
    return r


def strip_comment_decor(raw: str) -> str:
    """Turn a raw comment block into readable prose lines (keeps words exactly as written)."""
    raw = raw.strip()
    lines = raw.split("\n")
    out = []
    for ln in lines:
        s = ln.strip()
        if s.startswith("/***") or s.startswith("/****"):
            s = ""
        else:
            if s.startswith("/*"):
                s = s[2:]
            if s.startswith("//"):
                s = s[2:]
            if s.endswith("*/"):
                s = s[:-2]
            s = s.strip()
            if s.startswith("*"):
                s = s[1:]
            s = s.strip()
            # banner padding stars used in this tree: "*** text ***" -> "text"
            s = re.sub(r"^\*+\s*", "", s)
            s = re.sub(r"\s*\*+$", "", s)
        out.append(s)
    # remove leading / trailing empties
    while out and not out[0]:
        out.pop(0)
    while out and not out[-1]:
        out.pop()
    return "\n".join(out)


def previous_comment_block(lines: List[str], line: int) -> Tuple[int, int, str]:
    """Find the comment block immediately above `line` (1-based) ignoring blank lines. Returns (first,last,raw)."""
    i = line - 2  # zero-based index of line above
    while i >= 0 and not lines[i].strip():
        i -= 1
    if i < 0:
        return (0, 0, "")
    end = i
    s = lines[i].strip()
    if s.endswith("*/"):
        # walk up until a line starting a block comment
        j = i
        while j >= 0:
            t = lines[j].strip()
            if t.startswith("/*") or "/*" in t and t.find("/*") <= t.find("*/") if "*/" in t else t.startswith("/*"):
                break
            j -= 1
        if j < 0:
            return (0, 0, "")
        start = j
    elif s.startswith("//"):
        j = i
        while j >= 0 and lines[j].strip().startswith("//"):
            j -= 1
        start = j + 1
    else:
        return (0, 0, "")
    return (start + 1, end + 1, "\n".join(lines[start:end + 1]))


def trailing_comment(text_nc_line: str, raw_line: str) -> str:
    """Return the comment (raw) that follows code on the same line, if any."""
    # find the first position where the masked line has a comment: compare raw & masked lengths from the right
    if len(raw_line) != len(text_nc_line):
        return ""
    # locate the comment start by scanning masked line for spaces that correspond to comment starts in raw
    m = re.search(r"(//.*$|/\*.*\*/\s*$)", raw_line)
    if m and text_nc_line[m.start():].strip() == "":
        return m.group(1).strip()
    return ""
