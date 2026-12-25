---
title: "REBOOT.ASM (KERNEL)"
description: "x86 assembly file WIN31/CORE/KERNEL/REBOOT.ASM in module WIN31/CORE/KERNEL, 375 lines. Signature, definition, callers and call sites for REBOOT.ASM in the…"
keywords:
  - "REBOOT.ASM"
  - "WIN31/CORE/KERNEL"
  - "Windows 3.1 Source"
  - "source file"
slug: "/files/win31-core-kernel/reboot-asm-dda16a05"
sidebar_label: "REBOOT.ASM"
kind: "file"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"x86 assembly file WIN31/CORE/KERNEL/REBOOT.ASM in module WIN31/CORE/KERNEL, 375 lines. Signature, definition, callers and call sites for REBOOT.ASM in the\\u2026\",\"headline\":\"REBOOT.ASM (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"REBOOT.ASM, WIN31/CORE/KERNEL, Windows 3.1 Source, source file\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/files/win31-core-kernel/reboot-asm-dda16a05\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/files\",\"name\":\"Files\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/files/win31-core-kernel/reboot-asm-dda16a05\",\"name\":\"REBOOT.ASM\",\"position\":4}]}]"}} />
</Head>

# WIN31/CORE/KERNEL/REBOOT.ASM

x86 assembly file WIN31/CORE/KERNEL/REBOOT.ASM in module WIN31/CORE/KERNEL, 375 lines.

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| Lines | 375 |
| Bytes | 12498 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Dialect | masm-win |
| Functions defined here | 5 |
| Link to source | [WIN31/CORE/KERNEL/REBOOT.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/REBOOT.ASM) |

## Functions in this file

| Function | Line | Kind | Linkage |
| --- | --- | --- | --- |
| [KRebootInit](/functions/win31-core-kernel/krebootinit-9ba69df6) | 84 | asm proc | external (PUBLIC) |
| [KRebootProc](/functions/win31-core-kernel/krebootproc-43523d84) | 118 | asm proc | external (PUBLIC) |
| [TraceOut](/functions/win31-core-kernel/traceout-a7a49740) | 256 | asm proc | external (PUBLIC) |
| [IsBootSeg](/functions/win31-core-kernel/isbootseg-e8f254c8) | 322 | asm proc | external (PUBLIC) |
| [IsModuleOwner](/functions/win31-core-kernel/ismoduleowner-d592ca01) | 352 | asm proc | external (PUBLIC) |

## Function-like macros

| Macro | Parameters | Line |
| --- | --- | --- |
| `HookInt1` | () | 36 |
| `UnhookInt1` | () | 44 |
