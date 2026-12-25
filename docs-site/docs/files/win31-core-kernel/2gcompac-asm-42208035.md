---
title: "2GCOMPAC.ASM (KERNEL)"
description: "x86 assembly file WIN31/CORE/KERNEL/2GCOMPAC.ASM in module WIN31/CORE/KERNEL, 1306 lines. Signature, definition, callers and call sites for 2GCOMPAC.ASM in…"
keywords:
  - "2GCOMPAC.ASM"
  - "WIN31/CORE/KERNEL"
  - "Windows 3.1 Source"
  - "source file"
slug: "/files/win31-core-kernel/2gcompac-asm-42208035"
sidebar_label: "2GCOMPAC.ASM"
kind: "file"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"x86 assembly file WIN31/CORE/KERNEL/2GCOMPAC.ASM in module WIN31/CORE/KERNEL, 1306 lines. Signature, definition, callers and call sites for 2GCOMPAC.ASM in\\u2026\",\"headline\":\"2GCOMPAC.ASM (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"2GCOMPAC.ASM, WIN31/CORE/KERNEL, Windows 3.1 Source, source file\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/files/win31-core-kernel/2gcompac-asm-42208035\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/files\",\"name\":\"Files\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/files/win31-core-kernel/2gcompac-asm-42208035\",\"name\":\"2GCOMPAC.ASM\",\"position\":4}]}]"}} />
</Head>

# WIN31/CORE/KERNEL/2GCOMPAC.ASM

x86 assembly file WIN31/CORE/KERNEL/2GCOMPAC.ASM in module WIN31/CORE/KERNEL, 1306 lines.

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| Lines | 1306 |
| Bytes | 32047 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Dialect | masm-win |
| Functions defined here | 10 |
| Link to source | [WIN31/CORE/KERNEL/2GCOMPAC.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/2GCOMPAC.ASM) |

## Functions in this file

| Function | Line | Kind | Linkage |
| --- | --- | --- | --- |
| [gcompact](/functions/win31-core-kernel/gcompact-87c1e79b) | 99 | asm proc | external (PUBLIC) |
| [gcmpheap](/functions/win31-core-kernel/gcmpheap-9bd951c4) | 221 | asm proc | external (PUBLIC) |
| [gslide](/functions/win31-core-kernel/gslide-1dd8d74d) | 361 | asm proc | external (PUBLIC) |
| [gslidecommon](/functions/win31-core-kernel/gslidecommon-50a42af5) | 383 | asm proc | external (PUBLIC) |
| [gmove](/functions/win31-core-kernel/gmove-bf337728) | 660 | asm proc | external (PUBLIC) |
| [gbestfit](/functions/win31-core-kernel/gbestfit-bc015609) | 894 | asm proc | external (PUBLIC) |
| [gmovebusy](/functions/win31-core-kernel/gmovebusy-c5ee5701) | 968 | asm proc | external (PUBLIC) |
| [gmoveable](/functions/win31-core-kernel/gmoveable-9a70a868) | 1094 | asm proc | external (PUBLIC) |
| [gdiscard](/functions/win31-core-kernel/gdiscard-dd6c8430) | 1161 | asm proc | external (PUBLIC) |
| [DiscardCodeSegment](/functions/win31-core-kernel/discardcodesegment-dc320d2a) | 1282 | asm proc | external (PUBLIC) |
