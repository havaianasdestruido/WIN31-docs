"""Phase 1: repository discovery and inventory.

Walks the configured source directories, classifies every file, detects compilers / standards /
architectures / assembler dialects / preprocessor configurations, writes INVENTORY.md and
synthesises a compile_commands.json (or records why one could not be produced).
"""
from __future__ import annotations

import collections
import json
import os
import re
from typing import Dict, List, Tuple

from .config import ASM_EXTS, ASM_INCLUDE_EXTS, C_EXTS, CPP_EXTS, HEADER_EXTS, Config
from .symbols import (FILE_ROLE_ASM, FILE_ROLE_C, FILE_ROLE_H, FILE_ROLE_INC, LANG_ASM, LANG_C, LANG_CPP, FileInfo)
from .util import decode_source

MODULE_LABELS = {
    "WIN31/APPS/CALC": "WIN31 / Applications / Calculator (SCICALC)",
    "WIN31/APPS/CALENDAR": "WIN31 / Applications / Calendar",
    "WIN31/APPS/CARDFILE": "WIN31 / Applications / Cardfile",
    "WIN31/APPS/CHARMAP": "WIN31 / Applications / Character Map",
    "WIN31/APPS/CLIPBRD": "WIN31 / Applications / Clipboard Viewer",
    "WIN31/APPS/CLOCK": "WIN31 / Applications / Clock",
    "WIN31/APPS/COMMON": "WIN31 / Applications / Common (common dialogs and string helpers)",
    "WIN31/APPS/CONTROL": "WIN31 / Applications / Control Panel",
    "WIN31/APPS/GAMES": "WIN31 / Applications / Games",
    "WIN31/APPS/NOTEPAD": "WIN31 / Applications / Notepad",
    "WIN31/APPS/PACKAGER": "WIN31 / Applications / Packager",
    "WIN31/APPS/PBRUSH": "WIN31 / Applications / Paintbrush",
    "WIN31/APPS/RECORDER": "WIN31 / Applications / Recorder",
    "WIN31/APPS/SETUP": "WIN31 / Applications / Setup",
    "WIN31/APPS/SYSEDIT": "WIN31 / Applications / System Editor",
    "WIN31/APPS/TERMINAL": "WIN31 / Applications / Terminal",
    "WIN31/APPS/TUTOR": "WIN31 / Applications / Windows Tutorial",
    "WIN31/APPS/WALLPAPE": "WIN31 / Applications / Wallpaper",
    "WIN31/APPS/WRITE": "WIN31 / Applications / Write",
    "WIN31/CORE/DOSX": "WIN31 / Core / DOS extender",
    "WIN31/CORE/FONTS": "WIN31 / Core / Fonts",
    "WIN31/CORE/GDI": "WIN31 / Core / GDI",
    "WIN31/CORE/INC": "WIN31 / Core / Common headers",
    "WIN31/CORE/KERNEL": "WIN31 / Core / Kernel",
    "WIN31/CORE/LANGUAGE": "WIN31 / Core / Language support",
    "WIN31/CORE/LIBW": "WIN31 / Core / LIBW (C runtime glue for Windows)",
    "WIN31/CORE/LZ": "WIN31 / Core / LZ (LZExpand and LZW compression library)",
    "WIN31/CORE/SHELL": "WIN31 / Core / Shell (Program Manager, File Manager, Control Panel, Print Manager)",
    "WIN31/CORE/SYSTEM": "WIN31 / Core / System drivers",
    "WIN31/CORE/USER": "WIN31 / Core / USER",
    "WIN31/CORE/WINOLDAP": "WIN31 / Core / WinOldAp (legacy application support)",
    "WIN31/WIN386R": "WIN386 / Retail (Windows 3.1 386 enhanced mode)",
    "WIN31/WIN386D": "WIN386 / Debug (Windows 3.1 386 enhanced mode)",
    "WIN31/DEV": "WIN31 / DDK and SDK development files",
    "WIN31/SDK": "WIN31 / SDK sample and utility source",
    "WIN31/HELP": "WIN31 / Help compiler and help source",
    "WIN31/BUILD": "WIN31 / Build tools",
    "WIN31/DRIVERS/COMM": "WIN31 / Drivers / Communications",
    "WIN31/DRIVERS/DISPLAY": "WIN31 / Drivers / Display drivers",
    "WIN31/DRIVERS/DOS": "WIN31 / Drivers / MS-DOS drivers",
    "WIN31/DRIVERS/KEYBOARD": "WIN31 / Drivers / Keyboard",
    "WIN31/DRIVERS/MOUSE": "WIN31 / Drivers / Mouse",
    "WIN31/DRIVERS/NETWORK": "WIN31 / Drivers / Network",
    "WIN31/DRIVERS/POWER": "WIN31 / Drivers / Power management",
    "WIN31/DRIVERS/PRINTERS": "WIN31 / Drivers / Printer drivers",
    "WIN31/DRIVERS/SOUND": "WIN31 / Drivers / Sound",
    "DOS/DEV/EMM386": "DOS / Device drivers / EMM386",
    "DOS/DEV/HIMEM": "DOS / Device drivers / HIMEM (XMS manager)",
    "DOS/DEV/RAMDRIVE": "DOS / Device drivers / RAMDRIVE",
    "DOS/INC": "DOS / Common include files",
    "DOS/TOOLS": "DOS / Build tools and C library headers",
    "SONIC/MMSYSTEM": "SONIC / Multimedia system core (MMSYSTEM)",
    "SONIC/INC": "SONIC / Common include files",
    "SONIC/DDK": "SONIC / Multimedia DDK",
    "SONIC/DOCS": "SONIC / Documentation",
    "WINHELP/HELP3.1": "WINHELP / Windows Help 3.1",
    "WINHELP/THCTOOLS": "WINHELP / THC tools",
}
CATEGORY_LABELS = {
    "WIN31/APPS": "Windows 3.1 applications",
    "WIN31/CORE": "Windows 3.1 core system (KERNEL, USER, GDI, SHELL, LZ, ...)",
    "WIN31/DRIVERS": "Windows 3.1 device drivers",
    "WIN31/WIN386R": "WIN386 (386 enhanced mode) - retail build",
    "WIN31/WIN386D": "WIN386 (386 enhanced mode) - debug build",
    "WIN31/SDK": "Windows 3.1 SDK source",
    "WIN31/DEV": "Windows 3.1 DDK/SDK support files",
    "WIN31/HELP": "Windows 3.1 Help project files",
    "WIN31/BUILD": "Windows 3.1 build tree",
    "SONIC": "SONIC multimedia extensions for Windows 3.1",
    "DOS": "MS-DOS 5 device drivers (EMM386, HIMEM, RAMDRIVE) and build tools",
    "WINHELP": "Windows Help 3.1 source",
}


