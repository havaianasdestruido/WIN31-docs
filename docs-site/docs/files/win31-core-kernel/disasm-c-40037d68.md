---
title: "DISASM.C (KERNEL)"
description: "C file WIN31/CORE/KERNEL/DISASM.C in module WIN31/CORE/KERNEL, 737 lines. Signature, definition, callers and call sites for DISASM.C in the documented Windows…"
keywords:
  - "DISASM.C"
  - "WIN31/CORE/KERNEL"
  - "Windows 3.1 Source"
  - "source file"
slug: "/files/win31-core-kernel/disasm-c-40037d68"
sidebar_label: "DISASM.C"
kind: "file"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"C file WIN31/CORE/KERNEL/DISASM.C in module WIN31/CORE/KERNEL, 737 lines. Signature, definition, callers and call sites for DISASM.C in the documented Windows\\u2026\",\"headline\":\"DISASM.C (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"DISASM.C, WIN31/CORE/KERNEL, Windows 3.1 Source, source file\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/files/win31-core-kernel/disasm-c-40037d68\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/files\",\"name\":\"Files\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/files/win31-core-kernel/disasm-c-40037d68\",\"name\":\"DISASM.C\",\"position\":4}]}]"}} />
</Head>

# WIN31/CORE/KERNEL/DISASM.C

C file WIN31/CORE/KERNEL/DISASM.C in module WIN31/CORE/KERNEL, 737 lines.

| Property | Value |
| --- | --- |
| Language | C |
| Lines | 737 |
| Bytes | 20075 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Dialect | n/a |
| Functions defined here | 12 |
| Link to source | [WIN31/CORE/KERNEL/DISASM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/DISASM.C) |

## Functions in this file

| Function | Line | Kind | Linkage |
| --- | --- | --- | --- |
| [InitDisAsm86](/functions/win31-core-kernel/initdisasm86-906991b6) | 247 | function | internal (static) |
| [GetByte](/functions/win31-core-kernel/getbyte-8ea85765) | 332 | function | internal (static) |
| [GetWord](/functions/win31-core-kernel/getword-7a0c1a1d) | 336 | function | internal (static) |
| [GetDWord](/functions/win31-core-kernel/getdword-607e79d1) | 342 | function | internal (static) |
| [GetImmAdr](/functions/win31-core-kernel/getimmadr-7e1522bd) | 352 | function | internal (static) |
| [GetImmData](/functions/win31-core-kernel/getimmdata-ff71a4b8) | 358 | function | internal (static) |
| [PopSeg](/functions/win31-core-kernel/popseg-0f57065f) | 366 | function | externally visible by default |
| [ModRMGeneral](/functions/win31-core-kernel/modrmgeneral-90a067b6) | 387 | function | internal (static) |
| [F](/functions/win31-core-kernel/f-5df065b4) | 411 | function | internal (static) |
| [DisAsmF](/functions/win31-core-kernel/disasmf-992261ef) | 420 | function | internal (static) |
| [IsPrefix](/functions/win31-core-kernel/isprefix-06783e7d) | 516 | function | externally visible by default |
| [DisAsm86](/functions/win31-core-kernel/disasm86-7603d9c2) | 548 | function | externally visible by default |

## Types declared here

| Name | Kind | Line | Members detected |
| --- | --- | --- | --- |
| [anonymous@44](/types/win31-core-kernel/anonymous-44-7bc231dc) | enum | 44 | 0 |
| [anonymous@54](/types/win31-core-kernel/anonymous-54-b371f8d5) | enum | 54 | 0 |
| [anonymous@56](/types/win31-core-kernel/anonymous-56-b1c6a171) | enum | 56 | 0 |
| [anonymous@58](/types/win31-core-kernel/anonymous-58-7724fe95) | enum | 58 | 0 |
| [anonymous@84](/types/win31-core-kernel/anonymous-84-445796fa) | enum | 84 | 0 |
| [anonymous@371](/types/win31-core-kernel/anonymous-371-90517838) | enum | 371 | 0 |

## Globals declared here

| Name | Line | Declaration |
| --- | --- | --- |
| `memOp` | 42 | extern word memOp; |
| `memSeg` | 46 | extern word memSeg; |
| `memSize` | 53 | extern word memSize; |
| `lookup` | 80 | STATIC byte lookup[256] = &#123;0&#125;; |

## Function-like macros

| Macro | Parameters | Line |
| --- | --- | --- |
| `NoText` | (n, b, c, o) | 101 |
| `NoText2` | (v, n) | 169 |
| `NoText3` | (v, n, f) | 236 |
| `Mid` | (v) | 266 |
| `SetMemSize` | (s) | 287 |
| `SetMemSeg` | (s) | 288 |
| `SetMemOp` | (o) | 289 |
| `SetMemLinear` | (l) | 290 |
| `SetMemSeg2` | (s) | 291 |
| `SetMemOp2` | (o) | 292 |
| `SetMemLinear2` | (l) | 293 |
| `ModMemLinear` | (l) | 294 |
| `SetMemReg` | (r) | 295 |
| `SetMemDisp` | (d) | 296 |
| `Read_RMW` | (o) | 297 |
| `SetMemSeg` | (s) | 301 |
| `SetMemSize` | (s) | 302 |
| `StMemOp` | (o) | 303 |
| `SetMemLinear` | (l) | 304 |
| `SetMemSeg2` | (s) | 305 |
| `StMemOp2` | (o) | 306 |
| `SetMemLinear2` | (l) | 307 |
| `ModMemLinear` | (l) | 308 |
| `SetMemReg` | (r) | 309 |
| `SetMemDisp` | (d) | 310 |
| `Read_RMW` | (o) | 311 |
| `GetImmByte` | () | 348 |
| `GetImmWord` | () | 349 |
| `GetImmDWord` | () | 350 |
| `ModRMInfo` | (op, w, mem) | 408 |
| `ModRM` | (op, w, mem) | 409 |
| `ModRMF` | (m) | 416 |
