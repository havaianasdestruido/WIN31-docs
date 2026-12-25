---
title: "RIPAUX.ASM (KERNEL)"
description: "x86 assembly file WIN31/CORE/KERNEL/RIPAUX.ASM in module WIN31/CORE/KERNEL, 1070 lines. Signature, definition, callers and call sites for RIPAUX.ASM in the…"
keywords:
  - "RIPAUX.ASM"
  - "WIN31/CORE/KERNEL"
  - "Windows 3.1 Source"
  - "source file"
slug: "/files/win31-core-kernel/ripaux-asm-4e654e71"
sidebar_label: "RIPAUX.ASM"
kind: "file"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"x86 assembly file WIN31/CORE/KERNEL/RIPAUX.ASM in module WIN31/CORE/KERNEL, 1070 lines. Signature, definition, callers and call sites for RIPAUX.ASM in the\\u2026\",\"headline\":\"RIPAUX.ASM (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"RIPAUX.ASM, WIN31/CORE/KERNEL, Windows 3.1 Source, source file\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/files/win31-core-kernel/ripaux-asm-4e654e71\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/files\",\"name\":\"Files\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/files/win31-core-kernel/ripaux-asm-4e654e71\",\"name\":\"RIPAUX.ASM\",\"position\":4}]}]"}} />
</Head>

# WIN31/CORE/KERNEL/RIPAUX.ASM

x86 assembly file WIN31/CORE/KERNEL/RIPAUX.ASM in module WIN31/CORE/KERNEL, 1070 lines.

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| Lines | 1070 |
| Bytes | 20275 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Dialect | masm-win |
| Functions defined here | 21 |
| Link to source | [WIN31/CORE/KERNEL/RIPAUX.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/RIPAUX.ASM) |

## Functions in this file

| Function | Line | Kind | Linkage |
| --- | --- | --- | --- |
| [FatalExit](/functions/win31-core-kernel/fatalexit-e8953619) | 131 | asm proc | external (PUBLIC) |
| [KOutDSStr](/functions/win31-core-kernel/koutdsstr-d47beb1a) | 156 | asm proc | external (PUBLIC) |
| [_krDebugTest](/functions/win31-core-kernel/krdebugtest-a7d10aca) | 189 | asm proc | external (PUBLIC) |
| [_krDebugTest](/functions/win31-core-kernel/krdebugtest-8cba0998) | 308 | asm proc | external (PUBLIC) |
| [FatalExit](/functions/win31-core-kernel/fatalexit-154ec420) | 398 | asm proc | external (PUBLIC) |
| [FatalExitDeath](/functions/win31-core-kernel/fatalexitdeath-1197a9b0) | 408 | asm proc | external (PUBLIC) |
| [GetSymFileName](/functions/win31-core-kernel/getsymfilename-1adf57cb) | 518 | asm proc | external (PUBLIC) |
| [OpenSymFile](/functions/win31-core-kernel/opensymfile-4c7ef9d7) | 584 | asm proc | external (PUBLIC) |
| [GetDebugString](/functions/win31-core-kernel/getdebugstring-2c793fe6) | 623 | asm proc | external (PUBLIC) |
| [GetExeHead](/functions/win31-core-kernel/getexehead-538a4084) | 658 | asm proc | external (PUBLIC) |
| [LSHL](/functions/win31-core-kernel/lshl-af717070) | 679 | asm proc | external (PUBLIC) |
| [FarKernelError](/functions/win31-core-kernel/farkernelerror-9f4e9e24) | 708 | asm proc | external (PUBLIC) |
| [NearKernelError](/functions/win31-core-kernel/nearkernelerror-78173fb2) | 742 | asm proc | external (PUBLIC) |
| [IsCodeSelector](/functions/win31-core-kernel/iscodeselector-6ee74ada) | 776 | asm proc | external (PUBLIC) |
| [DebugBreak](/functions/win31-core-kernel/debugbreak-92d9fe25) | 817 | asm proc | external (PUBLIC) |
| [TextMode](/functions/win31-core-kernel/textmode-b73d8b57) | 854 | asm proc | external (PUBLIC) |
| [DoAbort](/functions/win31-core-kernel/doabort-93767521) | 879 | asm proc | external (PUBLIC) |
| [DebugFillBuffer](/functions/win31-core-kernel/debugfillbuffer-ef544f85) | 951 | asm proc | external (PUBLIC) |
| [DebugOutput](/functions/win31-core-kernel/debugoutput-f53d59ff) | 981 | asm proc | external (PUBLIC) |
| [LogError](/functions/win31-core-kernel/logerror-fb925033) | 1016 | asm proc | external (PUBLIC) |
| [LogParamError](/functions/win31-core-kernel/logparamerror-df7f7888) | 1032 | asm proc | external (PUBLIC) |

## Function-like macros

| Macro | Parameters | Line |
| --- | --- | --- |
| `SAVEREGS` | () | 93 |
| `RESTOREREGS` | () | 111 |