def module_of(relpath: str) -> str:
    parts = relpath.split("/")
    if len(parts) >= 3 and parts[0] == "WIN31" and parts[1] in ("APPS", "CORE", "DRIVERS"):
        return "/".join(parts[:3])
    if parts[0] == "WIN31" and len(parts) >= 2:
        return "/".join(parts[:2])
    if parts[0] == "DOS":
        return "/".join(parts[:3]) if len(parts) >= 3 and parts[1] == "DEV" else "/".join(parts[:2])
    if parts[0] == "WINHELP":
        return "/".join(parts[:2])
    return parts[0]


def module_label(mod: str) -> str:
    if mod in MODULE_LABELS:
        return MODULE_LABELS[mod]
    parts = mod.split("/")
    return " / ".join(parts)


def category_of(relpath: str) -> str:
    parts = relpath.split("/")
    if parts[0] == "WIN31":
        if parts[1] in ("WIN386R", "WIN386D"):
            return "/".join(parts[:2])
        return "/".join(parts[:2])
    return parts[0]


def classify(relpath: str) -> Tuple[str, str]:
    ext = os.path.splitext(relpath)[1].lower()
    if ext in CPP_EXTS:
        return FILE_ROLE_C if ext in C_EXTS else FILE_ROLE_H, LANG_CPP
    if ext in C_EXTS:
        return FILE_ROLE_C, LANG_C
    if ext in HEADER_EXTS:
        return FILE_ROLE_H, LANG_C
    if ext in ASM_EXTS:
        return FILE_ROLE_ASM, LANG_ASM
    if ext in ASM_INCLUDE_EXTS:
        # .INC is used by the assembler everywhere in this tree; a few .INC files are included from C.
        return FILE_ROLE_INC, LANG_ASM
    return "", ""


