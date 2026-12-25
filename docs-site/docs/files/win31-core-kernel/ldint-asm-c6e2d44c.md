---
title: "LDINT.ASM (KERNEL)"
description: "x86 assembly file WIN31/CORE/KERNEL/LDINT.ASM in module WIN31/CORE/KERNEL, 1252 lines. Signature, definition, callers and call sites for LDINT.ASM in the…"
keywords:
  - "LDINT.ASM"
  - "WIN31/CORE/KERNEL"
  - "Windows 3.1 Source"
  - "source file"
slug: "/files/win31-core-kernel/ldint-asm-c6e2d44c"
sidebar_label: "LDINT.ASM"
kind: "file"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"x86 assembly file WIN31/CORE/KERNEL/LDINT.ASM in module WIN31/CORE/KERNEL, 1252 lines. Signature, definition, callers and call sites for LDINT.ASM in the\\u2026\",\"headline\":\"LDINT.ASM (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"LDINT.ASM, WIN31/CORE/KERNEL, Windows 3.1 Source, source file\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/files/win31-core-kernel/ldint-asm-c6e2d44c\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/files\",\"name\":\"Files\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/files/win31-core-kernel/ldint-asm-c6e2d44c\",\"name\":\"LDINT.ASM\",\"position\":4}]}]"}} />
</Head>

# WIN31/CORE/KERNEL/LDINT.ASM

x86 assembly file WIN31/CORE/KERNEL/LDINT.ASM in module WIN31/CORE/KERNEL, 1252 lines.

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| Lines | 1252 |
| Bytes | 25438 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Dialect | masm-win |
| Functions defined here | 20 |
| Link to source | [WIN31/CORE/KERNEL/LDINT.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/LDINT.ASM) |

## Functions in this file

| Function | Line | Kind | Linkage |
| --- | --- | --- | --- |
| [Display_Box_of_Doom](/functions/win31-core-kernel/display-box-of-doom-66b22bdc) | 165 | asm proc | external (PUBLIC) |
| [IFatalAppExit](/functions/win31-core-kernel/ifatalappexit-6bcdb88a) | 254 | asm proc | external (PUBLIC) |
| [FormatFaultString](/functions/win31-core-kernel/formatfaultstring-2239f489) | 279 | asm proc | external (PUBLIC) |
| [CurApName](/functions/win31-core-kernel/curapname-77ccfa4e) | 358 | asm proc | internal |
| [strcpy](/functions/win31-core-kernel/strcpy-891c6e28) | 382 | asm proc | external (PUBLIC) |
| [KillApp](/functions/win31-core-kernel/killapp-f938aa19) | 403 | asm proc | internal |
| [FaultFilter](/functions/win31-core-kernel/faultfilter-3c7b89b4) | 429 | asm proc | external (PUBLIC) |
| [Set_GO_BP](/functions/win31-core-kernel/set-go-bp-02d451d0) | 497 | asm proc | external (PUBLIC) |
| [ExitFault](/functions/win31-core-kernel/exitfault-83da21da) | 523 | asm proc | external (PUBLIC) |
| [BUNNY_351](/functions/win31-core-kernel/bunny-351-3fc3cf69) | 539 | asm proc | external (PUBLIC) |
| [MY_RETF](/functions/win31-core-kernel/my-retf-2f2191a1) | 553 | asm proc | internal |
| [NestedFault](/functions/win31-core-kernel/nestedfault-19fdfd0a) | 571 | asm proc | external (PUBLIC) |
| [HandleFault](/functions/win31-core-kernel/handlefault-c8d4378f) | 605 | asm proc | external (PUBLIC) |
| [ExceptionHandlerProc](/functions/win31-core-kernel/exceptionhandlerproc-b755123f) | 705 | asm proc | external (PUBLIC) |
| [SegLoaderFailure](/functions/win31-core-kernel/segloaderfailure-ab56f823) | 1002 | asm proc | external (PUBLIC) |
| [default_sig_handler](/functions/win31-core-kernel/default-sig-handler-49ed2010) | 1070 | asm proc | external (PUBLIC) |
| [Panic](/functions/win31-core-kernel/panic-e11a2826) | 1088 | asm proc | external (PUBLIC) |
| [DoSignal](/functions/win31-core-kernel/dosignal-3dccef0d) | 1115 | asm proc | external (PUBLIC) |
| [SetSigHandler](/functions/win31-core-kernel/setsighandler-1302384b) | 1177 | asm proc | external (PUBLIC) |
| [ISwapRecording](/functions/win31-core-kernel/iswaprecording-fa593e83) | 1244 | asm proc | external (PUBLIC) |

## Function-like macros

| Macro | Parameters | Line |
| --- | --- | --- |
| `ExceptionHandlerPrologue` | (name, msg, chain) | 740 |
| `ExceptionHandler` | (name, msg, chain) | 772 |
