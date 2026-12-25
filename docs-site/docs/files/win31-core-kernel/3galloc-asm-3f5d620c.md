---
title: "3GALLOC.ASM (KERNEL)"
description: "x86 assembly file WIN31/CORE/KERNEL/3GALLOC.ASM in module WIN31/CORE/KERNEL, 1413 lines. Signature, definition, callers and call sites for 3GALLOC.ASM in the…"
keywords:
  - "3GALLOC.ASM"
  - "WIN31/CORE/KERNEL"
  - "Windows 3.1 Source"
  - "source file"
slug: "/files/win31-core-kernel/3galloc-asm-3f5d620c"
sidebar_label: "3GALLOC.ASM"
kind: "file"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"x86 assembly file WIN31/CORE/KERNEL/3GALLOC.ASM in module WIN31/CORE/KERNEL, 1413 lines. Signature, definition, callers and call sites for 3GALLOC.ASM in the\\u2026\",\"headline\":\"3GALLOC.ASM (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"3GALLOC.ASM, WIN31/CORE/KERNEL, Windows 3.1 Source, source file\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/files/win31-core-kernel/3galloc-asm-3f5d620c\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/files\",\"name\":\"Files\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/files/win31-core-kernel/3galloc-asm-3f5d620c\",\"name\":\"3GALLOC.ASM\",\"position\":4}]}]"}} />
</Head>

# WIN31/CORE/KERNEL/3GALLOC.ASM

x86 assembly file WIN31/CORE/KERNEL/3GALLOC.ASM in module WIN31/CORE/KERNEL, 1413 lines.

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| Lines | 1413 |
| Bytes | 34900 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Dialect | masm-win |
| Functions defined here | 22 |
| Link to source | [WIN31/CORE/KERNEL/3GALLOC.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/3GALLOC.ASM) |

## Functions in this file

| Function | Line | Kind | Linkage |
| --- | --- | --- | --- |
| [gsearch](/functions/win31-core-kernel/gsearch-ffd88d48) | 118 | asm proc | external (PUBLIC) |
| [alloc_high](/functions/win31-core-kernel/alloc-high-11c1d4c3) | 155 | asm label | external (global label) |
| [alloc_low](/functions/win31-core-kernel/alloc-low-b8b0f822) | 169 | asm label | external (global label) |
| [alloc_fixed](/functions/win31-core-kernel/alloc-fixed-6e4b581a) | 180 | asm label | external (global label) |
| [space_not_found](/functions/win31-core-kernel/space-not-found-02e51628) | 242 | asm label | external (global label) |
| [do_compact](/functions/win31-core-kernel/do-compact-5b7cb5f8) | 260 | asm label | external (global label) |
| [grow_heap](/functions/win31-core-kernel/grow-heap-434e6444) | 273 | asm label | external (global label) |
| [gsearch_fail](/functions/win31-core-kernel/gsearch-fail-2cd65686) | 294 | asm label | external (global label) |
| [GrowHeap](/functions/win31-core-kernel/growheap-bfd398c0) | 411 | asm proc | external (PUBLIC) |
| [is_there_theoretically_enough_space](/functions/win31-core-kernel/is-there-theoretically-enough-space-a785b261) | 584 | asm proc | external (PUBLIC) |
| [can_we_clear_this_space](/functions/win31-core-kernel/can-we-clear-this-space-e62b64d8) | 683 | asm proc | external (PUBLIC) |
| [can_we_move_it](/functions/win31-core-kernel/can-we-move-it-2e27f732) | 707 | asm label | external (global label) |
| [is_there_hope](/functions/win31-core-kernel/is-there-hope-e79695f1) | 762 | asm label | external (global label) |
| [gcheckfree](/functions/win31-core-kernel/gcheckfree-c420c931) | 898 | asm proc | external (PUBLIC) |
| [gsplice](/functions/win31-core-kernel/gsplice-4696bc2a) | 966 | asm proc | external (PUBLIC) |
| [gjoin](/functions/win31-core-kernel/gjoin-c6bf1bf5) | 1028 | asm proc | external (PUBLIC) |
| [gzero](/functions/win31-core-kernel/gzero-7a550878) | 1082 | asm proc | external (PUBLIC) |
| [gmarkfree](/functions/win31-core-kernel/gmarkfree-b8972b33) | 1157 | asm proc | external (PUBLIC) |
| [gadd_free](/functions/win31-core-kernel/gadd-free-408464a0) | 1230 | asm proc | external (PUBLIC) |
| [gdel_free](/functions/win31-core-kernel/gdel-free-c048adfa) | 1296 | asm proc | external (PUBLIC) |
| [check_free_list](/functions/win31-core-kernel/check-free-list-55c4c7a4) | 1343 | asm proc | external (PUBLIC) |
| [ValidateFreeSpaces](/functions/win31-core-kernel/validatefreespaces-bb1425c1) | 1406 | asm proc | external (PUBLIC) |