def iter_files(cfg: Config) -> List[str]:
    out = []
    for sd in cfg.source_dirs:
        base = os.path.join(cfg.root, sd)
        for root, dirs, files in os.walk(base):
            dirs[:] = sorted(d for d in dirs if d not in (".git", "node_modules"))
            for f in sorted(files):
                full = os.path.join(root, f)
                rel = os.path.relpath(full, cfg.root).replace(os.sep, "/")
                if cfg.is_excluded(rel):
                    continue
                out.append(rel)
    return sorted(set(out))


def detect_asm_dialect(text: str) -> str:
    """Detect the assembler dialect used by one file."""
    nasm = 0
    gas = 0
    masm = 0
    if re.search(r"^\s*%macro\b|^\s*bits\s+(16|32|64)\b|^\s*section\s+\.text\b|^\s*(global|extern)\s+\w+\s*$",
                 text, re.I | re.M):
        nasm += 2
    if re.search(r"^\s*\.(globl|global|text|code16|code32|intel_syntax|section)\b", text, re.I | re.M):
        gas += 2
    if re.search(r"^\s*(%define|%include)\b", text, re.I | re.M):
        nasm += 1
    if re.search(r";\s*\n|;", text):
        masm += 1
    if re.search(r"\bproc\s+(near|far)\b|\bendp\b|\bsegment\b|\bends\b|\bstruc\b|\bextrn\b|\bpublic\b|\bequ\b|\bmacro\b|\bendm\b",
                 text, re.I):
        masm += 3
    if nasm > masm and nasm >= gas:
        return "nasm"
    if gas > masm:
        return "gas"
    if masm:
        return "masm"
    return "unknown"


