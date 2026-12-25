---
title: "3PROTECT.ASM (KERNEL)"
description: "x86 assembly file WIN31/CORE/KERNEL/3PROTECT.ASM in module WIN31/CORE/KERNEL, 3436 lines. Signature, definition, callers and call sites for 3PROTECT.ASM in…"
keywords:
  - "3PROTECT.ASM"
  - "WIN31/CORE/KERNEL"
  - "Windows 3.1 Source"
  - "source file"
slug: "/files/win31-core-kernel/3protect-asm-a0db65cc"
sidebar_label: "3PROTECT.ASM"
kind: "file"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"x86 assembly file WIN31/CORE/KERNEL/3PROTECT.ASM in module WIN31/CORE/KERNEL, 3436 lines. Signature, definition, callers and call sites for 3PROTECT.ASM in\\u2026\",\"headline\":\"3PROTECT.ASM (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"3PROTECT.ASM, WIN31/CORE/KERNEL, Windows 3.1 Source, source file\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/files/win31-core-kernel/3protect-asm-a0db65cc\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/files\",\"name\":\"Files\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/files/win31-core-kernel/3protect-asm-a0db65cc\",\"name\":\"3PROTECT.ASM\",\"position\":4}]}]"}} />
</Head>

# WIN31/CORE/KERNEL/3PROTECT.ASM

x86 assembly file WIN31/CORE/KERNEL/3PROTECT.ASM in module WIN31/CORE/KERNEL, 3436 lines.

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| Lines | 3436 |
| Bytes | 65254 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Dialect | masm-win |
| Functions defined here | 71 |
| Link to source | [WIN31/CORE/KERNEL/3PROTECT.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/3PROTECT.ASM) |

## Functions in this file

