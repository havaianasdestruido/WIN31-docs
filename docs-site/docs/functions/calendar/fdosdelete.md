---
title: "FDosDelete function reference · WIN31-docs"
description: "**** FDosDelete - delete the specified disk file. Defined in WIN31/APPS/CALENDAR/CALLIB.ASM lines 24 to 35 in the calendar module of WIN31-docs."
keywords: ["FDosDelete", "FDosDelete", "calendar", "Assembly (MASM)", "WIN31-docs", "API reference"]
slug: "/functions/calendar/fdosdelete"
sidebar_label: "FDosDelete"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "FDosDelete function reference \u00b7 WIN31-docs", "name": "FDosDelete", "description": "**** FDosDelete - delete the specified disk file. Defined in WIN31/APPS/CALENDAR/CALLIB.ASM lines 24 to 35 in the calendar module of WIN31-docs.", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/fdosdelete", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "FDosDelete", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/fdosdelete"}]}, {"@type": "SoftwareSourceCode", "name": "FDosDelete", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "Assembly (MASM)", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALLIB.ASM#L24-L35"}]}`}</script>
</Head>

# `FDosDelete`

**** FDosDelete - delete the specified disk file.

## Metadata

| Field | Value |
| --- | --- |
| Language | Assembly (MASM) |
| File | [WIN31/APPS/CALENDAR/CALLIB.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALLIB.ASM#L24-L35) |
| Line range | 24–35 |
| Module | [calendar](/modules/calendar) |
| Linkage | public |
| Kind | asm-proc |
| Build conditions | None detected |
| Source hash (SHA-256) | `eb2394aea1976c96…` |
| Symbol ID | `FDosDelete-259a2ba6` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L422), lines 422–422

## Signature

```nasm
FDosDelete cProc <PUBLIC, FAR> <si, di>
```

## Full definition

```nasm
cProc     FDosDelete, <PUBLIC, FAR>, <si, di>
          parmW  <szFileName>

cBegin
          mov     dx,szFileName
          mov     ah,41h
          int     21h
          mov     ax,1             ;Assume success.
          jnc     delfin
          xor     ax,ax            ;Error - return FALSE.
delfin:
cEnd
```

_Dialect note: this is MASM syntax; highlighted with the closest available Prism grammar (NASM)._

## Description

**** FDosDelete - delete the specified disk file. Return TRUE (1) if file is successfully deleted, FALSE (0) if not.

### Parameters

| Parameter | Notes |
| --- | --- |
| `szFileName` | Declared as `parmW szFileName`. See the source comment above. |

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

- Registers referenced in the body: `ah`, `ax`, `dx`, `si`, `di`.
- Declared signature line: `FDosDelete cProc \<PUBLIC, FAR\> \<si, di\>` (calling-convention flags, if any, are those written there).
- Stack effect beyond any `ret N` visible in the full definition above is not stated in the source.

- Behaviour summary is taken from the comment block preceding the definition in the source.
- Assembly particulars are read from the body below (registers referenced, public linkage, stack effect).
- Registers referenced in the body: `ah`, `ax`, `dx`, `si`, `di`.
- No immediate stack adjustment (`ret N`) is visible in the body.
- Software interrupts invoked in the body: `int 21h`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| FSaveFile | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L319) | 319 | call | confirmed |
| FSaveFile | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L345) | 345 | call | confirmed |
| FSaveFile | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L418) | 418 | call | confirmed |
| FDeleteFile | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L776) | 776 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L422) | 422 | call | confirmed |

## Usage examples

```nasm
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 319
           {
           _lclose (FileHandle);
           FDosDelete (OFStruct [IDFILEORIGINAL].szPathName);
           }

```

```nasm
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 345

          if (!fOverwrite)
              FDosDelete(szOemFileSpec);

          szFileSpec = OFStruct [IDFILENEW].szPathName;
```

```nasm
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 418
      */
     if (!fOverwrite)
         FDosDelete(szOemFileSpec);


```

```nasm
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 776

         wErrorMode = SetErrorMode(1);  /* No kernel network error dialogs */
         fOk = FDosDelete (OFStruct [idFile].szPathName);
         SetErrorMode(wErrorMode);
       }
```

```nasm
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 422
/* From callib.asm : */
VOID PASCAL far ReadClock (D3 *, TM *);
BOOL PASCAL     FDosDelete (char *);
BOOL PASCAL     FDosRename (char *, char *);
int  PASCAL     GetCurDrive (VOID);
```

## Calls

No calls to documented-scope functions were detected in this body.

## Related

- [FDosRename](/functions/calendar/fdosrename) (`WIN31/APPS/CALENDAR/CALLIB.ASM:42`)
- [GetCurDrive](/functions/calendar/getcurdrive) (`WIN31/APPS/CALENDAR/CALLIB.ASM:62`)
