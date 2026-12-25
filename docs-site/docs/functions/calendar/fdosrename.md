---
title: "FDosRename function reference · WIN31-docs"
description: "**** FDosRename - rename the specified disk file. Defined in WIN31/APPS/CALENDAR/CALLIB.ASM lines 42 to 56 in the calendar module of WIN31-docs."
keywords: ["FDosRename", "FDosRename", "calendar", "Assembly (MASM)", "WIN31-docs", "API reference"]
slug: "/functions/calendar/fdosrename"
sidebar_label: "FDosRename"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "FDosRename function reference \u00b7 WIN31-docs", "name": "FDosRename", "description": "**** FDosRename - rename the specified disk file. Defined in WIN31/APPS/CALENDAR/CALLIB.ASM lines 42 to 56 in the calendar module of WIN31-docs.", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/fdosrename", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "FDosRename", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/fdosrename"}]}, {"@type": "SoftwareSourceCode", "name": "FDosRename", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "Assembly (MASM)", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALLIB.ASM#L42-L56"}]}`}</script>
</Head>

# `FDosRename`

**** FDosRename - rename the specified disk file.

## Metadata

| Field | Value |
| --- | --- |
| Language | Assembly (MASM) |
| File | [WIN31/APPS/CALENDAR/CALLIB.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALLIB.ASM#L42-L56) |
| Line range | 42–56 |
| Module | [calendar](/modules/calendar) |
| Linkage | public |
| Kind | asm-proc |
| Build conditions | None detected |
| Source hash (SHA-256) | `bb13583b3ef59ed8…` |
| Symbol ID | `FDosRename-1f952722` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L423), lines 423–423

## Signature

```nasm
FDosRename cProc <PUBLIC, FAR> <si, di>
```

## Full definition

```nasm
cProc     FDosRename, <PUBLIC, FAR>, <si, di>
          parmW  <szOld, szNew>

cBegin
          mov     dx,szOld    ;DS:DX = old file descriptor.
          push    ds          ;ES:DI = new file descriptor.
          pop     es
          mov     di,szNew
          mov     ah,56h
          int     21h
          mov     ax,1        ;Assume success, return TRUE.
          jnc     renfin
          xor     ax,ax       ;Error - return FALSE.
renfin:
cEnd
```

_Dialect note: this is MASM syntax; highlighted with the closest available Prism grammar (NASM)._

## Description

**** FDosRename - rename the specified disk file. Return TRUE (1) if file is successfully renamed, FALSE (0) if not.

### Parameters

| Parameter | Notes |
| --- | --- |
| `szOld` | Declared as `parmW szOld`. See the source comment above. |
| `szNew` | Declared as `parmW szNew`. See the source comment above. |

### Returns

No value is returned (the declaration has no non-void return type).

### Side effects

See registers/interrupts noted above; no other side effects are stated in the source comments.

### Memory ownership

Not stated in the source comments.

### Thread safety

Not stated in the source comments.

### Interrupt safety

Not stated in the source comments.

### Complexity

Not stated in the source comments.

### Assembly particulars

- Registers referenced in the body: `ah`, `ax`, `dx`, `si`, `di`, `ds`, `es`.
- Declared signature line: `FDosRename cProc \<PUBLIC, FAR\> \<si, di\>` (calling-convention flags, if any, are those written there).
- Stack effect beyond any `ret N` visible in the full definition above is not stated in the source.

- Behaviour summary is taken from the comment block preceding the definition in the source.
- Assembly particulars are read from the body below (registers referenced, public linkage, stack effect).
- Registers referenced in the body: `ah`, `ax`, `dx`, `si`, `di`, `ds`, `es`.
- No immediate stack adjustment (`ret N`) is visible in the body.
- Software interrupts invoked in the body: `int 21h`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| FSaveFile | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L326) | 326 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L423) | 423 | call | confirmed |

## Usage examples

```nasm
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 326
     FCloseFile (IDFILENEW);

     if (!fOk || !FDosRename (OFStruct [IDFILENEW].szPathName, szOemFileSpec))
          {
          /* Could not rename the file.  Tell the user that his data is
```

```nasm
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 423
VOID PASCAL far ReadClock (D3 *, TM *);
BOOL PASCAL     FDosDelete (char *);
BOOL PASCAL     FDosRename (char *, char *);
int  PASCAL     GetCurDrive (VOID);
LONG PASCAL far mylmul(int, int);
```

## Calls

No calls to documented-scope functions were detected in this body.

## Related

- [FDosDelete](/functions/calendar/fdosdelete) (`WIN31/APPS/CALENDAR/CALLIB.ASM:24`)
- [GetCurDrive](/functions/calendar/getcurdrive) (`WIN31/APPS/CALENDAR/CALLIB.ASM:62`)
