"""Phase 5 - write the page set: functions, files, modules, types, indexes."""

from __future__ import annotations

import json
import os
import re
from collections import Counter, defaultdict

from . import render as R
from .util import (
    sha1,
    code_block,
    escape_mdx,
    escape_table,
    first_sentence,
    relpath,
    slugify,
    truncate,
    unique_slug,
)

PAGE_EXT = ".md"
FUNCTIONS_PER_INDEX_PAGE = 900


class PageSet:
    def __init__(self, cfg, inventory, build, refs):
        self.cfg = cfg
        self.inventory = inventory
        self.build = build
        self.refs = refs
        self.pages: list[dict] = []
        self.by_id = {s["id"]: s for s in build.symbols}
        self.file_entries = {sf.relpath: sf for sf in inventory.files}
        self.callers = defaultdict(list)
        self.callees = defaultdict(list)
        for edge in refs.edges:
            self.callers[edge.target_id].append(edge)
            if edge.source_id:
                self.callees[edge.source_id].append(edge)
        self.by_file = defaultdict(list)
        self.by_module = defaultdict(list)
        for symbol in build.symbols:
            self.by_file[symbol["file"]].append(symbol)
            self.by_module[symbol["module"]].append(symbol)
        self.types_by_file = defaultdict(list)
        for entry in build.types:
            self.types_by_file[entry["file"]].append(entry)
        self.globals_by_file = defaultdict(list)
        for entry in build.globals:
            self.globals_by_file[entry["file"]].append(entry)
        self.macros_by_file = defaultdict(list)
        for entry in build.macros:
            self.macros_by_file[entry["file"]].append(entry)
        self.prototypes_by_file = defaultdict(list)
        for entry in build.prototypes:
            self.prototypes_by_file[entry["file"]].append(entry)
        self.descriptions = _load_descriptions(cfg)
        self._titles: dict[str, str] = {}
        self._desc: dict[str, str] = {}
        self.module_of_area = self._module_tree()
        self.all_modules = self._all_module_paths()

    # -- helpers -------------------------------------------------------------

    def module_slug(self, module: str) -> str:
        return slugify(module.replace("/", "-"), 80)

    def function_slug(self, symbol: dict) -> str:
        base = symbol["qualified_name"] or symbol["name"]
        return "%s-%s" % (slugify(base), sha1(symbol["id"])[:8])

    def function_url(self, symbol: dict) -> str:
        return "/functions/%s/%s" % (self.module_slug(symbol["module"]), self.function_slug(symbol))

    def file_slug(self, relpath_: str) -> str:
        return "%s-%s" % (slugify(os.path.basename(relpath_)), sha1(relpath_)[:8])

    def file_url(self, relpath_: str) -> str:
        module = os.path.dirname(relpath_) or "."
        return "/files/%s/%s" % (self.module_slug(module), self.file_slug(relpath_))

    def module_url(self, module: str) -> str:
        return "/modules/%s" % self.module_slug(module)

    def type_url(self, entry: dict) -> str:
        return "/types/%s/%s" % (self.module_slug(entry["module"]),
                                 "%s-%s" % (slugify(entry["name"]), sha1(entry["id"])[:8]))

    def _all_module_paths(self) -> list[str]:
        """Every directory that contains a source file, plus all of its parents."""
        modules: set[str] = set()
        for entry in self.inventory.files:
            directory = os.path.dirname(entry.relpath)
            while directory and directory != ".":
                modules.add(directory)
                directory = os.path.dirname(directory)
            if not directory and "/" not in entry.relpath:
                modules.add(".")
        return sorted(modules)

    def _descendant_files(self, module: str) -> list[str]:
        if module == ".":
            return [f for f in self.file_entries if "/" not in f]
        prefix = module + "/"
        return [f for f in self.file_entries if f.startswith(prefix)]

    def _descendant_symbols(self, module: str) -> list[dict]:
        if module == ".":
            return [s for s in self.build.symbols if "/" not in s["file"]]
        prefix = module + "/"
        return [s for s in self.build.symbols if s["file"].startswith(prefix)]

    def _module_tree(self) -> dict:
        tree: dict[str, set] = defaultdict(set)
        for module in self.by_module:
            parts = module.split("/")
            for depth in range(1, len(parts) + 1):
                tree["/".join(parts[:depth])].add(module)
        return {k: sorted(v) for k, v in tree.items()}

    # -- unique titles and descriptions --------------------------------------

    def unique_title(self, base: str, disambiguator: str, limit: int = 70) -> str:
        """Front-matter titles must be unique across the site."""
        title = truncate(base, limit)
        if title not in self._titles:
            self._titles[title] = disambiguator
            return title
        candidate = truncate("%s (%s)" % (base, disambiguator), limit + 20)
        counter = 2
        while candidate in self._titles:
            candidate = truncate("%s (%s %d)" % (base, disambiguator, counter), limit + 20)
            counter += 1
        self._titles[candidate] = disambiguator
        return candidate

    def unique_description(self, summary: str, name: str, disambiguator: str) -> str:
        """Descriptions must be 120-160 characters and unique across the site."""
        text = R.page_description(summary, name)
        if text not in self._desc:
            self._desc[text] = disambiguator
            return text
        base = text.rstrip(".")
        for attempt in (", in %s." % disambiguator,
                        " (at %s)." % disambiguator,
                        " [%s]." % sha1(disambiguator)[:8]):
            # shorten the base first: truncating afterwards would cut the part that
            # makes the description unique
            candidate = truncate(base, 160 - len(attempt))
            candidate = (candidate + attempt).strip()
            if len(candidate) < 120:
                filler = ", reference page generated from the source tree"
                candidate = truncate(candidate[:-1] + filler, 160 - len(attempt)) + attempt
            if candidate not in self._desc:
                self._desc[candidate] = disambiguator
                return candidate
        candidate = truncate("%s %s." % (base, sha1(disambiguator)[:12]), 160)
        self._desc[candidate] = disambiguator
        return candidate

    def _write(self, rel_path: str, content: str, meta: dict) -> None:
        path = os.path.join(self.cfg.docs_path, rel_path)
        os.makedirs(os.path.dirname(path), exist_ok=True)
        with open(path, "w", encoding="utf-8") as fh:
            fh.write(content)
        self.pages.append(
            {
                "path": rel_path,
                "slug": meta.get("slug", ""),
                "title": meta.get("title", ""),
                "description": meta.get("description", ""),
                "kind": meta.get("kind", "page"),
                "symbol_id": meta.get("symbol_id", ""),
            }
        )

    def _category(self, directory: str, label: str, position: int) -> None:
        path = os.path.join(self.cfg.docs_path, directory, "_category_.json")
        os.makedirs(os.path.dirname(path), exist_ok=True)
        payload = {"label": label, "position": position, "link": None}
        with open(path, "w", encoding="utf-8") as fh:
            json.dump(payload, fh, indent=1, sort_keys=True)
            fh.write("\n")

    # -- function pages ------------------------------------------------------

    def write_functions(self) -> None:
        for symbol in self.build.symbols:
            self.write_function(symbol)
        modules = sorted({s["module"] for s in self.build.symbols})
        for position, module in enumerate(modules, start=1):
            self._category(
                "functions/%s" % self.module_slug(module),
                module.split("/")[-1] or module,
                position,
            )

    def write_function(self, symbol: dict) -> None:
        description = self.descriptions.get(symbol["id"], {})
        summary = R.summary_line(description, symbol)
        title = self.unique_title(
            R.page_title(symbol["name"], symbol["module"], self.cfg.project_name),
            os.path.basename(symbol["file"]))
        page_desc = self.unique_description(
            description.get("summary", ""), symbol["name"],
            "%s line %d" % (symbol["file"], symbol["start_line"]))
        slug = self.function_url(symbol)
        keywords = R.keywords_for(symbol, self.cfg.project_name)
        language = symbol["language"]
        body: list[str] = []

        body.append(R.front_matter({
            "title": title,
            "description": page_desc,
            "keywords": keywords,
            "slug": slug,
            "sidebar_label": R.sidebar_label(symbol["qualified_name"] or symbol["name"]),
            "kind": "function",
        }))

        trail = [
            ("Home", "/"),
            ("Functions", "/index/functions"),
            (symbol["module"], self.module_url(symbol["module"])),
            (symbol["name"], slug),
        ]
        body.append(R.jsonld([
            R.article_ld(self.cfg, title, page_desc, slug, keywords),
            R.breadcrumb_ld(self.cfg, trail),
            {
                "@context": "https://schema.org",
                "@type": "SoftwareSourceCode",
                "name": symbol["qualified_name"],
                "codeSampleType": "function definition",
                "programmingLanguage": R.LANG_LABEL.get(language, language),
                "codeRepository": self.cfg.repo_url,
                "targetProduct": {"@type": "SoftwareApplication", "name": self.cfg.project_name},
            },
        ]))

        body.append("# %s\n" % escape_mdx(symbol["qualified_name"]))
        body.append("%s\n" % summary)

        # 2. metadata
        meta_rows = [
            ["Language", R.LANG_LABEL.get(language, language)],
            ["File", R.repo_link(self.cfg, symbol["file"], symbol["start_line"])],
            ["Lines", "%d-%d" % (symbol["start_line"], symbol["end_line"])],
            ["Module", R.link(symbol["module"], self.module_url(symbol["module"]))],
            ["Kind", symbol["kind"].replace("_", " ")],
            ["Linkage", symbol["linkage"]],
        ]
        if symbol.get("dialect"):
            meta_rows.append(["Assembler dialect", symbol["dialect"]])
        conditions = symbol.get("conditions") or []
        meta_rows.append([
            "Build conditions",
            "; ".join(conditions) if conditions else "none recorded (always compiled)",
        ])
        meta_rows.append(["Parser", symbol.get("parser", "heuristic")])
        body.append(R.heading("Metadata", 2))
        body.append(R.table(["Property", "Value"], meta_rows))

        # 3. signature + definition
        body.append(R.heading("Signature", 2))
        signature = symbol.get("signature") or symbol["name"]
        body.append(code_block(signature, R.FENCE_LANG.get(language, "c")))
        body.append(R.heading("Full definition", 2))
        body.append(R.definition_block(self.cfg, symbol, language))

        # 4. description
        body.append(R.heading("Description", 2))
        if description.get("detailed"):
            body.append("%s\n" % _prose(description["detailed"]))
        for item in description.get("behavior", []) or []:
            body.append("- %s" % _prose(item))
        body.append("")

        params = description.get("params") or []
        body.append(R.heading("Parameters", 3))
        if params:
            rows = [[
                "`%s`" % (p.get("name") or "(unnamed)"),
                "`%s`" % (p.get("type") or "unspecified"),
                _prose(p.get("text", "")),
            ] for p in params]
            body.append(R.table(["Name", "Type", "What the code shows"], rows))
        else:
            body.append("This definition takes no parameters.\n")

        body.append(R.heading("Returns", 3))
        body.append("%s\n" % _prose(description.get("returns", "")))
        body.append(R.heading("Side effects", 3))
        for item in description.get("side_effects", []) or []:
            body.append("- %s" % _prose(item))
        body.append("")
        body.append(R.heading("Errors", 3))
        body.append("%s\n" % _prose(description.get("errors", "")))
        body.append(R.heading("Memory ownership", 3))
        body.append("%s\n" % _prose(description.get("ownership", "")))
        body.append(R.heading("Thread and interrupt safety", 3))
        body.append("%s\n" % _prose(description.get("thread_safety", "")))
        body.append(R.heading("Complexity", 3))
        body.append("%s\n" % _prose(description.get("complexity", "")))
        if description.get("asm"):
            body.append(R.heading("Calling convention and registers", 3))
            asm = description["asm"]
            body.append(R.table(
                ["Property", "Value"],
                [
                    ["Convention", _prose(str(asm.get("convention", "")))],
                    ["Attributes", escape_table(", ".join(asm.get("attributes", []) or [])) or "none"],
                    ["Registers referenced", escape_table(", ".join(asm.get("registers", []) or [])) or "none recorded"],
                    ["Push / pop", "%s / %s" % (asm.get("pushes", 0), asm.get("pops", 0))],
                    ["Stack adjustment", escape_table(", ".join(asm.get("stack_adjust", []) or [])) or "none"],
                ],
            ))
        body.append(R.heading("Notes", 3))
        body.append("%s\n" % _provenance_note(description))

        # 5. used by
        callers = sorted(self.callers.get(symbol["id"], []), key=lambda e: (e.file, e.line))
        body.append(R.heading("Used by", 2))
        if callers:
            rows = []
            for edge in callers:
                caller = self.by_id.get(edge.source_id)
                caller_link = R.link(caller["qualified_name"], self.function_url(caller)) if caller else "import (assembly)"
                rows.append([
                    caller_link,
                    R.link(edge.file, self.file_url(edge.file)) if edge.file in self.file_entries else escape_table(edge.file),
                    str(edge.line),
                    edge.use_type,
                    edge.confidence + (" (ambiguous name)" if edge.resolution == "ambiguous" else ""),
                ])
            body.append(R.table(["Caller", "File", "Line", "Use type", "Confidence"], rows))
        else:
            body.append(
                "No references found. This does not mean the function is dead code: the "
                "call may be made through a function pointer, an interrupt vector, a "
                "far call resolved at link time, or from code outside the scanned tree.\n"
            )

        # 6. usage examples
        body.append(R.heading("Usage examples", 2))
        if callers:
            visible = callers[:20]
            hidden = callers[20:]
            for edge in visible:
                body.append(R.use_example(self.cfg, self.cfg.root, edge.file, edge.line,
                                          self._language_of(edge.file)))
                body.append("")
            if hidden:
                inner = []
                for edge in hidden:
                    inner.append(R.use_example(self.cfg, self.cfg.root, edge.file, edge.line,
                                               self._language_of(edge.file)))
                    inner.append("")
                body.append(R.details("%d further use sites" % len(hidden), "\n".join(inner)))
        else:
            body.append("No call site exists in the scanned tree.\n")

        # 7. calls
        body.append(R.heading("Calls", 2))
        calls = sorted(
            [e for e in self.callees.get(symbol["id"], []) if e.use_type in {"call", "tail-call"}],
            key=lambda e: (e.line, e.target_id),
        )
        if calls:
            rows = []
            for edge in calls:
                target = self.by_id.get(edge.target_id)
                if target is None:
                    continue
                rows.append([
                    R.link(target["qualified_name"], self.function_url(target)),
                    R.link(target["module"], self.module_url(target["module"])),
                    str(edge.line),
                    edge.use_type,
                    edge.confidence,
                ])
            body.append(R.table(["Callee", "Module", "Line", "Use type", "Confidence"], rows))
        else:
            body.append("No call to another indexed function was detected in the body.\n")

        # 8. related
        body.append(R.heading("Related functions", 2))
        siblings = [
            s for s in self.by_file.get(symbol["file"], [])
            if s["id"] != symbol["id"]
        ]
        if symbol.get("class_name"):
            class_mates = [s for s in self.build.symbols if s.get("class_name") == symbol["class_name"]]
            for mate in class_mates:
                if mate["id"] != symbol["id"] and mate not in siblings:
                    siblings.append(mate)
        if siblings:
            items = ["%s — %s" % (R.link(s["qualified_name"], self.function_url(s)),
                                  escape_mdx(s["file"])) for s in siblings[:16]]
            body.append(R.bullet_list(items))
            if len(siblings) > 16:
                body.append("There are %d more functions in %s.\n" % (
                    len(siblings) - 16, R.link(symbol["file"], self.file_url(symbol["file"]))))
        else:
            body.append("No other function shares this file.\n")
        body.append("Back to the %s module or the %s.\n" % (
            R.link(symbol["module"], self.module_url(symbol["module"])),
            R.link("A to Z function index", "/index/functions"),
        ))

        self._write("functions/%s/%s%s" % (
            self.module_slug(symbol["module"]), self.function_slug(symbol), PAGE_EXT),
            "\n".join(body), {"slug": slug, "title": title, "description": page_desc,
                              "kind": "function", "symbol_id": symbol["id"]})

    def _language_of(self, relpath_: str) -> str:
        entry = self.file_entries.get(relpath_)
        if entry is not None:
            return entry.language
        ext = relpath_.rsplit(".", 1)[-1].lower()
        return "asm" if ext in {"asm", "a", "inc", "s"} else "c"

    # -- file pages ----------------------------------------------------------

    def write_files(self) -> None:
        for sf in self.inventory.files:
            self.write_file_page(sf)

    def write_file_page(self, sf) -> None:
        symbols = sorted(self.by_file.get(sf.relpath, []), key=lambda s: s["start_line"])
        title = self.unique_title(
            R.page_title(os.path.basename(sf.relpath), sf.module, self.cfg.project_name),
            sf.relpath)
        slug = self.file_url(sf.relpath)
        summary = "%s file %s in module %s, %d lines." % (
            R.LANG_LABEL.get(sf.language, sf.language), sf.relpath, sf.module, sf.lines)
        page_desc = self.unique_description(summary, os.path.basename(sf.relpath), sf.relpath)
        keywords = [os.path.basename(sf.relpath), sf.module, self.cfg.project_name, "source file"]
        body = [R.front_matter({
            "title": title,
            "description": page_desc,
            "keywords": keywords,
            "slug": slug,
            "sidebar_label": R.sidebar_label(os.path.basename(sf.relpath)),
            "kind": "file",
        })]
        trail = [("Home", "/"), ("Files", "/index/files"), (sf.module, self.module_url(sf.module)),
                 (os.path.basename(sf.relpath), slug)]
        body.append(R.jsonld([
            R.article_ld(self.cfg, title, page_desc, slug, keywords),
            R.breadcrumb_ld(self.cfg, trail),
        ]))
        body.append("# %s\n" % escape_mdx(sf.relpath))
        body.append("%s\n" % escape_mdx(summary))
        body.append(R.table(["Property", "Value"], [
            ["Language", R.LANG_LABEL.get(sf.language, sf.language)],
            ["Lines", str(sf.lines)],
            ["Bytes", str(sf.size)],
            ["Module", R.link(sf.module, self.module_url(sf.module))],
            ["Dialect", sf.dialect or "n/a"],
            ["Functions defined here", str(len(symbols))],
            ["Link to source", R.repo_link(self.cfg, sf.relpath)],
        ]))
        body.append(R.heading("Functions in this file", 2))
        if symbols:
            rows = []
            for symbol in symbols:
                rows.append([
                    R.link(symbol["qualified_name"], self.function_url(symbol)),
                    str(symbol["start_line"]),
                    symbol["kind"].replace("_", " "),
                    escape_table(symbol["linkage"]),
                ])
            body.append(R.table(["Function", "Line", "Kind", "Linkage"], rows))
        else:
            body.append("This file defines no function.\n")

        types = self.types_by_file.get(sf.relpath, [])
        if types:
            body.append(R.heading("Types declared here", 2))
            rows = [[R.link(t["name"], self.type_url(t)), t["kind"], str(t["line"]), str(t["members"])] for t in types]
            body.append(R.table(["Name", "Kind", "Line", "Members detected"], rows))

        globals_here = self.globals_by_file.get(sf.relpath, [])
        if globals_here:
            body.append(R.heading("Globals declared here", 2))
            rows = [["`%s`" % g["name"], str(g["line"]), escape_table(g["decl"])] for g in globals_here[:200]]
            body.append(R.table(["Name", "Line", "Declaration"], rows))
            if len(globals_here) > 200:
                body.append("Only the first 200 of %d globals are listed here.\n" % len(globals_here))

        macros_here = self.macros_by_file.get(sf.relpath, [])
        if macros_here:
            body.append(R.heading("Function-like macros", 2))
            rows = [["`%s`" % m["name"], "(%s)" % ", ".join(m["params"]), str(m["line"])] for m in macros_here[:200]]
            body.append(R.table(["Macro", "Parameters", "Line"], rows))
            if len(macros_here) > 200:
                body.append("Only the first 200 of %d macros are listed here.\n" % len(macros_here))

        protos = self.prototypes_by_file.get(sf.relpath, [])
        if protos:
            body.append(R.heading("Declarations without a definition in this file", 2))
            body.append(
                "These are prototypes (or extern declarations). Where the definition lives "
                "in the same tree, the name links to its page; otherwise the entry is marked "
                "**external**.\n"
            )
            rows = []
            for proto in protos[:250]:
                target = self._find_definition(proto["name"])
                if target:
                    rows.append([R.link(proto["name"], self.function_url(target)), "defined in tree", str(proto["line"])])
                else:
                    rows.append(["`%s`" % proto["name"], "external", str(proto["line"])])
            body.append(R.table(["Name", "Status", "Line"], rows))
            if len(protos) > 250:
                body.append("Only the first 250 of %d declarations are listed here.\n" % len(protos))
        self._write("files/%s/%s%s" % (self.module_slug(sf.module), self.file_slug(sf.relpath), PAGE_EXT),
                    "\n".join(body), {"slug": slug, "title": title, "description": page_desc, "kind": "file"})

    def _find_definition(self, name: str):
        if not hasattr(self, "_definition_by_name"):
            self._definition_by_name = {}
            for symbol in self.build.symbols:
                self._definition_by_name.setdefault(symbol["name"], symbol)
        return self._definition_by_name.get(name)

    # -- module pages --------------------------------------------------------

    def write_modules(self) -> None:
        for module in self.all_modules:
            self.write_module_page(module)
        # category labels for the three page families
        for index, (directory, label) in enumerate(
            [("functions", "Functions"), ("files", "Source files"), ("modules", "Modules"), ("types", "Types")]
        ):
            self._category(directory, label, index + 2)

    def write_module_page(self, module: str) -> None:
        symbols = sorted(self._descendant_symbols(module), key=lambda s: (s["file"], s["start_line"]))
        files = sorted(self._descendant_files(module))
        languages = sorted({self.file_entries[f].language for f in files}) if files else []
        slug = self.module_url(module)
        title = self.unique_title(
            R.page_title(module.split("/")[-1] or module, module, self.cfg.project_name), module)
        summary = "Module %s holds %d functions across %d source files." % (
            module, len(symbols), len(files))
        page_desc = self.unique_description(summary, module, module)
        keywords = [module, self.cfg.project_name] + module.split("/")
        body = [R.front_matter({
            "title": title,
            "description": page_desc,
            "keywords": keywords[:10],
            "slug": slug,
            "sidebar_label": R.sidebar_label(module.split("/")[-1] or module),
            "kind": "module",
        })]
        body.append(R.jsonld([
            R.article_ld(self.cfg, title, page_desc, slug, keywords),
            R.breadcrumb_ld(self.cfg, [("Home", "/"), ("Modules", "/index/modules"), (module, slug)]),
        ]))
        body.append("# %s\n" % escape_mdx(module))
        body.append("%s\n" % escape_mdx(summary))
        body.append(R.table(["Property", "Value"], [
            ["Functions", str(len(symbols))],
            ["Files", str(len(files))],
            ["Languages", ", ".join(R.LANG_LABEL.get(l, l) for l in languages)],
            ["Types", str(len([t for t in self.build.types if _under(t["file"], module)]))],
            ["Globals", str(len([g for g in self.build.globals if _under(g["file"], module)]))],
            ["Macros", str(len([m for m in self.build.macros if _under(m["file"], module)]))],
        ]))
        prefix = "" if module == "." else module + "/"
        children = sorted({
            prefix + m[len(prefix):].split("/")[0]
            for m in self.all_modules
            if m.startswith(prefix) and m != module and "/" in m[len(prefix):]
        })
        if children:
            body.append(R.heading("Sub-modules", 2))
            body.append(R.bullet_list([
                R.link(child, self.module_url(child)) for child in children
            ]))
        body.append(R.heading("Files", 2))
        rows = [[R.link(f, self.file_url(f)), str(len(self.by_file.get(f, [])))] for f in files]
        body.append(R.table(["File", "Functions"], rows))
        body.append(R.heading("Functions", 2))
        rows = [[R.link(s["qualified_name"], self.function_url(s)), str(s["start_line"]),
                 s["kind"].replace("_", " ")] for s in symbols[:600]]
        body.append(R.table(["Function", "Line", "Kind"], rows))
        if len(symbols) > 600:
            body.append("Only the first 600 of %d functions are listed here; the rest are in the "
                        "per-file pages and the A to Z index.\n" % len(symbols))
        self._write("modules/%s%s" % (self.module_slug(module), PAGE_EXT), "\n".join(body),
                    {"slug": slug, "title": title, "description": page_desc, "kind": "module"})

    # -- type pages ----------------------------------------------------------

    def write_types(self) -> None:
        for entry in self.build.types:
            self.write_type_page(entry)
        modules = sorted({t["module"] for t in self.build.types})
        for position, module in enumerate(modules, start=1):
            self._category("types/%s" % self.module_slug(module), module.split("/")[-1], position)

    def write_type_page(self, entry: dict) -> None:
        slug = self.type_url(entry)
        title = self.unique_title(
            R.page_title(entry["name"], entry["module"], self.cfg.project_name), entry["file"])
        summary = "%s %s declared in %s, line %d." % (
            entry["kind"], entry["name"], entry["file"], entry["line"])
        page_desc = self.unique_description(summary, entry["name"],
                                            "%s line %d" % (entry["file"], entry["line"]))
        keywords = [entry["name"], entry["kind"], entry["module"], self.cfg.project_name]
        body = [R.front_matter({
            "title": title,
            "description": page_desc,
            "keywords": keywords,
            "slug": slug,
            "sidebar_label": R.sidebar_label(entry["name"]),
            "kind": entry["kind"],
        })]
        body.append(R.jsonld([
            R.article_ld(self.cfg, title, page_desc, slug, keywords),
            R.breadcrumb_ld(self.cfg, [("Home", "/"), ("Types", "/index/types"),
                                       (entry["module"], self.module_url(entry["module"])),
                                       (entry["name"], slug)]),
        ]))
        body.append("# %s\n" % escape_mdx(entry["name"]))
        body.append("%s\n" % escape_mdx(summary))
        body.append(R.table(["Property", "Value"], [
            ["Kind", entry["kind"]],
            ["File", R.repo_link(self.cfg, entry["file"], entry["line"])],
            ["Lines", "%d-%d" % (entry["line"], entry["end_line"])],
            ["Module", R.link(entry["module"], self.module_url(entry["module"]))],
            ["Members detected", str(entry["members"])],
        ]))
        body.append(R.heading("Declaration", 2))
        body.append(R.code_range(self.cfg, entry["file"], entry["line"], entry["end_line"],
                                 self._language_of(entry["file"])))
        body.append(R.heading("Where it is used", 2))
        used = self._type_usage(entry)
        if used:
            body.append(R.bullet_list([R.link(s["qualified_name"], self.function_url(s)) for s in used[:20]]))
        else:
            body.append("No function in the indexed tree mentions this name in its body.\n")
        self._write("types/%s/%s%s" % (self.module_slug(entry["module"]),
                                       "%s-%s" % (slugify(entry["name"]), sha1(entry["id"])[:8]), PAGE_EXT),
                    "\n".join(body), {"slug": slug, "title": title, "description": page_desc,
                                      "kind": "type"})

    def _usage_map(self) -> dict[str, list[str]]:
        """identifier -> symbol ids whose body mentions it (built once)."""
        if getattr(self, "_usage_cache", None) is not None:
            return self._usage_cache
        usage: dict[str, list[str]] = defaultdict(list)
        token_re = re.compile(r"[A-Za-z_]\w*")
        for symbol in self.build.symbols:
            text = _cache_text(self.cfg.root, symbol["file"])
            if not text:
                continue
            body = "\n".join(text.split("\n")[symbol["start_line"] - 1: symbol["end_line"]])
            for token in set(token_re.findall(body)):
                bucket = usage[token]
                if len(bucket) < 60:
                    bucket.append(symbol["id"])
        self._usage_cache = usage
        return usage

    def _type_usage(self, entry: dict) -> list[dict]:
        ids = self._usage_map().get(entry["name"], [])
        return [self.by_id[i] for i in ids if i in self.by_id]

    # -- top level pages -----------------------------------------------------

    def write_overview(self) -> None:
        self.write_home()
        self.write_architecture()
        self.write_getting_started()
        self.write_build_guide()
        self.write_methodology()
        self.write_indexes()
        self.write_coverage()
        self._category("overview", "Overview", 1)
        self._category("index", "Indexes", 6)

    def write_home(self) -> None:
        title = self.unique_title("%s developer reference" % self.cfg.project_name, "home")
        page_desc = self.unique_description(
            "Complete function-level reference generated from the source tree: %d functions, "
            "%d files." % (len(self.build.functions), len(self.inventory.files)),
            self.cfg.project_name, "home")
        slug = "/"
        stats = self._stats()
        body = [R.front_matter({
            "title": title,
            "description": page_desc,
            "keywords": [self.cfg.project_name, "source documentation", "C", "C++", "assembly"],
            "slug": slug,
            "sidebar_label": "Home",
            "sidebar_position": 1,
            "kind": "home",
        })]
        body.append(R.jsonld([
            R.article_ld(self.cfg, title, page_desc, slug, [self.cfg.project_name]),
            {"@context": "https://schema.org", "@type": "WebSite",
             "name": self.cfg.project_name, "url": self.cfg.site_url + self.cfg.base_url},
        ]))
        body.append("# %s\n" % escape_mdx(self.cfg.project_name))
        body.append(
            "This site documents every function, assembly entry point, file, module and "
            "type in the source tree. Every statement about a function is derived from its "
            "code, its comments or the references to it; anything the pipeline could only "
            "infer is labelled **Inferred**.\n"
        )
        body.append(R.table(["Metric", "Value"], [
            ["Source files", "%d" % stats["files"]],
            ["Source lines", "%d" % stats["lines"]],
            ["Functions and entry points", "%d" % stats["functions"]],
            ["C and C++ functions", "%d" % stats["c_functions"]],
            ["Assembly entry points", "%d" % stats["asm_functions"]],
            ["Types", "%d" % stats["types"]],
            ["Globals", "%d" % stats["globals"]],
            ["Function-like macros", "%d" % stats["macros"]],
            ["Confirmed references", "%d" % stats["confirmed"]],
            ["Possible (indirect) references", "%d" % stats["possible"]],
        ]))
        body.append(R.heading("Start here", 2))
        body.append(R.bullet_list([
            R.link("Architecture overview", "/overview/architecture"),
            R.link("Getting started", "/overview/getting-started"),
            R.link("Build guide", "/overview/build"),
            R.link("A to Z function index", "/index/functions"),
            R.link("Module index", "/index/modules"),
            R.link("Coverage report", "/coverage"),
            R.link("Method and assumptions", "/overview/methodology"),
        ]))
        body.append(R.heading("Browse by area", 2))
        rows = []
        for area in sorted({f.split("/")[0] for f in self.file_entries if "/" in f}):
            count = sum(1 for f in self.file_entries if f.startswith(area + "/"))
            funcs = sum(1 for s in self.build.symbols if s["file"].startswith(area + "/"))
            rows.append([R.link(area, self.module_url(area)), str(count), str(funcs)])
        body.append(R.table(["Area", "Files", "Functions"], rows))
        self._write("index%s" % PAGE_EXT, "\n".join(body),
                    {"slug": slug, "title": title, "description": page_desc, "kind": "home"})

    def write_architecture(self) -> None:
        slug = "/overview/architecture"
        title = self.unique_title("%s architecture overview" % self.cfg.project_name, "architecture")
        summary = ("How the tree is organised: top-level areas, modules and the call "
                   "relationships the pipeline measured between them.")
        page_desc = self.unique_description(summary, "architecture", "architecture")
        keywords = [self.cfg.project_name, "architecture", "module map", "call graph"]
        body = [R.front_matter({"title": title, "description": page_desc,
                                "keywords": keywords, "slug": slug,
                                "sidebar_label": "Architecture",
                                "sidebar_position": 2, "kind": "overview"})]
        body.append(R.jsonld([R.article_ld(self.cfg, title, page_desc, slug, keywords)]))
        body.append("# %s\n" % escape_mdx(title))
        body.append("%s\n" % escape_mdx(summary))

        body.append(R.heading("Top-level areas", 2))
        areas = Counter()
        area_funcs = Counter()
        for sf in self.inventory.files:
            area = sf.relpath.split("/")[0] if "/" in sf.relpath else sf.relpath
            areas[area] += sf.lines
            area_funcs[area] += len(self.by_file.get(sf.relpath, []))
        rows = [[R.link(a, self.module_url(a)), str(n), str(area_funcs[a])] for a, n in sorted(areas.items(), key=lambda kv: -kv[1])]
        body.append(R.table(["Area", "Lines", "Functions"], rows))

        body.append(R.heading("Module call graph", 2))
        body.append(
            "Edges are calls the pipeline resolved between functions in different modules. "
            "Only the %d strongest relationships are drawn so the diagram stays readable; "
            "the full edge list is in `tools/docgen/state/references.json`.\n" % 40
        )
        body.append(self._module_mermaid())
        body.append(R.heading("Largest modules", 2))
        rows = []
        for module, symbols in sorted(self.by_module.items(), key=lambda kv: -len(kv[1]))[:25]:
            rows.append([R.link(module, self.module_url(module)), str(len(symbols)),
                         str(len({s["file"] for s in symbols}))])
        body.append(R.table(["Module", "Functions", "Files"], rows))
        self._write("overview/architecture%s" % PAGE_EXT, "\n".join(body),
                    {"slug": slug, "title": title, "description": page_desc, "kind": "overview"})

    def _module_mermaid(self) -> str:
        weights = Counter()
        for edge in self.refs.edges:
            source = self.by_id.get(edge.source_id)
            target = self.by_id.get(edge.target_id)
            if not source or not target:
                continue
            a = "/".join(source["module"].split("/")[:3])
            b = "/".join(target["module"].split("/")[:3])
            if a == b:
                continue
            weights[(a, b)] += 1
        top = weights.most_common(40)
        nodes: list[str] = []
        index: dict[str, str] = {}
        for (a, b), _count in top:
            for name in (a, b):
                if name not in index:
                    index[name] = "m%d" % len(index)
                    nodes.append('    %s["%s"]' % (index[name], name.replace('"', "")))
        edges = ["    %s -->|%d| %s" % (index[a], count, index[b]) for (a, b), count in top]
        lines = ["```mermaid", "graph LR"] + nodes + edges + ["```", ""]
        return "\n".join(lines)

    def write_getting_started(self) -> None:
        slug = "/overview/getting-started"
        title = self.unique_title("Getting started with the %s source" % self.cfg.project_name, "getting-started")
        summary = ("Orientation for a new reader: what the areas do, where to start "
                   "reading, and how to use this reference.")
        page_desc = self.unique_description(summary, "getting started", "getting-started")
        keywords = [self.cfg.project_name, "getting started", "orientation"]
        body = [R.front_matter({"title": title, "description": page_desc,
                                "keywords": keywords, "slug": slug,
                                "sidebar_label": "Getting started",
                                "sidebar_position": 3, "kind": "overview"})]
        body.append(R.jsonld([R.article_ld(self.cfg, title, page_desc, slug, keywords)]))
        body.append("# %s\n" % escape_mdx(title))
        body.append("%s\n" % escape_mdx(summary))
        areas = self._area_table()
        body.append(R.heading("The areas at a glance", 2))
        body.append(R.table(["Area", "What the source contains", "Files"], areas))
        body.append(R.heading("How to read a function page", 2))
        body.append(R.bullet_list([
            "The **Metadata** table gives the language, the file and line range with a link "
            "to the original source at the documented commit, the module and the build conditions.",
            "**Signature** and **Full definition** are extracted verbatim from disk.",
            "**Description** shows the comment that ships with the source when there is one; "
            "anything derived by the pipeline is labelled **Inferred**.",
            "**Used by** lists every reference the pipeline found, with use type and confidence. "
            "An empty table never proves dead code.",
            "**Usage examples** show the call site with five lines of context and the exact "
            "file and line at the top of the block.",
            "**Calls** lists the callees, and **Related functions** links the rest of the file.",
        ]))
        body.append(R.heading("Suggested reading order", 2))
        body.append(R.bullet_list(self._reading_order()))
        self._write("overview/getting-started%s" % PAGE_EXT, "\n".join(body),
                    {"slug": slug, "title": title, "description": page_desc, "kind": "overview"})

    def _area_table(self) -> list[list[str]]:
        descriptions = {
            "WIN31": "Windows 3.1 itself: kernel, USER, GDI, shell, drivers, SDK, apps and the 386 enhanced-mode VxDs.",
            "SONIC": "Multimedia and sound support: MMSYSTEM, MCI drivers, Sound Blaster, AdLib, MPU-401.",
            "DOS": "DOS-side development tools, device drivers (EMM386, HIMEM, RAMDRIVE) and includes.",
            "WINHELP": "Help compiler, help engine sources and the tools that build the help files.",
        }
        rows = []
        for area, label in descriptions.items():
            count = sum(1 for f in self.file_entries if f.startswith(area + "/"))
            if count:
                rows.append([R.link(area, self.module_url(area)), escape_mdx(label), str(count)])
        return rows

    def _reading_order(self) -> list[str]:
        wanted = [
            "WIN31/CORE/KERNEL", "WIN31/CORE/USER", "WIN31/CORE/GDI", "WIN31/CORE/SHELL",
            "WIN31/DRIVERS", "SONIC/MMSYSTEM", "DOS/DEV", "WINHELP/HELP3.1",
        ]
        items = []
        for module in wanted:
            matches = [m for m in self.by_module if m == module or m.startswith(module + "/")]
            if matches:
                total = sum(len(self.by_module[m]) for m in matches)
                items.append("%s — %d functions" % (R.link(module, self.module_url(module)), total))
        if not items:
            for module in sorted(self.by_module)[:8]:
                items.append("%s — %d functions" % (R.link(module, self.module_url(module)), len(self.by_module[module])))
        return items

    def write_build_guide(self) -> None:
        slug = "/overview/build"
        title = self.unique_title("Building the %s tree" % self.cfg.project_name, "build")
        summary = ("The toolchain the build files expect, the build entry points found in the "
                   "tree, and what can and cannot be built on a modern host.")
        page_desc = self.unique_description(summary, "build guide", "build-guide")
        keywords = [self.cfg.project_name, "build", "toolchain", "NMAKE", "MASM"]
        body = [R.front_matter({"title": title, "description": page_desc,
                                "keywords": keywords, "slug": slug,
                                "sidebar_label": "Build guide",
                                "sidebar_position": 4, "kind": "overview"})]
        body.append(R.jsonld([R.article_ld(self.cfg, title, page_desc, slug, keywords)]))
        body.append("# %s\n" % escape_mdx(title))
        body.append("%s\n" % escape_mdx(summary))
        body.append(R.heading("Configured build command", 2))
        body.append("%s\n" % escape_mdx(self.cfg.build_command))
        body.append(R.heading("Toolchain the build files expect", 2))
        compilers = self.inventory.compilers or ["none recognised"]
        body.append(R.bullet_list([escape_mdx(c) for c in compilers]))
        body.append(R.heading("Build files found", 2))
        build_files = sorted(self.inventory.build_files)[:120]
        if build_files:
            body.append(R.bullet_list([R.link(rel, self.file_url(rel)) if rel in self.file_entries
                                       else "`%s`" % escape_mdx(rel) for rel in build_files]))
        else:
            body.append("No build file was recognised.\n")
        body.append(R.heading("Building today", 2))
        body.append(
            "The tree targets 16-bit Windows. Rebuilding it needs Microsoft C 6/7, MASM 6, "
            "LINK16, RC and the Windows 3.1 SDK headers, and a DOS or OS/2 host (or DOSBox "
            "with the original tools). The documented pipeline therefore parses the source "
            "in **degraded mode**: flags are synthesised instead of exported from a real "
            "build, which is recorded in `tools/docgen/state/compile_commands.json`.\n"
        )
        body.append(R.heading("Building this documentation", 2))
        body.append(code_block(
            "cd tools/docgen\npython3 -m pip install -r requirements.txt\n"
            "python3 -m docgen --config docgen.yaml\ncd ../../docs-site\nnpm install\nnpm run build",
            "bash"))
        self._write("overview/build%s" % PAGE_EXT, "\n".join(body),
                    {"slug": slug, "title": title, "description": page_desc, "kind": "overview"})

    def write_methodology(self) -> None:
        slug = "/overview/methodology"
        title = self.unique_title("Method, provenance and limitations", "methodology")
        summary = ("How every page is produced, which statements are inferred, and what the "
                   "pipeline cannot see.")
        page_desc = self.unique_description(summary, "methodology", "methodology")
        keywords = [self.cfg.project_name, "methodology", "provenance", "limitations"]
        body = [R.front_matter({"title": title, "description": page_desc,
                                "keywords": keywords, "slug": slug,
                                "sidebar_label": "Method and limitations",
                                "sidebar_position": 5, "kind": "overview"})]
        body.append(R.jsonld([R.article_ld(self.cfg, title, page_desc, slug, keywords)]))
        body.append("# %s\n" % escape_mdx(title))
        body.append("%s\n" % escape_mdx(summary))
        body.append(R.heading("Pipeline phases", 2))
        body.append(R.bullet_list([
            "**Discovery**: every `.c .h .cc .cpp .cxx .hpp .hh .hxx .inl .ipp .s .S .asm .a .inc` file is inventoried, its assembler dialect guessed and its toolchain noted.",
            "**Parsing**: C/C++ goes through tree-sitter *and* a brace-first scanner that understands K&R definitions and 16-bit keywords; assembly goes through a dialect-aware scanner.",
            "**Cross references**: calls, tail calls, imports, address-taken references and indirect dispatch, each classified confirmed or possible.",
            "**Descriptions**: generated from the body, the comments, the parameters and the call graph, stored keyed by symbol id and source hash.",
            "**Pages**: one page per function, plus file, module and type pages and the indexes.",
            "**Validation**: independent function counts, snippet verification against the source, uniqueness of titles, descriptions and slugs, and link checking.",
        ]))
        body.append(R.heading("What the labels mean", 2))
        body.append(R.table(["Label", "Meaning"], [
            ["from source comment", "The text comes from a comment that ships with the source."],
            ["curated", "A hand-written entry in `tools/docgen/descriptions/curated.json`, written against the code."],
            ["**Inferred**", "Derived by static analysis. The facts are observable in the code, but the wording is the pipeline's."],
            ["confirmed reference", "The name appears as the direct callee of a call, jump or import."],
            ["possible reference", "Indirect dispatch: a virtual call or a call through a pointer, matched by name only."],
        ]))
        body.append(R.heading("Known limitations", 2))
        body.append(R.bullet_list([
            "Function pointers resolved at run time cannot be followed; those call sites appear only as address-taken references.",
            "Conditional compilation is recorded but not evaluated: a function inside an inactive `#ifdef` branch still gets a page, marked with its condition.",
            "Assembly analysis is structural: registers and stack effect are counted, not simulated, so data flow is not reconstructed.",
            "Symbols imported from libraries outside the tree (the Windows SDK, the C run time) are reported as external.",
            "Duplicate names across modules (a common pattern here, for example many static `MyAlloc` helpers) are resolved to the same-file definition when one exists; otherwise the edge is marked ambiguous.",
        ]))
        self._write("overview/methodology%s" % PAGE_EXT, "\n".join(body),
                    {"slug": slug, "title": title, "description": page_desc, "kind": "overview"})

    def _stats(self) -> dict:
        return {
            "files": len(self.inventory.files),
            "lines": self.inventory.totals.get("lines", 0),
            "functions": len(self.build.functions),
            "c_functions": len([s for s in self.build.symbols if s["language"] != "asm"]),
            "asm_functions": len([s for s in self.build.symbols if s["language"] == "asm"]),
            "types": len(self.build.types),
            "globals": len(self.build.globals),
            "macros": len(self.build.macros),
            "confirmed": self.refs.stats.get("confirmed", 0),
            "possible": self.refs.stats.get("possible", 0),
        }

    # -- coverage ------------------------------------------------------------

    def write_coverage(self) -> None:
        slug = "/coverage"
        stats = self._stats()
        covered = len({p["symbol_id"] for p in self.pages if p.get("symbol_id")})
        files_with_functions = len({s["file"] for s in self.build.symbols})
        title = self.unique_title("Coverage report", "coverage")
        summary = ("Every function the parsers found has a page. This report states the exact "
                   "numbers the pipeline measured on this run.")
        page_desc = self.unique_description(summary, "coverage", "coverage")
        keywords = [self.cfg.project_name, "coverage", "statistics"]
        body = [R.front_matter({"title": title, "description": page_desc,
                                "keywords": keywords, "slug": slug,
                                "sidebar_label": "Coverage",
                                "sidebar_position": 7, "kind": "report"})]
        body.append(R.jsonld([R.article_ld(self.cfg, title, page_desc, slug, keywords)]))
        body.append("# %s\n" % escape_mdx(title))
        body.append("%s\n" % escape_mdx(summary))
        degraded = self.build.degraded
        body.append(R.heading("Numbers", 2))
        body.append(R.table(["Metric", "Value"], [
            ["Functions and entry points indexed", "%d" % stats["functions"]],
            ["Function pages generated", "%d" % covered],
            ["Coverage", "%.2f%%" % (100.0 * covered / stats["functions"] if stats["functions"] else 0)],
            ["Source files", "%d" % stats["files"]],
            ["Files with at least one function page", "%d" % files_with_functions],
            ["Types indexed", "%d" % stats["types"]],
            ["Globals indexed", "%d" % stats["globals"]],
            ["Function-like macros indexed", "%d" % stats["macros"]],
            ["Prototypes indexed", "%d" % len(self.build.prototypes)],
            ["Confirmed references", "%d" % stats["confirmed"]],
            ["Possible references", "%d" % stats["possible"]],
            ["Files parsed in degraded mode", "%d" % len(degraded)],
        ]))
        no_refs = [s for s in self.build.functions if not self.callers.get(s["id"])]
        body.append(R.heading("Functions with no detected reference", 2))
        body.append(
            "%d functions have no reference in the scanned tree. That is a statement about "
            "this analysis, not about the code: they may be entry points called from outside "
            "the tree, or reached through pointers, vectors or the message table.\n"
            % len(no_refs)
        )
        if no_refs:
            rows = [[R.link(s["qualified_name"], self.function_url(s)), escape_table(s["file"])]
                    for s in sorted(no_refs, key=lambda s: s["file"])[:150]]
            body.append(R.table(["Function", "File"], rows))
            if len(no_refs) > 150:
                body.append("The first 150 of %d are listed.\n" % len(no_refs))
        if degraded:
            body.append(R.heading("Files parsed in degraded mode", 2))
            rows = [[escape_table(d["file"]), escape_table(d.get("reason", ""))] for d in degraded[:120]]
            body.append(R.table(["File", "Reason"], rows))
            if len(degraded) > 120:
                body.append("The first 120 of %d are listed; the full list is in "
                            "`tools/docgen/state/inventory.json`.\n" % len(degraded))
        self._write("coverage%s" % PAGE_EXT, "\n".join(body),
                    {"slug": slug, "title": title, "description": page_desc, "kind": "report"})

    # -- indexes -------------------------------------------------------------

    def write_indexes(self) -> None:
        self.write_function_index()
        self.write_module_index()
        self.write_file_index()
        self.write_type_index()
        self.write_macro_index()
        self.write_external_index()

    def _paged(self, entries: list, prefix: str, title_base: str, render_row, headers,
               per_page: int = FUNCTIONS_PER_INDEX_PAGE) -> None:
        total_pages = max(1, (len(entries) + per_page - 1) // per_page)
        for number in range(total_pages):
            chunk = entries[number * per_page:(number + 1) * per_page]
            # the first page always owns the plain slug, so short links never dangle
            suffix = "" if number == 0 else "-%03d" % (number + 1)
            slug = "/%s%s" % (prefix, suffix)
            title = "%s%s" % (title_base, "" if total_pages == 1 else " (%d of %d)" % (number + 1, total_pages))
            summary = "%d entries." % len(entries)
            page_desc = self.unique_description("%s: %s" % (title, summary), title, prefix + suffix)
            body = [R.front_matter({"title": title, "description": page_desc,
                                    "keywords": [self.cfg.project_name, "index"],
                                    "slug": slug, "sidebar_label": title[:40],
                                    "kind": "index"})]
            body.append(R.jsonld([R.article_ld(self.cfg, title, page_desc, slug, [title])]))
            body.append("# %s\n" % escape_mdx(title))
            if total_pages > 1:
                nav = []
                if number > 0:
                    nav.append(R.link("Previous page", "/%s%s" % (prefix, "" if number == 1 else "-%03d" % number)))
                if number + 1 < total_pages:
                    nav.append(R.link("Next page", "/%s-%03d" % (prefix, number + 2)))
                body.append("Page %d of %d. %s\n" % (number + 1, total_pages, " ".join(nav)))
            body.append(R.table(headers, [render_row(entry) for entry in chunk]))
            self._write("%s%s%s" % (prefix, suffix, PAGE_EXT), "\n".join(body),
                        {"slug": slug, "title": title, "description": page_desc, "kind": "index"})

    def write_function_index(self) -> None:
        entries = sorted(self.build.functions, key=lambda s: (s["qualified_name"].lower(), s["file"]))
        self._paged(
            entries, "index/functions", "A to Z function index",
            lambda s: [R.link(s["qualified_name"], self.function_url(s)),
                       escape_table(s["module"]), str(s["start_line"]),
                       s["language"], s["kind"].replace("_", " ")],
            ["Function", "Module", "Line", "Language", "Kind"],
        )

    def write_module_index(self) -> None:
        entries = self.all_modules
        def row(module):
            return [R.link(module, self.module_url(module)), str(len(self._descendant_symbols(module))),
                    str(len(self._descendant_files(module)))]
        self._paged(entries, "index/modules", "Module index", row, ["Module", "Functions", "Files"])

    def write_file_index(self) -> None:
        entries = sorted(self.file_entries)
        def row(rel):
            return [R.link(rel, self.file_url(rel)), escape_table(os.path.dirname(rel) or "."),
                    str(self.file_entries[rel].lines),
                    str(len(self.by_file.get(rel, [])))]
        self._paged(entries, "index/files", "Source file index", row,
                    ["File", "Directory", "Lines", "Functions"])

    def write_type_index(self) -> None:
        entries = sorted(self.build.types, key=lambda t: t["name"].lower())
        def row(entry):
            return [R.link(entry["name"], self.type_url(entry)), entry["kind"],
                    escape_table(entry["module"]), str(entry["line"])]
        self._paged(entries, "index/types", "Type index", row, ["Type", "Kind", "Module", "Line"])

    def write_macro_index(self) -> None:
        entries = sorted(self.build.macros, key=lambda m: (m["name"].lower(), m["file"]))
        def row(macro):
            return ["`%s`" % escape_mdx(macro["name"]),
                    "(%s)" % escape_table(", ".join(macro.get("params", []))),
                    R.link(macro["file"], self.file_url(macro["file"])) if macro["file"] in self.file_entries else escape_table(macro["file"]),
                    str(macro["line"])]
        self._paged(entries, "index/macros", "Macro index", row,
                    ["Macro", "Parameters", "File", "Line"])

    def write_external_index(self) -> None:
        defined = {s["name"] for s in self.build.symbols}
        entries = sorted(
            {(p["name"], p["file"], p["line"]) for p in self.build.prototypes
             if p["name"] not in defined}
        )
        def row(entry):
            name, file, line = entry
            return ["`%s`" % escape_mdx(name),
                    R.link(file, self.file_url(file)) if file in self.file_entries else escape_table(file),
                    str(line), "external"]
        self._paged(entries, "index/external", "External declarations", row,
                    ["Name", "File", "Line", "Status"], per_page=1200)


def _under(path: str, module: str) -> bool:
    return True if module == "." else path.startswith(module + "/")


def _prose(text: str) -> str:
    return escape_mdx(text or "")


def _provenance_note(description: dict) -> str:
    provenance = description.get("provenance", "generated")
    if provenance == "curated":
        return ("This description is a **curated** entry written against the source in "
                "`tools/docgen/descriptions/curated.json`.")
    if provenance == "source-comment":
        return ("The summary comes **from source comment**. The analysis below it is "
                "generated and labelled **Inferred** where it draws a conclusion.")
    return ("No comment documents this definition, so the text is **generated** from the code "
            "by the pipeline and marked **Inferred** wherever it interprets rather than quotes.")


def _load_descriptions(cfg) -> dict:
    out: dict[str, dict] = {}
    directory = cfg.descriptions_path
    if not os.path.isdir(directory):
        return out
    for name in sorted(os.listdir(directory)):
        if not name.endswith(".json") or name == "curated.json":
            continue
        try:
            with open(os.path.join(directory, name), "r", encoding="utf-8") as fh:
                payload = json.load(fh)
        except (OSError, ValueError):
            continue
        for entry in payload.get("descriptions", []):
            out[entry["id"]] = entry
    return out


def slugify_path(path: str) -> str:
    return slugify(path.replace("/", "-"), 80)


_TEXT_CACHE: dict[str, str] = {}


def _cache_text(root: str, relpath_: str) -> str:
    key = root + "|" + relpath_
    if key not in _TEXT_CACHE:
        path = os.path.join(root, relpath_)
        try:
            with open(path, "r", encoding="latin-1") as fh:
                _TEXT_CACHE[key] = fh.read()
        except OSError:
            _TEXT_CACHE[key] = ""
    return _TEXT_CACHE[key]


def _offset_of_line(text: str, line: int) -> int:
    if line <= 1:
        return 0
    idx = 0
    for _ in range(line - 1):
        nxt = text.find("\n", idx)
        if nxt < 0:
            return len(text)
        idx = nxt + 1
    return idx


def _purge_previous_pages(docs_path: str) -> int:
    """Remove pages left by an earlier run.

    The output directory belongs to this pipeline alone, and a run with a
    narrower scope would otherwise leave the wider run's pages behind: they
    are not in the manifest, so validation would not see them, but Docusaurus
    would still build them.
    """
    if not os.path.isdir(docs_path):
        return 0
    removed = 0
    for root, dirs, files in os.walk(docs_path, topdown=False):
        for name in files:
            os.unlink(os.path.join(root, name))
            removed += 1
        for name in dirs:
            path = os.path.join(root, name)
            try:
                os.rmdir(path)
            except OSError:
                pass
    return removed


def generate(cfg, inventory, build, refs, limit: int = 0) -> list[dict]:
    """Write every page and return the page manifest."""
    pages = PageSet(cfg, inventory, build, refs)
    removed = _purge_previous_pages(cfg.docs_path)
    if removed:
        print("[docgen] pages: removed %d page files from the previous run" % removed)
    os.makedirs(cfg.docs_path, exist_ok=True)
    pages.write_modules()
    pages.write_files()
    pages.write_functions()
    pages.write_types()
    pages.write_overview()
    manifest_path = os.path.join(cfg.state_dir, "manifest.json")
    os.makedirs(cfg.state_dir, exist_ok=True)
    with open(manifest_path, "w", encoding="utf-8") as fh:
        json.dump({"pages": pages.pages}, fh, indent=1, sort_keys=True)
        fh.write("\n")
    return pages.pages
