---
title: "3GCOMPAC.ASM (KERNEL)"
description: "x86 assembly file WIN31/CORE/KERNEL/3GCOMPAC.ASM in module WIN31/CORE/KERNEL, 1552 lines. Signature, definition, callers and call sites for 3GCOMPAC.ASM in…"
keywords:
  - "3GCOMPAC.ASM"
  - "WIN31/CORE/KERNEL"
  - "Windows 3.1 Source"
  - "source file"
slug: "/files/win31-core-kernel/3gcompac-asm-96c81751"
sidebar_label: "3GCOMPAC.ASM"
kind: "file"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"x86 assembly file WIN31/CORE/KERNEL/3GCOMPAC.ASM in module WIN31/CORE/KERNEL, 1552 lines. Signature, definition, callers and call sites for 3GCOMPAC.ASM in\\u2026\",\"headline\":\"3GCOMPAC.ASM (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"3GCOMPAC.ASM, WIN31/CORE/KERNEL, Windows 3.1 Source, source file\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/files/win31-core-kernel/3gcompac-asm-96c81751\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/files\",\"name\":\"Files\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/files/win31-core-kernel/3gcompac-asm-96c81751\",\"name\":\"3GCOMPAC.ASM\",\"position\":4}]}]"}} />
</Head>

# WIN31/CORE/KERNEL/3GCOMPAC.ASM

x86 assembly file WIN31/CORE/KERNEL/3GCOMPAC.ASM in module WIN31/CORE/KERNEL, 1552 lines.

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| Lines | 1552 |
| Bytes | 38075 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Dialect | masm-win |
| Functions defined here | 18 |
| Link to source | [WIN31/CORE/KERNEL/3GCOMPAC.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/3GCOMPAC.ASM) |

## Functions in this file

| Function | Line | Kind | Linkage |
| --- | --- | --- | --- |
| [gcompact](/functions/win31-core-kernel/gcompact-cb41606a) | 99 | asm proc | external (PUBLIC) |
| [gcmpheap](/functions/win31-core-kernel/gcmpheap-184a4a86) | 243 | asm proc | external (PUBLIC) |
| [gslide](/functions/win31-core-kernel/gslide-cd9ad729) | 394 | asm proc | external (PUBLIC) |
| [gmove](/functions/win31-core-kernel/gmove-8656e537) | 458 | asm proc | external (PUBLIC) |
| [gfirstfit](/functions/win31-core-kernel/gfirstfit-bc9100be) | 588 | asm proc | external (PUBLIC) |
| [gmovebusy](/functions/win31-core-kernel/gmovebusy-2e4c94d2) | 697 | asm proc | external (PUBLIC) |
| [gmb_gmove](/functions/win31-core-kernel/gmb-gmove-99081675) | 800 | asm proc | external (PUBLIC) |
| [gmoveable](/functions/win31-core-kernel/gmoveable-c67805b5) | 868 | asm proc | external (PUBLIC) |
| [gdiscard](/functions/win31-core-kernel/gdiscard-d5ada713) | 936 | asm proc | external (PUBLIC) |
| [DiscardCodeSegment](/functions/win31-core-kernel/discardcodesegment-dc0910c7) | 1063 | asm proc | external (PUBLIC) |
| [ShrinkHeap](/functions/win31-core-kernel/shrinkheap-3f5f73a2) | 1106 | asm proc | external (PUBLIC) |
| [InnerShrinkHeap](/functions/win31-core-kernel/innershrinkheap-8ebda59a) | 1158 | asm proc | external (PUBLIC) |
| [UnlinkWin386Block](/functions/win31-core-kernel/unlinkwin386block-09ff85c9) | 1235 | asm proc | external (PUBLIC) |
| [gpagingcandidate](/functions/win31-core-kernel/gpagingcandidate-5475dbeb) | 1289 | asm proc | external (PUBLIC) |
| [gwin386discard](/functions/win31-core-kernel/gwin386discard-0a094cee) | 1328 | asm proc | external (PUBLIC) |
| [DiscardFreeBlocks](/functions/win31-core-kernel/discardfreeblocks-b535bd37) | 1358 | asm proc | external (PUBLIC) |
| [guc_findfree](/functions/win31-core-kernel/guc-findfree-eef9c51f) | 1438 | asm proc | external (PUBLIC) |
| [guncompact](/functions/win31-core-kernel/guncompact-8c5eb459) | 1501 | asm proc | external (PUBLIC) |
