---
title: "2PROTECT.ASM (KERNEL)"
description: "x86 assembly file WIN31/CORE/KERNEL/2PROTECT.ASM in module WIN31/CORE/KERNEL, 3397 lines. Signature, definition, callers and call sites for 2PROTECT.ASM in…"
keywords:
  - "2PROTECT.ASM"
  - "WIN31/CORE/KERNEL"
  - "Windows 3.1 Source"
  - "source file"
slug: "/files/win31-core-kernel/2protect-asm-36985748"
sidebar_label: "2PROTECT.ASM"
kind: "file"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"x86 assembly file WIN31/CORE/KERNEL/2PROTECT.ASM in module WIN31/CORE/KERNEL, 3397 lines. Signature, definition, callers and call sites for 2PROTECT.ASM in\\u2026\",\"headline\":\"2PROTECT.ASM (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"2PROTECT.ASM, WIN31/CORE/KERNEL, Windows 3.1 Source, source file\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/files/win31-core-kernel/2protect-asm-36985748\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/files\",\"name\":\"Files\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/files/win31-core-kernel/2protect-asm-36985748\",\"name\":\"2PROTECT.ASM\",\"position\":4}]}]"}} />
</Head>

# WIN31/CORE/KERNEL/2PROTECT.ASM

x86 assembly file WIN31/CORE/KERNEL/2PROTECT.ASM in module WIN31/CORE/KERNEL, 3397 lines.

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| Lines | 3397 |
| Bytes | 66235 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Dialect | masm-win |
| Functions defined here | 74 |
| Link to source | [WIN31/CORE/KERNEL/2PROTECT.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/2PROTECT.ASM) |

## Functions in this file

