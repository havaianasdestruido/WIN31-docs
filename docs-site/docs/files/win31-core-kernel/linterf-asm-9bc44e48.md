---
title: "LINTERF.ASM (KERNEL)"
description: "x86 assembly file WIN31/CORE/KERNEL/LINTERF.ASM in module WIN31/CORE/KERNEL, 1456 lines. Signature, definition, callers and call sites for LINTERF.ASM in the…"
keywords:
  - "LINTERF.ASM"
  - "WIN31/CORE/KERNEL"
  - "Windows 3.1 Source"
  - "source file"
slug: "/files/win31-core-kernel/linterf-asm-9bc44e48"
sidebar_label: "LINTERF.ASM"
kind: "file"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"x86 assembly file WIN31/CORE/KERNEL/LINTERF.ASM in module WIN31/CORE/KERNEL, 1456 lines. Signature, definition, callers and call sites for LINTERF.ASM in the\\u2026\",\"headline\":\"LINTERF.ASM (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"LINTERF.ASM, WIN31/CORE/KERNEL, Windows 3.1 Source, source file\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/files/win31-core-kernel/linterf-asm-9bc44e48\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/files\",\"name\":\"Files\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/files/win31-core-kernel/linterf-asm-9bc44e48\",\"name\":\"LINTERF.ASM\",\"position\":4}]}]"}} />
</Head>

# WIN31/CORE/KERNEL/LINTERF.ASM

x86 assembly file WIN31/CORE/KERNEL/LINTERF.ASM in module WIN31/CORE/KERNEL, 1456 lines.

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| Lines | 1456 |
| Bytes | 35763 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Dialect | masm-win |
| Functions defined here | 24 |
| Link to source | [WIN31/CORE/KERNEL/LINTERF.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/LINTERF.ASM) |

## Functions in this file

| Function | Line | Kind | Linkage |
| --- | --- | --- | --- |
| [lenter](/functions/win31-core-kernel/lenter-ebbf0d6b) | 88 | asm proc | external (PUBLIC) |
| [lleave](/functions/win31-core-kernel/lleave-8ecaa8bb) | 135 | asm proc | external (PUBLIC) |
| [lhexpand](/functions/win31-core-kernel/lhexpand-68761abc) | 180 | asm proc | external (PUBLIC) |
| [lalign](/functions/win31-core-kernel/lalign-7c3829ac) | 240 | asm proc | external (PUBLIC) |
| [ldref](/functions/win31-core-kernel/ldref-725f153f) | 287 | asm proc | external (PUBLIC) |
| [lnotify](/functions/win31-core-kernel/lnotify-dbee786d) | 356 | asm proc | external (PUBLIC) |
| [ILocalAlloc](/functions/win31-core-kernel/ilocalalloc-a98e0f72) | 391 | asm proc | external (PUBLIC) |
| [ILocalReAlloc](/functions/win31-core-kernel/ilocalrealloc-fa03df9c) | 470 | asm proc | external (PUBLIC) |
| [ILocalFree](/functions/win31-core-kernel/ilocalfree-edcc4510) | 699 | asm proc | external (PUBLIC) |
| [ILocalSize](/functions/win31-core-kernel/ilocalsize-fe548e41) | 735 | asm proc | external (PUBLIC) |
| [ILocalFlags](/functions/win31-core-kernel/ilocalflags-30c6e5c1) | 752 | asm proc | external (PUBLIC) |
| [ILocalLock](/functions/win31-core-kernel/ilocallock-b51ae5e1) | 773 | asm proc | external (PUBLIC) |
| [ILocalLock](/functions/win31-core-kernel/ilocallock-fe961d16) | 798 | asm proc | external (PUBLIC) |
| [ILocalUnlock](/functions/win31-core-kernel/ilocalunlock-9c54a027) | 823 | asm proc | external (PUBLIC) |
| [ILocalUnlock](/functions/win31-core-kernel/ilocalunlock-1fc2080a) | 853 | asm proc | external (PUBLIC) |
| [LocalHandle](/functions/win31-core-kernel/localhandle-61023b2b) | 881 | asm proc | external (PUBLIC) |
| [LocalCompact](/functions/win31-core-kernel/localcompact-737ec5bd) | 899 | asm proc | external (PUBLIC) |
| [LocalShrink](/functions/win31-core-kernel/localshrink-5f7be6d1) | 921 | asm proc | external (PUBLIC) |
| [LocalNotifyDefault](/functions/win31-core-kernel/localnotifydefault-f70671ce) | 954 | asm proc | external (PUBLIC) |
| [ILocalNotify](/functions/win31-core-kernel/ilocalnotify-f1d8f94c) | 1074 | asm proc | external (PUBLIC) |
| [LocalInit](/functions/win31-core-kernel/localinit-161bc26b) | 1087 | asm proc | external (PUBLIC) |
| [LocalCountFree](/functions/win31-core-kernel/localcountfree-ecf41a6e) | 1347 | asm proc | external (PUBLIC) |
| [LocalHeapSize](/functions/win31-core-kernel/localheapsize-266f5550) | 1405 | asm proc | external (PUBLIC) |
| [LocalHandleDelta](/functions/win31-core-kernel/localhandledelta-9d14c2f9) | 1441 | asm proc | external (PUBLIC) |

## Function-like macros

| Macro | Parameters | Line |
| --- | --- | --- |
| `CheckHeap` | (n) | 11 |
| `CheckHeap` | (n) | 22 |
