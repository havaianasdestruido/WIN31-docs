---
title: "2GALLOC.ASM (KERNEL)"
description: "x86 assembly file WIN31/CORE/KERNEL/2GALLOC.ASM in module WIN31/CORE/KERNEL, 1825 lines. Signature, definition, callers and call sites for 2GALLOC.ASM in the…"
keywords:
  - "2GALLOC.ASM"
  - "WIN31/CORE/KERNEL"
  - "Windows 3.1 Source"
  - "source file"
slug: "/files/win31-core-kernel/2galloc-asm-6579d2d8"
sidebar_label: "2GALLOC.ASM"
kind: "file"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"x86 assembly file WIN31/CORE/KERNEL/2GALLOC.ASM in module WIN31/CORE/KERNEL, 1825 lines. Signature, definition, callers and call sites for 2GALLOC.ASM in the\\u2026\",\"headline\":\"2GALLOC.ASM (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"2GALLOC.ASM, WIN31/CORE/KERNEL, Windows 3.1 Source, source file\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/files/win31-core-kernel/2galloc-asm-6579d2d8\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/files\",\"name\":\"Files\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/files/win31-core-kernel/2galloc-asm-6579d2d8\",\"name\":\"2GALLOC.ASM\",\"position\":4}]}]"}} />
</Head>

# WIN31/CORE/KERNEL/2GALLOC.ASM

x86 assembly file WIN31/CORE/KERNEL/2GALLOC.ASM in module WIN31/CORE/KERNEL, 1825 lines.

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| Lines | 1825 |
| Bytes | 42038 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Dialect | masm-win |
| Functions defined here | 25 |
| Link to source | [WIN31/CORE/KERNEL/2GALLOC.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/2GALLOC.ASM) |

## Functions in this file

| Function | Line | Kind | Linkage |
| --- | --- | --- | --- |
| [gsearch](/functions/win31-core-kernel/gsearch-dcb2a2d8) | 120 | asm proc | external (PUBLIC) |
| [alloc_high](/functions/win31-core-kernel/alloc-high-97f6e036) | 166 | asm label | external (global label) |
| [alloc_low](/functions/win31-core-kernel/alloc-low-105dba69) | 183 | asm label | external (global label) |
| [alloc_fixed](/functions/win31-core-kernel/alloc-fixed-600660ff) | 194 | asm label | external (global label) |
| [space_not_found](/functions/win31-core-kernel/space-not-found-a8be9448) | 272 | asm label | external (global label) |
| [do_compact](/functions/win31-core-kernel/do-compact-3d0f5d33) | 295 | asm label | external (global label) |
| [gsearch_fail](/functions/win31-core-kernel/gsearch-fail-092ab291) | 312 | asm label | external (global label) |
| [is_there_theoretically_enough_space](/functions/win31-core-kernel/is-there-theoretically-enough-space-2fca3f95) | 455 | asm proc | external (PUBLIC) |
| [can_we_clear_this_space](/functions/win31-core-kernel/can-we-clear-this-space-26213dda) | 557 | asm proc | external (PUBLIC) |
| [can_we_move_it](/functions/win31-core-kernel/can-we-move-it-2ada17df) | 577 | asm label | external (global label) |
| [is_there_hope](/functions/win31-core-kernel/is-there-hope-55b1a2a7) | 638 | asm label | external (global label) |
| [gfindfree](/functions/win31-core-kernel/gfindfree-a1521ce8) | 798 | asm proc | external (PUBLIC) |
| [gcheckfree](/functions/win31-core-kernel/gcheckfree-4ea4b940) | 860 | asm proc | external (PUBLIC) |
| [gsplice](/functions/win31-core-kernel/gsplice-c7cf018c) | 947 | asm proc | external (PUBLIC) |
| [gjoin](/functions/win31-core-kernel/gjoin-1df5adef) | 1031 | asm proc | external (PUBLIC) |
| [gzero](/functions/win31-core-kernel/gzero-34f1286a) | 1088 | asm proc | external (PUBLIC) |
| [gmarkfree](/functions/win31-core-kernel/gmarkfree-075bd5da) | 1228 | asm proc | external (PUBLIC) |
| [gadd_free](/functions/win31-core-kernel/gadd-free-b7f55528) | 1307 | asm proc | external (PUBLIC) |
| [gdel_free](/functions/win31-core-kernel/gdel-free-82cbc5bc) | 1387 | asm proc | external (PUBLIC) |
| [CCCC](/functions/win31-core-kernel/cccc-0a13cd10) | 1440 | asm proc | external (PUBLIC) |
| [init_free_to_CCCC](/functions/win31-core-kernel/init-free-to-cccc-5c3c631f) | 1540 | asm proc | external (PUBLIC) |
| [check_this_space](/functions/win31-core-kernel/check-this-space-d7db3395) | 1608 | asm proc | external (PUBLIC) |
| [check_free_list](/functions/win31-core-kernel/check-free-list-f2630db3) | 1690 | asm proc | external (PUBLIC) |
| [ValidateFreeSpaces](/functions/win31-core-kernel/validatefreespaces-aef59ab9) | 1785 | asm proc | external (PUBLIC) |
| [ValidateFreeSpaces](/functions/win31-core-kernel/validatefreespaces-2e426b03) | 1816 | asm proc | external (PUBLIC) |