| Function | Line | Kind | Linkage |
| --- | --- | --- | --- |
| [SwitchToPMODE](/functions/win31-core-kernel/switchtopmode-a8d9f8a0) | 194 | asm proc | external (PUBLIC) |
| [LDT_Init](/functions/win31-core-kernel/ldt-init-c8fe8e16) | 361 | asm proc | external (PUBLIC) |
| [AllocSelector](/functions/win31-core-kernel/allocselector-9c25f130) | 462 | asm proc | external (PUBLIC) |
| [AllocSelectorArray](/functions/win31-core-kernel/allocselectorarray-2cf2eb8a) | 544 | asm proc | external (PUBLIC) |
| [get_sel](/functions/win31-core-kernel/get-sel-2bf2a888) | 584 | asm proc | external (PUBLIC) |
| [far_alloc_data_sel16](/functions/win31-core-kernel/far-alloc-data-sel16-bbae5508) | 801 | asm proc | external (PUBLIC) |
| [alloc_data_sel16](/functions/win31-core-kernel/alloc-data-sel16-496116a9) | 815 | asm proc | external (PUBLIC) |
| [alloc_data_sel](/functions/win31-core-kernel/alloc-data-sel-95f0f998) | 832 | asm proc | external (PUBLIC) |
| [alloc_sel](/functions/win31-core-kernel/alloc-sel-d0cd36d9) | 866 | asm proc | external (PUBLIC) |
| [IFreeSelector](/functions/win31-core-kernel/ifreeselector-3274c704) | 964 | asm proc | external (PUBLIC) |
| [free_sel](/functions/win31-core-kernel/free-sel-d7e82866) | 975 | asm proc | external (PUBLIC) |
| [FreeSelArray](/functions/win31-core-kernel/freeselarray-d34b65fe) | 1049 | asm proc | external (PUBLIC) |
| [GrowSelArray](/functions/win31-core-kernel/growselarray-15c66fef) | 1112 | asm proc | external (PUBLIC) |
| [IPrestoChangoSelector](/functions/win31-core-kernel/iprestochangoselector-d1516c06) | 1223 | asm proc | external (PUBLIC) |
| [aka](/functions/win31-core-kernel/aka-f39e099a) | 1329 | asm proc | external (PUBLIC) |
| [AllocAlias](/functions/win31-core-kernel/allocalias-4bf7ae4c) | 1370 | asm proc | external (PUBLIC) |
| [fill_in_selector_array](/functions/win31-core-kernel/fill-in-selector-array-219fcd60) | 1417 | asm proc | external (PUBLIC) |
| [GetSelectorBase](/functions/win31-core-kernel/getselectorbase-7cf6c737) | 1464 | asm proc | external (PUBLIC) |
| [get_physical_address](/functions/win31-core-kernel/get-physical-address-feb79233) | 1470 | asm proc | external (PUBLIC) |
| [get_selector_length16](/functions/win31-core-kernel/get-selector-length16-29c59ab1) | 1513 | asm proc | external (PUBLIC) |
| [set_physical_address](/functions/win31-core-kernel/set-physical-address-4f0e9f7a) | 1539 | asm proc | external (PUBLIC) |
| [set_selector_address32](/functions/win31-core-kernel/set-selector-address32-d67782ac) | 1604 | asm proc | external (PUBLIC) |
| [set_sel_limit](/functions/win31-core-kernel/set-sel-limit-1d64b532) | 1633 | asm proc | external (PUBLIC) |
| [set_selector_limit32](/functions/win31-core-kernel/set-selector-limit32-1799c331) | 1728 | asm proc | external (PUBLIC) |
| [mark_sel_NP](/functions/win31-core-kernel/mark-sel-np-cd3fe0f7) | 1756 | asm proc | external (PUBLIC) |
| [mark_sel_PRESENT](/functions/win31-core-kernel/mark-sel-present-620e25d2) | 1818 | asm proc | external (PUBLIC) |
| [cmp_sel_address](/functions/win31-core-kernel/cmp-sel-address-2af54a37) | 1930 | asm proc | external (PUBLIC) |
| [pdref](/functions/win31-core-kernel/pdref-9704d28a) | 1999 | asm proc | external (PUBLIC) |
| [get_rover_2](/functions/win31-core-kernel/get-rover-2-025d5973) | 2113 | asm proc | external (PUBLIC) |
| [get_rover_232](/functions/win31-core-kernel/get-rover-232-3e4292f0) | 2165 | asm proc | external (PUBLIC) |
| [far_get_temp_sel](/functions/win31-core-kernel/far-get-temp-sel-33c06e41) | 2190 | asm proc | external (PUBLIC) |
| [get_temp_sel](/functions/win31-core-kernel/get-temp-sel-cd4a1b5f) | 2195 | asm proc | external (PUBLIC) |
| [far_free_temp_sel](/functions/win31-core-kernel/far-free-temp-sel-c5eb3aa8) | 2230 | asm proc | external (PUBLIC) |
| [get_blotto](/functions/win31-core-kernel/get-blotto-99aa9ff6) | 2255 | asm proc | external (PUBLIC) |
| [LongPtrAdd](/functions/win31-core-kernel/longptradd-bbf96263) | 2307 | asm proc | external (PUBLIC) |
| [SetSelectorBase](/functions/win31-core-kernel/setselectorbase-c5b1701d) | 2383 | asm proc | external (PUBLIC) |
| [GetSelectorLimit](/functions/win31-core-kernel/getselectorlimit-f1a2ac88) | 2435 | asm proc | external (PUBLIC) |
| [SetSelectorLimit](/functions/win31-core-kernel/setselectorlimit-f7f2793e) | 2467 | asm proc | external (PUBLIC) |
| [SelectorAccessRights](/functions/win31-core-kernel/selectoraccessrights-389fc266) | 2521 | asm proc | external (PUBLIC) |
| [SetKernelCSDwordProc](/functions/win31-core-kernel/setkernelcsdwordproc-16a101ea) | 2551 | asm proc | external (PUBLIC) |
| [GetKernelDataSeg](/functions/win31-core-kernel/getkerneldataseg-0d3a0081) | 2566 | asm proc | external (PUBLIC) |
| [SetKernelDSProc](/functions/win31-core-kernel/setkerneldsproc-be2ff1fe) | 2572 | asm proc | external (PUBLIC) |
| [SetKernelESProc](/functions/win31-core-kernel/setkernelesproc-7e432103) | 2578 | asm proc | external (PUBLIC) |
| [PreallocArena](/functions/win31-core-kernel/preallocarena-86fd9e8d) | 2587 | asm proc | external (PUBLIC) |
| [alloc_arena_header](/functions/win31-core-kernel/alloc-arena-header-60d8a037) | 2605 | asm proc | external (PUBLIC) |
| [free_arena_header](/functions/win31-core-kernel/free-arena-header-aefa8bf8) | 2722 | asm proc | external (PUBLIC) |
| [FarAssociateSelector32](/functions/win31-core-kernel/farassociateselector32-b761e8f0) | 2742 | asm proc | external (PUBLIC) |
| [AssociateSelector32](/functions/win31-core-kernel/associateselector32-44bf9080) | 2749 | asm proc | external (PUBLIC) |
| [far_get_arena_pointer32](/functions/win31-core-kernel/far-get-arena-pointer32-53a3b06f) | 2777 | asm proc | external (PUBLIC) |
| [get_arena_pointer32](/functions/win31-core-kernel/get-arena-pointer32-0ef1e5d7) | 2783 | asm proc | external (PUBLIC) |
| [FarGetOwner](/functions/win31-core-kernel/fargetowner-28eecdd1) | 2837 | asm proc | external (PUBLIC) |
| [GetOwner](/functions/win31-core-kernel/getowner-68ce5edd) | 2843 | asm proc | external (PUBLIC) |
| [FarSetOwner](/functions/win31-core-kernel/farsetowner-0ad7dc17) | 2868 | asm proc | external (PUBLIC) |
| [SetOwner](/functions/win31-core-kernel/setowner-bebb217a) | 2878 | asm proc | external (PUBLIC) |
| [PageLockLinear](/functions/win31-core-kernel/pagelocklinear-8ce26bf9) | 2895 | asm proc | external (PUBLIC) |
| [FarValidatePointer](/functions/win31-core-kernel/farvalidatepointer-1515426d) | 2911 | asm proc | external (PUBLIC) |
| [ValidatePointer](/functions/win31-core-kernel/validatepointer-ebf935b8) | 2917 | asm proc | external (PUBLIC) |
| [SelToSeg](/functions/win31-core-kernel/seltoseg-61bbce82) | 2943 | asm proc | external (PUBLIC) |
| [SegToSelector](/functions/win31-core-kernel/segtoselector-9cdc49ef) | 2951 | asm proc | external (PUBLIC) |
| [set_discarded_sel_owner](/functions/win31-core-kernel/set-discarded-sel-owner-67dc9934) | 2984 | asm proc | external (PUBLIC) |
| [SetResourceOwner](/functions/win31-core-kernel/setresourceowner-50a42467) | 3033 | asm proc | external (PUBLIC) |
| [GetAccessWord](/functions/win31-core-kernel/getaccessword-be0318eb) | 3064 | asm proc | external (PUBLIC) |
| [DPMIProc](/functions/win31-core-kernel/dpmiproc-de981d7a) | 3082 | asm proc | external (PUBLIC) |
| [HocusROMBase](/functions/win31-core-kernel/hocusrombase-61545ab5) | 3195 | asm proc | external (PUBLIC) |
| [ChangeROMHandle](/functions/win31-core-kernel/changeromhandle-e61822ac) | 3240 | asm proc | external (PUBLIC) |
| [CloneROMSelector](/functions/win31-core-kernel/cloneromselector-adcad56d) | 3298 | asm proc | external (PUBLIC) |
| [SetROMOwner](/functions/win31-core-kernel/setromowner-d92b630a) | 3335 | asm proc | external (PUBLIC) |
| [FarSetROMOwner](/functions/win31-core-kernel/farsetromowner-b8c1bf89) | 3346 | asm proc | external (PUBLIC) |
| [GetROMOwner](/functions/win31-core-kernel/getromowner-929471ad) | 3355 | asm proc | external (PUBLIC) |
| [IsROMObject](/functions/win31-core-kernel/isromobject-4e0aea93) | 3388 | asm proc | external (PUBLIC) |
| [FarIsROMObject](/functions/win31-core-kernel/farisromobject-f6ea4874) | 3424 | asm proc | external (PUBLIC) |

## Function-like macros

| Macro | Parameters | Line |
| --- | --- | --- |
| `MovsDsc` | () | 14 |
| `CheckDS` | () | 20 |
| `CheckLDT` | (selector) | 37 |
| `DPMICALL` | (callno) | 46 |
