---
title: "I21TASK.ASM (KERNEL)"
description: "x86 assembly file WIN31/CORE/KERNEL/I21TASK.ASM in module WIN31/CORE/KERNEL, 1224 lines. Signature, definition, callers and call sites for I21TASK.ASM in the…"
keywords:
  - "I21TASK.ASM"
  - "WIN31/CORE/KERNEL"
  - "Windows 3.1 Source"
  - "source file"
slug: "/files/win31-core-kernel/i21task-asm-55aeda55"
sidebar_label: "I21TASK.ASM"
kind: "file"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"x86 assembly file WIN31/CORE/KERNEL/I21TASK.ASM in module WIN31/CORE/KERNEL, 1224 lines. Signature, definition, callers and call sites for I21TASK.ASM in the\\u2026\",\"headline\":\"I21TASK.ASM (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"I21TASK.ASM, WIN31/CORE/KERNEL, Windows 3.1 Source, source file\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/files/win31-core-kernel/i21task-asm-55aeda55\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/files\",\"name\":\"Files\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/files/win31-core-kernel/i21task-asm-55aeda55\",\"name\":\"I21TASK.ASM\",\"position\":4}]}]"}} />
</Head>

# WIN31/CORE/KERNEL/I21TASK.ASM

x86 assembly file WIN31/CORE/KERNEL/I21TASK.ASM in module WIN31/CORE/KERNEL, 1224 lines.

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| Lines | 1224 |
| Bytes | 42375 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Dialect | masm-win |
| Functions defined here | 17 |
| Link to source | [WIN31/CORE/KERNEL/I21TASK.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/I21TASK.ASM) |

## Functions in this file

| Function | Line | Kind | Linkage |
| --- | --- | --- | --- |
| [Set_DTA](/functions/win31-core-kernel/set-dta-8c12273e) | 141 | asm proc | external (PUBLIC) |
| [SaveRegs](/functions/win31-core-kernel/saveregs-78ed29b2) | 185 | asm proc | external (PUBLIC) |
| [RestoreRegs](/functions/win31-core-kernel/restoreregs-273ee5e2) | 229 | asm proc | external (PUBLIC) |
| [Set_Vector](/functions/win31-core-kernel/set-vector-a3b4b0d6) | 274 | asm proc | external (PUBLIC) |
| [Get_Vector](/functions/win31-core-kernel/get-vector-4decb181) | 333 | asm proc | external (PUBLIC) |
| [IsItIntercepted](/functions/win31-core-kernel/isitintercepted-68a5acf6) | 360 | asm proc | external (PUBLIC) |
| [ExecCall](/functions/win31-core-kernel/execcall-56329df6) | 416 | asm proc | external (PUBLIC) |
| [TerminatePDB](/functions/win31-core-kernel/terminatepdb-d8d6340e) | 454 | asm proc | external (PUBLIC) |
| [DosExitReturn](/functions/win31-core-kernel/dosexitreturn-607eaaae) | 487 | asm proc | external (PUBLIC) |
| [ExitCall](/functions/win31-core-kernel/exitcall-d857fc69) | 541 | asm proc | external (PUBLIC) |
| [FreeTDB](/functions/win31-core-kernel/freetdb-f274f9a2) | 755 | asm proc | external (PUBLIC) |
| [set_PDB](/functions/win31-core-kernel/set-pdb-60bf79ac) | 805 | asm proc | external (PUBLIC) |
| [get_PDB](/functions/win31-core-kernel/get-pdb-6344e2f8) | 845 | asm proc | external (PUBLIC) |
| [BuildPDB](/functions/win31-core-kernel/buildpdb-b22bf650) | 901 | asm proc | external (PUBLIC) |
| [FarExecCall](/functions/win31-core-kernel/farexeccall-e5efa073) | 966 | asm proc | external (PUBLIC) |
| [ExecPE](/functions/win31-core-kernel/execpe-f8e38b41) | 1132 | asm proc | external (PUBLIC) |
| [GetCurrentPDB](/functions/win31-core-kernel/getcurrentpdb-26c9b363) | 1208 | asm proc | external (PUBLIC) |