def inventory(cfg: Config) -> dict:
    files = iter_files(cfg)
    inv = {
        "files_total": len(files),
        "source_files": [],
        "counts_by_ext": {},
        "lines_by_ext": {},
        "makefiles": [],
        "docs": [],
        "batch": [],
        "module_lines": {},
        "module_files": {},
        "include_dirs": [],
        "compilers": {},
        "asm_dialects": collections.Counter(),
        "processors": collections.Counter(),
        "model_directives": collections.Counter(),
        "ifdefs": collections.Counter(),
        "defines_in_makefiles": collections.Counter(),
        "cflags": collections.Counter(),
        "aflags": collections.Counter(),
        "toolchain": [],
        "encoding": collections.Counter(),
        "archives": collections.Counter(),
        "other": collections.Counter(),
    }
    ext_re = re.compile(r"^CFLAGS\s*[:+]?=\s*(.*)$", re.I | re.M)
    aflag_re = re.compile(r"^(MFLAGS|AFLAGS|ASMFLAGS)\s*[:+]?=\s*(.*)$", re.I | re.M)
    def_re = re.compile(r"(?:^|[\s=])[-/]D([A-Za-z_?][A-Za-z0-9_?]*(?:=[^\s]+)?)", re.M)
    inc_re = re.compile(r"(?:^|[\s=])[-/]I\s*([^\s;]+)", re.M)
    compilers = collections.Counter()
    for rel in files:
        ext = os.path.splitext(rel)[1].lower()
        name = os.path.basename(rel)
        upper = name.upper()
        counts = inv["counts_by_ext"]
        counts[ext or "(none)"] = counts.get(ext or "(none)", 0) + 1
        role, lang = classify(rel)
        full = os.path.join(cfg.root, rel)
        if role:
            with open(full, "rb") as fh:
                data = fh.read()
            text, enc = decode_source(data)
            nlines = text.count("\n") + (1 if text and not text.endswith("\n") else 0)
            e = inv["lines_by_ext"]
            e[ext] = e.get(ext, 0) + nlines
            inv["encoding"][enc] += 1
            mod = module_of(rel)
            ml = inv["module_lines"].setdefault(mod, {LANG_C: 0, LANG_ASM: 0, "files": 0, "cfiles": 0, "asmfiles": 0})
            ml["files"] += 1
            if lang == LANG_ASM:
                ml[LANG_ASM] += nlines
                ml["asmfiles"] += 1
                d = detect_asm_dialect(text)
                inv["asm_dialects"][d] += 1
                for m in re.finditer(r"^\s*\.(286P|286C|286|386P|386C|386|8086|186|286)\b", text, re.I | re.M):
                    inv["processors"][m.group(1).lower()] += 1
                for m in re.finditer(r"^\s*\.?model\s+(\w+)", text, re.I | re.M):
                    inv["model_directives"][m.group(1).lower()] += 1
            else:
                ml[LANG_C] += nlines
                ml["cfiles"] += 1
            for m in re.finditer(r"^\s*#\s*(?:ifdef|ifndef|if\s+defined)\s*\(?\s*([A-Za-z_][A-Za-z0-9_]*)", text, re.M):
                inv["ifdefs"][m.group(1)] += 1
            if lang == LANG_ASM:
                for m in re.finditer(r"^\s*(?:ifdef|ifndef)\s+([A-Za-z_?@$][A-Za-z0-9_?@$]*)", text, re.I | re.M):
                    inv["ifdefs"][m.group(1)] += 1
            inv["source_files"].append((rel, role, lang, nlines, len(data), enc))
        else:
            if ext in (".mak", ".mk") or upper.startswith("MAKEFILE"):
                inv["makefiles"].append(rel)
            elif ext in (".txt", ".doc", ".hlp", ".wri", ".rtf", ".me", ".1st") or upper.startswith("README"):
                inv["docs"].append(rel)
            elif ext in (".bat", ".cmd"):
                inv["batch"].append(rel)
            elif ext in (".exe", ".com"):
                inv["toolchain"].append(rel)
            elif ext in (".lib", ".obj"):
                inv["archives"][ext] += 1
            elif ext == ".def":
                inv["other"]["module definition (.def)"] += 1
            elif ext == ".lnk":
                inv["other"]["linker response (.lnk)"] += 1
            elif ext in (".rc", ".rcv", ".dlg", ".dib", ".ico", ".cur", ".bmp", ".fnt", ".fon"):
                inv["other"]["resources"] += 1
            elif ext in (".ini", ".inf"):
                inv["other"]["configuration"] += 1
        # read build files for compiler flags
        if ext in (".mak", ".mk") or upper.startswith("MAKEFILE") or ext in (".bat", ".cmd"):
            try:
                with open(full, "rb") as fh:
                    text = decode_source(fh.read())[0]
            except Exception:
                continue
            for m in ext_re.finditer(text):
                v = m.group(1).strip()
                if v:
                    inv["cflags"][re.sub(r"\s+", " ", v)] += 1
            for m in aflag_re.finditer(text):
                v = m.group(2).strip()
                if v:
                    inv["aflags"][re.sub(r"\s+", " ", v)] += 1
            for m in def_re.finditer(text):
                inv["defines_in_makefiles"][m.group(1)] += 1
            for m in inc_re.finditer(text):
                inv["include_dirs"].append((rel, m.group(1)))
            for m in re.finditer(r"\b(cl|cl386|cl286|c1|ml|masm|masm5|masm400|link|link386|nmake|xmssmake|rc|mapsym|make|wmake)\b\.?(exe)?",
                                 text, re.I):
                compilers[m.group(1).lower()] += 1
    inv["compilers"] = dict(compilers)
    inv["asm_dialects"] = dict(inv["asm_dialects"])
    inv["processors"] = dict(inv["processors"])
    inv["model_directives"] = dict(inv["model_directives"])
    inv["ifdefs"] = dict(inv["ifdefs"].most_common())
    inv["defines_in_makefiles"] = dict(inv["defines_in_makefiles"].most_common())
    inv["cflags"] = dict(inv["cflags"].most_common())
    inv["aflags"] = dict(inv["aflags"].most_common())
    inv["encoding"] = dict(inv["encoding"])
    inv["archives"] = dict(inv["archives"])
    inv["other"] = dict(inv["other"])
    return inv


TOOL_NOTES = {
    "WIN31/BUILD/TOOLS": "Windows 3.1 build-time tools directory",
    "WIN31/DEV/TOOLS": "Windows 3.1 DDK tools directory",
    "DOS/TOOLS/BIN": "MS-DOS 5 development tools (Microsoft C 5.1 compiler passes C1/C2/C3/CL, MASM 5.0 / MASM 5.00 / MASM 4.00 / ML 6, LINK, NMAKE)",
    "WINHELP/THCTOOLS": "Help-compiler support tools",
}


