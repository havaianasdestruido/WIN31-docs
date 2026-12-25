---
title: "LDBOOT.ASM (KERNEL)"
description: "x86 assembly file WIN31/CORE/KERNEL/LDBOOT.ASM in module WIN31/CORE/KERNEL, 2677 lines. Signature, definition, callers and call sites for LDBOOT.ASM in the…"
keywords:
  - "LDBOOT.ASM"
  - "WIN31/CORE/KERNEL"
  - "Windows 3.1 Source"
  - "source file"
slug: "/files/win31-core-kernel/ldboot-asm-544dfbe9"
sidebar_label: "LDBOOT.ASM"
kind: "file"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"x86 assembly file WIN31/CORE/KERNEL/LDBOOT.ASM in module WIN31/CORE/KERNEL, 2677 lines. Signature, definition, callers and call sites for LDBOOT.ASM in the\\u2026\",\"headline\":\"LDBOOT.ASM (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"LDBOOT.ASM, WIN31/CORE/KERNEL, Windows 3.1 Source, source file\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/files/win31-core-kernel/ldboot-asm-544dfbe9\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/files\",\"name\":\"Files\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/files/win31-core-kernel/ldboot-asm-544dfbe9\",\"name\":\"LDBOOT.ASM\",\"position\":4}]}]"}} />
</Head>

# WIN31/CORE/KERNEL/LDBOOT.ASM

x86 assembly file WIN31/CORE/KERNEL/LDBOOT.ASM in module WIN31/CORE/KERNEL, 2677 lines.

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| Lines | 2677 |
| Bytes | 51250 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Dialect | masm-win |
| Functions defined here | 10 |
| Link to source | [WIN31/CORE/KERNEL/LDBOOT.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/LDBOOT.ASM) |

## Functions in this file

| Function | Line | Kind | Linkage |
| --- | --- | --- | --- |
| [BootStrap](/functions/win31-core-kernel/bootstrap-6945a8e1) | 384 | asm proc | external (PUBLIC) |
| [new_code](/functions/win31-core-kernel/new-code-7371a3f7) | 1055 | asm label | external (global label) |
| [BootTraceChar](/functions/win31-core-kernel/boottracechar-904da71a) | 1726 | asm proc | external (PUBLIC) |
| [ttywrite](/functions/win31-core-kernel/ttywrite-3e38041c) | 1742 | asm proc | external (PUBLIC) |
| [LoadFail](/functions/win31-core-kernel/loadfail-16b6e5c4) | 1764 | asm proc | external (PUBLIC) |
| [SlowBoot](/functions/win31-core-kernel/slowboot-7a8b6217) | 1780 | asm proc | external (PUBLIC) |
| [LoadNewExe](/functions/win31-core-kernel/loadnewexe-1caa7dc4) | 2084 | asm proc | external (PUBLIC) |
| [BootDone](/functions/win31-core-kernel/bootdone-6a749c8a) | 2211 | asm proc | external (PUBLIC) |
| [check_TEMP](/functions/win31-core-kernel/check-temp-a99dc104) | 2424 | asm proc | external (PUBLIC) |
| [get_windir](/functions/win31-core-kernel/get-windir-67cdc0ba) | 2569 | asm proc | external (PUBLIC) |

## Function-like macros

| Macro | Parameters | Line |
| --- | --- | --- |
| `BootTrace` | (char) | 16 |
| `BootTrace` | (char) | 21 |
| `SaveVec` | (vec) | 1218 |
| `GPPI` | (sect, key, defval, file, storeit) | 1786 |
| `GPPS` | (sect, key, defval, here, hereLen, file) | 1805 |
| `GPPS1` | (sect, key, defval, here, hereLen, file) | 1826 |
| `GPI` | (sect, key, defval, storeit) | 1847 |
