---
title: "GetCurDrive function reference · WIN31-docs"
description: "**** GetCurDrive - return the current drive. Defined in WIN31/APPS/CALENDAR/CALLIB.ASM lines 62 to 68 in the calendar module of WIN31-docs."
keywords: ["GetCurDrive", "GetCurDrive", "calendar", "Assembly (MASM)", "WIN31-docs", "API reference"]
slug: "/functions/calendar/getcurdrive"
sidebar_label: "GetCurDrive"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "GetCurDrive function reference \u00b7 WIN31-docs", "name": "GetCurDrive", "description": "**** GetCurDrive - return the current drive. Defined in WIN31/APPS/CALENDAR/CALLIB.ASM lines 62 to 68 in the calendar module of WIN31-docs.", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/getcurdrive", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "GetCurDrive", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/getcurdrive"}]}, {"@type": "SoftwareSourceCode", "name": "GetCurDrive", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "Assembly (MASM)", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALLIB.ASM#L62-L68"}]}`}</script>
</Head>

# `GetCurDrive`

**** GetCurDrive - return the current drive.

## Metadata

| Field | Value |
| --- | --- |
| Language | Assembly (MASM) |
| File | [WIN31/APPS/CALENDAR/CALLIB.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALLIB.ASM#L62-L68) |
| Line range | 62–68 |
| Module | [calendar](/modules/calendar) |
| Linkage | public |
| Kind | asm-proc |
| Build conditions | None detected |
| Source hash (SHA-256) | `8af505372a1ce954…` |
| Symbol ID | `GetCurDrive-18252afb` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L424), lines 424–424

## Signature

```nasm
GetCurDrive cProc <PUBLIC, FAR> <si, di>
```

## Full definition

```nasm
cProc     GetCurDrive, <PUBLIC, FAR>, <si, di>
cBegin
          mov     ah,19h
          int     21h
          add     al,"A"
          mov     ah,0
cEnd
```

_Dialect note: this is MASM syntax; highlighted with the closest available Prism grammar (NASM)._

## Description

**** GetCurDrive - return the current drive.

### Parameters

This function declares no parameters.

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

- Registers referenced in the body: `al`, `ah`, `si`, `di`.
- Declared signature line: `GetCurDrive cProc \<PUBLIC, FAR\> \<si, di\>` (calling-convention flags, if any, are those written there).
- Stack effect beyond any `ret N` visible in the full definition above is not stated in the source.

- Behaviour summary is taken from the comment block preceding the definition in the source.
- Assembly particulars are read from the body below (registers referenced, public linkage, stack effect).
- Registers referenced in the body: `al`, `ah`, `si`, `di`.
- No immediate stack adjustment (`ret N`) is visible in the body.
- Software interrupts invoked in the body: `int 21h`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| GetDrive | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L520) | 520 | call | confirmed |
| GetDrive | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L522) | 522 | call | confirmed |
| GetDrive | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L524) | 524 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L424) | 424 | call | confirmed |

## Usage examples

```nasm
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 520
#ifdef DBCS
     if( IsDBCSLeadByte(*pch) )
         return GetCurDrive();
     else
         return (*(pch + 1) == ':' ? *pch : GetCurDrive ());
```

```nasm
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 522
         return GetCurDrive();
     else
         return (*(pch + 1) == ':' ? *pch : GetCurDrive ());
#else
     return (*(pch + 1) == ':' ? *pch : GetCurDrive ());
```

```nasm
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 524
         return (*(pch + 1) == ':' ? *pch : GetCurDrive ());
#else
     return (*(pch + 1) == ':' ? *pch : GetCurDrive ());
#endif
     }
```

```nasm
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 424
BOOL PASCAL     FDosDelete (char *);
BOOL PASCAL     FDosRename (char *, char *);
int  PASCAL     GetCurDrive (VOID);
LONG PASCAL far mylmul(int, int);

```

## Calls

No calls to documented-scope functions were detected in this body.

## Related

- [FDosDelete](/functions/calendar/fdosdelete) (`WIN31/APPS/CALENDAR/CALLIB.ASM:24`)
- [FDosRename](/functions/calendar/fdosrename) (`WIN31/APPS/CALENDAR/CALLIB.ASM:42`)