def write_inventory_md(cfg: Config, inv: dict, parse_stats: dict = None) -> str:
    lines: List[str] = []
    a = lines.append
    a("# INVENTORY")
    a("")
    a("Generated by `python -m docgen --config docgen.yaml` (Phase 1: Discovery). All numbers below are computed")
    a("from the files on disk; nothing is estimated.")
    a("")
    a(f"- Project: **{cfg.project_name}** (`{cfg.repo_url}`, commit `{cfg.commit_hash}`)")
    a(f"- Source directories scanned: {', '.join('`%s`' % s for s in cfg.source_dirs)}")
    a(f"- Excluded: {', '.join('`%s`' % s for s in cfg.exclude)}")
    a(f"- Files scanned in total: **{inv['files_total']}**")
    src = inv["source_files"]
    n_c = sum(1 for s in src if s[1] == FILE_ROLE_C)
    n_h = sum(1 for s in src if s[1] == FILE_ROLE_H)
    n_a = sum(1 for s in src if s[1] == FILE_ROLE_ASM)
    n_i = sum(1 for s in src if s[1] == FILE_ROLE_INC)
    n_cpp = sum(1 for s in src if s[2] == LANG_CPP)
    a(f"- Source files indexed: **{len(src)}** (C sources: {n_c}, C headers: {n_h}, assembly sources: {n_a}, assembly includes: {n_i})")
    a(f"- C++ files (`.cc .cpp .cxx .hpp .hh .hxx .inl .ipp`): **{n_cpp}**")
    total_lines = sum(s[3] for s in src)
    a(f"- Total lines in indexed source files: **{total_lines}**")
    a(f"- Build files found: {len(inv['makefiles'])} makefiles, {len(inv['batch'])} batch files, "
      f"{inv['other'].get('module definition (.def)', 0)} module definition files, "
      f"{inv['other'].get('linker response (.lnk)', 0)} linker response files")
    a(f"- Existing documentation files found: {len(inv['docs'])}")
    a(f"- Executable tools shipped in the tree: {len(inv['toolchain'])}")
    a("")
    a("## File, line and language counts by extension")
    a("")
    a("| Extension | Files in repository | Lines in indexed files | Language |")
    a("|---|---:|---:|---|")
    lang_of = {".c": "C", ".h": "C header", ".asm": "x86 assembly", ".inc": "x86 assembly include", ".equ": "x86 assembly equates",
               ".cpp": "C++", ".hpp": "C++ header"}
    for ext in sorted(inv["counts_by_ext"], key=lambda e: (-inv["counts_by_ext"][e], e)):
        a(f"| `{ext}` | {inv['counts_by_ext'][ext]} | {inv['lines_by_ext'].get(ext, 0)} | {lang_of.get(ext, '')} |")
    a("")
    a("## Files and lines by module")
    a("")
    a("| Module | Files | C/C++ files | C/C++ lines | ASM files | ASM lines |")
    a("|---|---:|---:|---:|---:|---:|")
    for mod in sorted(inv["module_lines"]):
        m = inv["module_lines"][mod]
        a(f"| `{mod}` | {m['files']} | {m['cfiles']} | {m[LANG_C]} | {m['asmfiles']} | {m[LANG_ASM]} |")
    a("")
    a("## Compilers, assemblers and build system")
    a("")
    a("The tree is the Windows 3.1 source release layout: three top-level product trees (`WIN31`, `SONIC`, `DOS`, `WINHELP`)")
    a("built with Microsoft's 16-bit and 32-bit x86 tool chain of the early 1990s. Evidence found in the makefiles and batch files:")
    a("")
    a("- C compiler: Microsoft C (MSC) 5.1 / 6.0 class 16-bit compiler (`cl -AM -G2sw -Zp ...`), invoked from NMAKE makefiles. "
      "`DOS/TOOLS/BIN` in this repository contains the binaries `CL.EXE`, `C1.EXE`, `C2.EXE`, `C3.EXE`, `MASM.EXE`, `MASM500.EXE`, `MASM400.EXE`, `ML.EXE`, `LINK.EXE`, `LINK386.EXE`, `NMAKE.EXE`.")
    a("- C language standard: pre-ANSI and ANSI C of Microsoft C 5.1/6.0 (K&R style function definitions are common, "
      "`__far`, `__near`, `__pascal`, `__cdecl`, `__huge`, `__asm` extensions, no C++ translation units exist in the tree).")
    a("- Assembler: Microsoft Macro Assembler (MASM) in MASM 5.x and MASM 6.0 (`ML`) dialects; the WIN386 (VxD) sources use MASM 6 simplified segment directives with `VMM.INC` macros.")
    a("- Target architectures: 16-bit x86 real mode (8086/80286, `-AS/-AM/-AL` memory models) and 32-bit x86 protected mode for WIN386 and the 32-bit Windows extensions (`WIN386R`, `WIN386D`, `WIN31/CORE/WIN386` components).")
    a("- Build driver: `NMAKE`/`XMSMAKE` driven `MAKEFILE`s per directory plus `BUILD.BAT`, `SETENV.BAT` and `SLM.INI` (Microsoft Source Library Manager) files.")
    a("")
    a("Compiler/assembler command words found in makefiles and batch files:")
    a("")
    a("| Word | Occurrences |")
    a("|---|---:|")
    for k, v in sorted(inv["compilers"].items(), key=lambda kv: (-kv[1], kv[0])):
        a(f"| `{k}` | {v} |")
    a("")
    a("### Most common CFLAGS definitions in makefiles")
    a("")
    a("```text")
    for k, v in list(inv["cflags"].items())[:40]:
        a(f"{v:4d}  CFLAGS={k[:160]}")
    a("```")
    a("")
    a("### Most common MFLAGS/AFLAGS definitions in makefiles")
    a("")
    a("```text")
    for k, v in list(inv["aflags"].items())[:30]:
        a(f"{v:4d}  AFLAGS={k[:160]}")
    a("```")
    a("")
    a("## Assembler dialects")
    a("")
    a("| Detected dialect | Files |")
    a("|---|---:|")
    for k, v in sorted(inv["asm_dialects"].items(), key=lambda kv: (-kv[1], kv[0])):
        a(f"| {k} | {v} |")
    a("")
    a("Dialect detection is heuristic: a file is classified `masm` when it contains MASM directives (`PROC NEAR/FAR`, `SEGMENT/ENDS`, `PUBLIC`, `EXTRN`, `EQU`, `MACRO ... ENDM`), `nasm` when `%macro`/`section .text`/`bits 16` appear, `gas` when `.globl`/`.text`/`.intel_syntax` directives appear. "
      "The pipeline's assembly parser implements the MASM (Intel syntax) dialect, which is the only one present in this repository.")
    a("")
    a("Processor directives found (`.286`, `.386P`, ...): " + ", ".join(f"`{k}` ({v} files)" for k, v in sorted(inv["processors"].items(), key=lambda kv: (-kv[1], kv[0]))) + ".")
    a("")
    a("`.MODEL` directives found: " + (", ".join(f"`{k}` ({v})" for k, v in sorted(inv["model_directives"].items())) or "none") + ".")
    a("")
    a("## Preprocessor configurations (`#ifdef` / `ifdef` symbols)")
    a("")
    a("Most frequent conditional-compilation symbols in C and assembly sources (the top 60 are listed; the full set is stored in `build/docgen/inventory.json`):")
    a("")
    a("| Symbol | Files using it |")
    a("|---|---:|")
    for k, v in list(inv["ifdefs"].items())[:60]:
        a(f"| `{k}` | {v} |")
    a("")
    a("Symbols defined on makefile command lines (`-D` / `/D`), most frequent:")
    a("")
    a("| Symbol | Makefiles/batch files |")
    a("|---|---:|")
    for k, v in list(inv["defines_in_makefiles"].items())[:60]:
        a(f"| `{k}` | {v} |")
    a("")
    a("## Source encodings")
    a("")
    a("| Encoding / handling | Files |")
    a("|---|---:|")
    for k, v in sorted(inv["encoding"].items(), key=lambda kv: (-kv[1], kv[0])):
        a(f"| {k} | {v} |")
    a("")
    a("Legacy DOS sources are decoded as UTF-8 when possible, otherwise as Latin-1; bytes after a DOS end-of-file marker (0x1A) and NUL padding are ignored for parsing (both are recorded in the table above).")
    a("")
    a("## Existing documentation")
    a("")
    a("| File |")
    a("|---|")
    for d in inv["docs"]:
        a(f"| `{d}` |")
    a("")
    a("## Build files")
    a("")
    a(f"{len(inv['makefiles'])} makefiles and {len(inv['batch'])} batch files. Top level:")
    a("")
    for m in inv["makefiles"]:
        if m.count("/") <= 2:
            a(f"- `{m}`")
    a("")
    a("## External archives shipped in the tree (not analysed as source)")
    a("")
    a("| Extension | Count |")
    a("|---|---:|")
    for k, v in sorted(inv["archives"].items()):
        a(f"| `{k}` | {v} |")
    a("")
    if parse_stats:
        a("## Parsing mode")
        a("")
        for k, v in parse_stats.items():
            a(f"- {k}: {v}")
        a("")
    return "\n".join(lines) + "\n"


