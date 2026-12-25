---
title: "LDOPEN.ASM (KERNEL)"
description: "x86 assembly file WIN31/CORE/KERNEL/LDOPEN.ASM in module WIN31/CORE/KERNEL, 2127 lines. Signature, definition, callers and call sites for LDOPEN.ASM in the…"
keywords:
  - "LDOPEN.ASM"
  - "WIN31/CORE/KERNEL"
  - "Windows 3.1 Source"
  - "source file"
slug: "/files/win31-core-kernel/ldopen-asm-71fa6dc0"
sidebar_label: "LDOPEN.ASM"
kind: "file"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"x86 assembly file WIN31/CORE/KERNEL/LDOPEN.ASM in module WIN31/CORE/KERNEL, 2127 lines. Signature, definition, callers and call sites for LDOPEN.ASM in the\\u2026\",\"headline\":\"LDOPEN.ASM (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"LDOPEN.ASM, WIN31/CORE/KERNEL, Windows 3.1 Source, source file\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/files/win31-core-kernel/ldopen-asm-71fa6dc0\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/files\",\"name\":\"Files\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/files/win31-core-kernel/ldopen-asm-71fa6dc0\",\"name\":\"LDOPEN.ASM\",\"position\":4}]}]"}} />
</Head>

# WIN31/CORE/KERNEL/LDOPEN.ASM

x86 assembly file WIN31/CORE/KERNEL/LDOPEN.ASM in module WIN31/CORE/KERNEL, 2127 lines.

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| Lines | 2127 |
| Bytes | 61551 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Dialect | masm-win |
| Functions defined here | 29 |
| Link to source | [WIN31/CORE/KERNEL/LDOPEN.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/LDOPEN.ASM) |

## Functions in this file

| Function | Line | Kind | Linkage |
| --- | --- | --- | --- |
| [IOpenFile](/functions/win31-core-kernel/iopenfile-964761b7) | 162 | asm proc | external (PUBLIC) |
| [ReOpenFile](/functions/win31-core-kernel/reopenfile-5aa4c711) | 296 | asm proc | external (PUBLIC) |
| [ParseFileName](/functions/win31-core-kernel/parsefilename-46b401fd) | 407 | asm proc | external (PUBLIC) |
| [GetPointer](/functions/win31-core-kernel/getpointer-ce255178) | 459 | asm proc | external (PUBLIC) |
| [GetPath](/functions/win31-core-kernel/getpath-5dca52a9) | 559 | asm proc | external (PUBLIC) |
| [OpenCall](/functions/win31-core-kernel/opencall-f4c8756a) | 669 | asm proc | external (PUBLIC) |
| [SearchFullPath](/functions/win31-core-kernel/searchfullpath-45996369) | 746 | asm proc | external (PUBLIC) |
| [SuccessCleanup](/functions/win31-core-kernel/successcleanup-a91b869e) | 803 | asm proc | external (PUBLIC) |
| [ErrorReturn](/functions/win31-core-kernel/errorreturn-18852e9a) | 911 | asm proc | external (PUBLIC) |
| [AreBooting](/functions/win31-core-kernel/arebooting-03ef60c2) | 960 | asm proc | internal |
| [FarGetEnv](/functions/win31-core-kernel/fargetenv-8a129d11) | 976 | asm proc | internal |
| [SearchPath](/functions/win31-core-kernel/searchpath-661429b4) | 1028 | asm proc | external (PUBLIC) |
| [MyAnsiToOem](/functions/win31-core-kernel/myansitooem-a20be6d4) | 1119 | asm proc | external (PUBLIC) |
| [MyOemToAnsi](/functions/win31-core-kernel/myoemtoansi-dfb8b4d7) | 1147 | asm proc | external (PUBLIC) |
| [IsFloppy](/functions/win31-core-kernel/isfloppy-4e03c6cd) | 1177 | asm label | external (global label) |
| [FarIsFloppy](/functions/win31-core-kernel/farisfloppy-0572d3fc) | 1189 | asm proc | internal |
| [Prompt](/functions/win31-core-kernel/prompt-8897b112) | 1202 | asm proc | external (PUBLIC) |
| [strcpyreg](/functions/win31-core-kernel/strcpyreg-e0e55477) | 1259 | asm proc | external (PUBLIC) |
| [AppendFirst](/functions/win31-core-kernel/appendfirst-c3d1e2a7) | 1306 | asm proc | external (PUBLIC) |
| [GetPureName](/functions/win31-core-kernel/getpurename-d520c12f) | 1338 | asm proc | external (PUBLIC) |
| [ParseFile](/functions/win31-core-kernel/parsefile-8f50de5c) | 1406 | asm proc | external (PUBLIC) |
| [GetLastDiskChange](/functions/win31-core-kernel/getlastdiskchange-72f5af90) | 1766 | asm proc | external (PUBLIC) |
| [MyOpenFile](/functions/win31-core-kernel/myopenfile-e73cdcea) | 1780 | asm proc | external (PUBLIC) |
| [DeletePathname](/functions/win31-core-kernel/deletepathname-7f9c6224) | 1822 | asm proc | external (PUBLIC) |
| [OpenPathname](/functions/win31-core-kernel/openpathname-533f774b) | 1834 | asm proc | external (PUBLIC) |
| [GetTempDrive](/functions/win31-core-kernel/gettempdrive-39ac11f6) | 1877 | asm proc | external (PUBLIC) |
| [hextoa](/functions/win31-core-kernel/hextoa-49df6675) | 1915 | asm proc | external (PUBLIC) |
| [IGetTempFileName](/functions/win31-core-kernel/igettempfilename-b0f5a1de) | 1935 | asm proc | external (PUBLIC) |
| [GetDriveType](/functions/win31-core-kernel/getdrivetype-d741b9d7) | 2110 | asm proc | external (PUBLIC) |
