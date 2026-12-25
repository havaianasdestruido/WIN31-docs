---
title: "RIP.C (KERNEL)"
description: "C file WIN31/CORE/KERNEL/RIP.C in module WIN31/CORE/KERNEL, 689 lines. Signature, definition, callers and call sites for RIP.C in the documented Windows 3.1…"
keywords:
  - "RIP.C"
  - "WIN31/CORE/KERNEL"
  - "Windows 3.1 Source"
  - "source file"
slug: "/files/win31-core-kernel/rip-c-3c8ae75e"
sidebar_label: "RIP.C"
kind: "file"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"C file WIN31/CORE/KERNEL/RIP.C in module WIN31/CORE/KERNEL, 689 lines. Signature, definition, callers and call sites for RIP.C in the documented Windows 3.1\\u2026\",\"headline\":\"RIP.C (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"RIP.C, WIN31/CORE/KERNEL, Windows 3.1 Source, source file\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/files/win31-core-kernel/rip-c-3c8ae75e\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/files\",\"name\":\"Files\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/files/win31-core-kernel/rip-c-3c8ae75e\",\"name\":\"RIP.C\",\"position\":4}]}]"}} />
</Head>

# WIN31/CORE/KERNEL/RIP.C

C file WIN31/CORE/KERNEL/RIP.C in module WIN31/CORE/KERNEL, 689 lines.

| Property | Value |
| --- | --- |
| Language | C |
| Lines | 689 |
| Bytes | 17056 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Dialect | n/a |
| Functions defined here | 10 |
| Link to source | [WIN31/CORE/KERNEL/RIP.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/RIP.C) |

## Functions in this file

| Function | Line | Kind | Linkage |
| --- | --- | --- | --- |
| [KernelError](/functions/win31-core-kernel/kernelerror-870a45a0) | 141 | function | externally visible by default |
| [GetModName](/functions/win31-core-kernel/getmodname-dee6adea) | 217 | function | internal (static) |
| [FindSegSyms](/functions/win31-core-kernel/findsegsyms-78aa8d43) | 241 | function | externally visible by default |
| [FindSymbol](/functions/win31-core-kernel/findsymbol-dbab150d) | 342 | function | externally visible by default |
| [GetProcName](/functions/win31-core-kernel/getprocname-5be1d244) | 381 | function | externally visible by default |
| [NextFrame](/functions/win31-core-kernel/nextframe-1f68ce11) | 421 | function | externally visible by default |
| [StackWalk](/functions/win31-core-kernel/stackwalk-98c52dd2) | 462 | function | externally visible by default |
| [FatalExitC](/functions/win31-core-kernel/fatalexitc-fb65b93e) | 525 | function | externally visible by default |
| [htoa](/functions/win31-core-kernel/htoa-330be51d) | 637 | function | externally visible by default |
| [htoa0](/functions/win31-core-kernel/htoa0-ced38613) | 663 | function | externally visible by default |

## Types declared here

| Name | Kind | Line | Members detected |
| --- | --- | --- | --- |
| [tagMAPDEF](/types/win31-core-kernel/tagmapdef-d7a7ceb8) | struct | 47 | 9 |
| [tagMAPEND](/types/win31-core-kernel/tagmapend-c424b84b) | struct | 69 | 3 |
| [tagSEGDEF](/types/win31-core-kernel/tagsegdef-a33cf45d) | struct | 77 | 12 |
| [tagSYMDEF](/types/win31-core-kernel/tagsymdef-c945a3ce) | struct | 102 | 2 |
| [tagRIPINFO](/types/win31-core-kernel/tagripinfo-3ee639ab) | struct | 117 | 4 |

## Globals declared here

| Name | Line | Declaration |
| --- | --- | --- |
| `DebugOptions` | 17 | extern unsigned int DebugOptions; |

## Declarations without a definition in this file

These are prototypes (or extern declarations). Where the definition lives in the same tree, the name links to its page; otherwise the entry is marked **external**.

| Name | Status | Line |
| --- | --- | --- |
| [htoa](/functions/win31-core-kernel/htoa-330be51d) | defined in tree | 17 |
| [htoa0](/functions/win31-core-kernel/htoa0-ced38613) | defined in tree | 33 |
| [LSHL](/functions/win31-core-kernel/lshl-af717070) | defined in tree | 34 |
| [DebugRead](/functions/win31-core-kernel/debugread-f9b4c84e) | defined in tree | 35 |
| [DebugWrite](/functions/win31-core-kernel/debugwrite-4a92353a) | defined in tree | 36 |
| [DoAbort](/functions/win31-core-kernel/doabort-93767521) | defined in tree | 37 |
| `EnterBreak` | external | 38 |
| [GetExeHead](/functions/win31-core-kernel/getexehead-538a4084) | defined in tree | 39 |
| [OpenSymFile](/functions/win31-core-kernel/opensymfile-4c7ef9d7) | defined in tree | 40 |
| [GetSymFileName](/functions/win31-core-kernel/getsymfilename-1adf57cb) | defined in tree | 41 |
| [ValidatePointer](/functions/win31-core-kernel/validatepointer-5b43132e) | defined in tree | 42 |
| [IsCodeSelector](/functions/win31-core-kernel/iscodeselector-6ee74ada) | defined in tree | 44 |
| [FatalExitC](/functions/win31-core-kernel/fatalexitc-fb65b93e) | defined in tree | 45 |
| `FatalAppExit` | external | 46 |
| [htoa](/functions/win31-core-kernel/htoa-330be51d) | defined in tree | 631 |
| [htoa0](/functions/win31-core-kernel/htoa0-ced38613) | defined in tree | 663 |