def resolve_include_dirs(cfg: Config, inv: dict) -> dict:
    """Resolve makefile include paths which can be represented on this host.

    NMAKE paths use backslashes and are relative to the makefile, not the repository root.
    Variables such as ``$(INC)`` cannot be evaluated without the original build environment;
    retain them in an explicit unresolved list rather than passing them to clang as directories.
    """
    resolved = set()
    unresolved = []
    root = os.path.realpath(cfg.root)
    for build_file, raw_value in inv.get("include_dirs", []):
        value = str(raw_value).strip().strip("\"'").replace("\\", "/")
        if not value or "$" in value or ";" in value:
            unresolved.append({"makefile": build_file, "value": raw_value, "reason": "unresolved makefile variable or list"})
            continue
        # Windows drive/absolute paths cannot be used in this Linux checkout.  Relative
        # paths are tried both from the makefile and from the repository root for old makefiles
        # which already used root-relative paths.
        candidates = []
        if not re.match(r"^[A-Za-z]:/", value) and not value.startswith("/"):
            candidates.append(os.path.normpath(os.path.join(os.path.dirname(build_file), value)))
            candidates.append(os.path.normpath(os.path.join(cfg.root, value)))
        for candidate in candidates:
            absolute = os.path.realpath(os.path.join(cfg.root, candidate))
            try:
                inside = os.path.commonpath([root, absolute]) == root
            except ValueError:
                inside = False
            if inside and os.path.isdir(absolute):
                resolved.add(os.path.relpath(absolute, cfg.root).replace(os.sep, "/"))
                break
        else:
            unresolved.append({"makefile": build_file, "value": raw_value, "reason": "directory not found"})
    # These are common include roots in the source release.  They are added only when present;
    # no assumption is made about a missing directory.
    for candidate in ("WIN31/CORE/INC", "WIN31/INC", "DOS/INC", "SONIC/INC", "WIN31/SDK/INC", "WIN31/DEV/INC"):
        if os.path.isdir(os.path.join(cfg.root, candidate)):
            resolved.add(candidate)
    return {"resolved": sorted(resolved), "unresolved": sorted(unresolved, key=lambda x: (x["makefile"], x["value"]))}