| Function | Line | Kind | Linkage |
| --- | --- | --- | --- |
| [SwitchToPMODE](/functions/win31-core-kernel/switchtopmode-ee29a05a) | 167 | asm proc | external (PUBLIC) |
| [LDT_Init](/functions/win31-core-kernel/ldt-init-44fba8ee) | 350 | asm proc | external (PUBLIC) |
| [AllocSelector](/functions/win31-core-kernel/allocselector-a0e57bbe) | 402 | asm proc | external (PUBLIC) |
| [AllocAlias](/functions/win31-core-kernel/allocalias-fa837440) | 438 | asm proc | external (PUBLIC) |
| [IAllocDStoCSAlias](/functions/win31-core-kernel/iallocdstocsalias-907a62ca) | 476 | asm proc | external (PUBLIC) |
| [inner_alloc_selector](/functions/win31-core-kernel/inner-alloc-selector-fefd707e) | 546 | asm proc | external (PUBLIC) |
| [AllocSelectorArray](/functions/win31-core-kernel/allocselectorarray-6e0989f5) | 630 | asm proc | external (PUBLIC) |
| [get_sel](/functions/win31-core-kernel/get-sel-ae779c5c) | 663 | asm proc | external (PUBLIC) |
| [IFreeSelector](/functions/win31-core-kernel/ifreeselector-e5875439) | 754 | asm proc | external (PUBLIC) |
| [free_sel](/functions/win31-core-kernel/free-sel-1b7b5a92) | 770 | asm proc | external (PUBLIC) |
| [FreeSelArray](/functions/win31-core-kernel/freeselarray-21c9733c) | 787 | asm proc | external (PUBLIC) |
| [GrowSelArray](/functions/win31-core-kernel/growselarray-b31b6990) | 833 | asm proc | external (PUBLIC) |
| [PreallocSel](/functions/win31-core-kernel/preallocsel-beb38a8e) | 894 | asm proc | external (PUBLIC) |
| [far_alloc_data_sel](/functions/win31-core-kernel/far-alloc-data-sel-3ba9010e) | 951 | asm proc | external (PUBLIC) |
| [alloc_data_sel](/functions/win31-core-kernel/alloc-data-sel-28547362) | 963 | asm proc | external (PUBLIC) |
| [alloc_sel](/functions/win31-core-kernel/alloc-sel-60addac0) | 972 | asm proc | external (PUBLIC) |
| [fill_in_selector_array](/functions/win31-core-kernel/fill-in-selector-array-7e5cf2ab) | 1077 | asm proc | external (PUBLIC) |
| [GetSelectorBase](/functions/win31-core-kernel/getselectorbase-b6520914) | 1125 | asm proc | external (PUBLIC) |
| [get_physical_address](/functions/win31-core-kernel/get-physical-address-8f416290) | 1131 | asm proc | external (PUBLIC) |
| [set_physical_address](/functions/win31-core-kernel/set-physical-address-d6aef30d) | 1168 | asm proc | external (PUBLIC) |
| [get_selector_length16](/functions/win31-core-kernel/get-selector-length16-a8c888c2) | 1222 | asm proc | external (PUBLIC) |
| [set_sel_limit](/functions/win31-core-kernel/set-sel-limit-86e99525) | 1251 | asm proc | external (PUBLIC) |
| [mark_sel_NP](/functions/win31-core-kernel/mark-sel-np-e53b657c) | 1340 | asm proc | external (PUBLIC) |
| [mark_sel_PRESENT](/functions/win31-core-kernel/mark-sel-present-879c0dc3) | 1395 | asm proc | external (PUBLIC) |
| [alloc_data_sel_below](/functions/win31-core-kernel/alloc-data-sel-below-ca0536f9) | 1511 | asm proc | external (PUBLIC) |
| [alloc_data_sel_above](/functions/win31-core-kernel/alloc-data-sel-above-63e1f190) | 1545 | asm proc | external (PUBLIC) |
| [cmp_sel_address](/functions/win31-core-kernel/cmp-sel-address-6f243867) | 1581 | asm proc | external (PUBLIC) |
| [far_get_arena_pointer](/functions/win31-core-kernel/far-get-arena-pointer-9bd71807) | 1614 | asm proc | external (PUBLIC) |
| [get_arena_pointer](/functions/win31-core-kernel/get-arena-pointer-89736660) | 1620 | asm proc | external (PUBLIC) |
| [FarAssociateSelector](/functions/win31-core-kernel/farassociateselector-477f237e) | 1690 | asm proc | external (PUBLIC) |
| [AssociateSelector](/functions/win31-core-kernel/associateselector-e13a7471) | 1697 | asm proc | external (PUBLIC) |
| [get_selector_association](/functions/win31-core-kernel/get-selector-association-e8287abf) | 1755 | asm proc | external (PUBLIC) |
| [pdref](/functions/win31-core-kernel/pdref-c041c1de) | 1827 | asm proc | external (PUBLIC) |
| [get_rover_2](/functions/win31-core-kernel/get-rover-2-96a4508b) | 1952 | asm proc | external (PUBLIC) |
| [get_blotto](/functions/win31-core-kernel/get-blotto-63d1302a) | 2017 | asm proc | external (PUBLIC) |
| [far_get_temp_sel](/functions/win31-core-kernel/far-get-temp-sel-30ecf69f) | 2086 | asm proc | external (PUBLIC) |
| [get_temp_sel](/functions/win31-core-kernel/get-temp-sel-6d9d17a4) | 2092 | asm proc | external (PUBLIC) |
| [far_free_temp_sel](/functions/win31-core-kernel/far-free-temp-sel-db573371) | 2141 | asm proc | external (PUBLIC) |
| [IPrestoChangoSelector](/functions/win31-core-kernel/iprestochangoselector-3311907a) | 2165 | asm proc | external (PUBLIC) |
| [pmnum](/functions/win31-core-kernel/pmnum-d5dddaff) | 2243 | asm proc | external (PUBLIC) |
| [LongPtrAdd](/functions/win31-core-kernel/longptradd-cb5bff61) | 2321 | asm proc | external (PUBLIC) |
| [SetSelectorBase](/functions/win31-core-kernel/setselectorbase-450529cd) | 2403 | asm proc | external (PUBLIC) |
| [GetSelectorLimit](/functions/win31-core-kernel/getselectorlimit-1d2565b8) | 2447 | asm proc | external (PUBLIC) |
| [SetSelectorLimit](/functions/win31-core-kernel/setselectorlimit-b32f5f68) | 2486 | asm proc | external (PUBLIC) |
| [SelectorAccessRights](/functions/win31-core-kernel/selectoraccessrights-22a2de15) | 2532 | asm proc | external (PUBLIC) |
| [GetAccessWord](/functions/win31-core-kernel/getaccessword-ed210cd2) | 2571 | asm proc | external (PUBLIC) |
| [SetAccessWord](/functions/win31-core-kernel/setaccessword-4ee81977) | 2593 | asm proc | external (PUBLIC) |
| [GetSelectorCount](/functions/win31-core-kernel/getselectorcount-d558f346) | 2612 | asm proc | external (PUBLIC) |
| [IGlobalPageLock](/functions/win31-core-kernel/iglobalpagelock-99fdc668) | 2652 | asm proc | external (PUBLIC) |
| [IGlobalPageUnlock](/functions/win31-core-kernel/iglobalpageunlock-0bfdf601) | 2691 | asm proc | external (PUBLIC) |
| [ChangeROMHandle](/functions/win31-core-kernel/changeromhandle-78f8970e) | 2731 | asm proc | external (PUBLIC) |
| [CloneROMSelector](/functions/win31-core-kernel/cloneromselector-8ee5c07e) | 2796 | asm proc | external (PUBLIC) |
| [SetKernelCSDwordProc](/functions/win31-core-kernel/setkernelcsdwordproc-eaeaaf23) | 2852 | asm proc | external (PUBLIC) |
| [GetKernelDataSeg](/functions/win31-core-kernel/getkerneldataseg-39d83c29) | 2867 | asm proc | external (PUBLIC) |
| [SetKernelDSProc](/functions/win31-core-kernel/setkerneldsproc-f1e75f25) | 2873 | asm proc | external (PUBLIC) |
| [SetKernelESProc](/functions/win31-core-kernel/setkernelesproc-a5576726) | 2879 | asm proc | external (PUBLIC) |
| [CheckKernelDSProc](/functions/win31-core-kernel/checkkerneldsproc-9784977d) | 2885 | asm proc | external (PUBLIC) |
| [FarGetOwner](/functions/win31-core-kernel/fargetowner-4731950f) | 2899 | asm proc | external (PUBLIC) |
| [GetOwner](/functions/win31-core-kernel/getowner-2f077880) | 2905 | asm proc | external (PUBLIC) |
| [FarSetOwner](/functions/win31-core-kernel/farsetowner-e9836fa8) | 2927 | asm proc | external (PUBLIC) |
| [SetOwner](/functions/win31-core-kernel/setowner-14ee9178) | 2937 | asm proc | external (PUBLIC) |
| [FarSetROMOwner](/functions/win31-core-kernel/farsetromowner-3e561548) | 2967 | asm proc | external (PUBLIC) |
| [SetROMOwner](/functions/win31-core-kernel/setromowner-2a067de0) | 2974 | asm proc | external (PUBLIC) |
| [GetROMOwner](/functions/win31-core-kernel/getromowner-89b7a270) | 2987 | asm proc | external (PUBLIC) |
| [FarIsROMObject](/functions/win31-core-kernel/farisromobject-50583218) | 3028 | asm proc | external (PUBLIC) |
| [IsROMObject](/functions/win31-core-kernel/isromobject-fccaa350) | 3034 | asm proc | external (PUBLIC) |
| [FarValidatePointer](/functions/win31-core-kernel/farvalidatepointer-e7ed76fc) | 3080 | asm proc | external (PUBLIC) |
| [ValidatePointer](/functions/win31-core-kernel/validatepointer-5b43132e) | 3086 | asm proc | external (PUBLIC) |
| [SelToSeg](/functions/win31-core-kernel/seltoseg-3c97a9ee) | 3106 | asm proc | external (PUBLIC) |
| [SegToSelector](/functions/win31-core-kernel/segtoselector-b59bf11f) | 3115 | asm proc | external (PUBLIC) |
| [set_discarded_sel_owner](/functions/win31-core-kernel/set-discarded-sel-owner-2fb43639) | 3147 | asm proc | external (PUBLIC) |
| [SetResourceOwner](/functions/win31-core-kernel/setresourceowner-c140676b) | 3185 | asm proc | external (PUBLIC) |
| [DPMIProc](/functions/win31-core-kernel/dpmiproc-c9c1521f) | 3234 | asm proc | external (PUBLIC) |
| [CheckROMSelector](/functions/win31-core-kernel/checkromselector-d689faaf) | 3359 | asm proc | external (PUBLIC) |

## Function-like macros

| Macro | Parameters | Line |
| --- | --- | --- |
| `MovsDsc` | () | 12 |
| `CheckDS` | () | 19 |
| `CheckLDT` | (selector) | 30 |
| `DPMICALL` | (callno) | 39 |
