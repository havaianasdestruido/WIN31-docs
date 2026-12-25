---
title: "KERNEL.INC (KERNEL)"
description: "x86 assembly file WIN31/CORE/KERNEL/KERNEL.INC in module WIN31/CORE/KERNEL, 1148 lines. Signature, definition, callers and call sites for KERNEL.INC in the…"
keywords:
  - "KERNEL.INC"
  - "WIN31/CORE/KERNEL"
  - "Windows 3.1 Source"
  - "source file"
slug: "/files/win31-core-kernel/kernel-inc-8d8bd7a6"
sidebar_label: "KERNEL.INC"
kind: "file"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"x86 assembly file WIN31/CORE/KERNEL/KERNEL.INC in module WIN31/CORE/KERNEL, 1148 lines. Signature, definition, callers and call sites for KERNEL.INC in the\\u2026\",\"headline\":\"KERNEL.INC (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"KERNEL.INC, WIN31/CORE/KERNEL, Windows 3.1 Source, source file\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/files/win31-core-kernel/kernel-inc-8d8bd7a6\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/files\",\"name\":\"Files\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/files/win31-core-kernel/kernel-inc-8d8bd7a6\",\"name\":\"KERNEL.INC\",\"position\":4}]}]"}} />
</Head>

# WIN31/CORE/KERNEL/KERNEL.INC

x86 assembly file WIN31/CORE/KERNEL/KERNEL.INC in module WIN31/CORE/KERNEL, 1148 lines.

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| Lines | 1148 |
| Bytes | 23204 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Dialect | masm-win |
| Functions defined here | 0 |
| Link to source | [WIN31/CORE/KERNEL/KERNEL.INC](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/KERNEL.INC) |

## Functions in this file

This file defines no function.

## Function-like macros

| Macro | Parameters | Line |
| --- | --- | --- |
| `BegData` | () | 63 |
| `EndData` | () | 67 |
| `krDebugOut` | (flags, msg) | 71 |
| `krDebugOut` | (flag, str, vals) | 94 |
| `DataBegin` | (type) | 297 |
| `DataEnd` | (type) | 302 |
| `cProcVDO` | (name, opts, savelist) | 313 |
| `LabelVDO` | (name) | 329 |
| `kerror` | (errcode, msg, segarg, offarg) | 351 |
| `fkerror` | (errcode, msg, segarg, offarg) | 380 |
| `mkerror` | (errcode, msg, segarg, offarg) | 409 |
| `kerror` | (errcode, msg, segarg, offarg) | 442 |
| `fkerror` | (errcode, msg, segarg, offarg) | 446 |
| `mkerror` | (errcode, msg, segarg, offarg) | 450 |
| `jmpnext` | (e) | 480 |
| `jn` | (i, j, e) | 484 |
| `smov` | (segreg1, segreg2) | 495 |
| `jmps` | (n) | 500 |
| `ret_far` | (add_2_stack) | 504 |
| `entry` | (routine) | 514 |
| `INT21` | () | 523 |
| `DOSCALL` | () | 527 |
| `DOSFCALL` | () | 533 |
| `SetKernelDSNRes` | (segreg) | 538 |
| `SetKernelDSMisc` | (segreg) | 555 |
| `SetKernelDS` | (segreg) | 572 |
| `UnSetKernelDS` | (segreg) | 589 |
| `ReSetKernelDS` | (segreg) | 597 |
| `CheckKernelDS` | (segreg) | 605 |
| `SetKernelCSDword` | (pdw, dwseg, dwoff) | 625 |
| `Critical_check` | () | 632 |
| `TDB_check_ES` | () | 645 |
| `TDB_check_DS` | () | 655 |
| `NE_check_ES` | () | 665 |
| `NE_check_DS` | () | 675 |
| `sel_check` | (reg) | 686 |
| `sel_check` | (reg) | 704 |
| `INT41SIGNATURE` | () | 956 |
| `DebInt` | (val) | 963 |
| `Trace_Out` | (String, nocrlf) | 994 |
| `Debug_Out` | (String) | 1014 |
| `STIRET` | () | 1046 |
| `KernelLogError` | (flags, errcode, msg) | 1065 |
| `INT3_ANCIENT` | () | 1104 |
| `INT3_TEST` | () | 1113 |
| `INT3_NEVER` | () | 1121 |
| `INT3_WARN` | () | 1130 |
| `INT3_FATAL` | () | 1138 |
| `INT3_DEBUG` | () | 1146 |