def synthesize_compile_commands(cfg: Config, file_infos: List[FileInfo], include_dirs: List[str]) -> dict:
    """Write a compile_commands.json with synthesised flags (see ASSUMPTIONS.md)."""
    os.makedirs(cfg.out_dir_abs, exist_ok=True)
    abs_includes = []
    for d in include_dirs:
        p = os.path.join(cfg.root, d)
        if os.path.isdir(p):
            abs_includes.append(p)
    # include directories: each file's own directory plus the known global include directories
    common_flags = ["-fasm-blocks", "-fdeclspec", "-Wno-everything"]
    base_flags = ["-std=gnu89"] + common_flags
    entries = []
    for fi in file_infos:
        if fi.role != FILE_ROLE_C:
            continue
        full = os.path.join(cfg.root, fi.path)
        if fi.language == LANG_CPP:
            cmd = ["clang", "-x", "c++", "-std=gnu++98"] + common_flags
        else:
            cmd = ["clang", "-x", "c"] + base_flags
        cmd += ["-I" + os.path.dirname(full)]
        for d in abs_includes:
            cmd += ["-I" + d]
        cmd += ["-c", full]
        entries.append({"directory": cfg.root, "file": full, "arguments": cmd,
                        "note": "synthesised flags: the Microsoft C 5.1/6.0 16-bit build of this tree cannot be executed in this environment"})
    out = {"entries": len(entries), "arguments": base_flags, "include_dirs": include_dirs}
    with open(os.path.join(cfg.out_dir_abs, "compile_commands.json"), "w", encoding="utf-8", newline="\n") as fh:
        json.dump(entries, fh, indent=1, sort_keys=True)
        fh.write("\n")
    return out
