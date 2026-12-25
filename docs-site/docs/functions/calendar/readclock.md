---
title: "ReadClock function reference · WIN31-docs"
description: "**** ReadClock Note - preserve SI and DI since we cannot be sure that they will not be changed by Defined in WIN31/APPS/CALENDAR/CALDT.ASM lines 33 to 54 in"
keywords: ["ReadClock", "ReadClock", "calendar", "Assembly (MASM)", "WIN31-docs", "API reference"]
slug: "/functions/calendar/readclock"
sidebar_label: "ReadClock"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "ReadClock function reference \u00b7 WIN31-docs", "name": "ReadClock", "description": "**** ReadClock Note - preserve SI and DI since we cannot be sure that they will not be changed by Defined in WIN31/APPS/CALENDAR/CALDT.ASM lines 33 to 54 in", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/readclock", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "ReadClock", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/readclock"}]}, {"@type": "SoftwareSourceCode", "name": "ReadClock", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "Assembly (MASM)", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALDT.ASM#L33-L54"}]}`}</script>
</Head>

# `ReadClock`

**** ReadClock Note - preserve SI and DI since we cannot be sure that they will not be changed by the DOS calls, and the C Compiler uses them for register variables (so callers of ReadClock may be…

## Metadata

| Field | Value |
| --- | --- |
| Language | Assembly (MASM) |
| File | [WIN31/APPS/CALENDAR/CALDT.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALDT.ASM#L33-L54) |
| Line range | 33–54 |
| Module | [calendar](/modules/calendar) |
| Linkage | public |
| Kind | asm-proc |
| Build conditions | None detected |
| Source hash (SHA-256) | `b7e206b3dec2bfc7…` |
| Symbol ID | `ReadClock-45c19357` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L421), lines 421–421

## Signature

```nasm
ReadClock cProc <PUBLIC, FAR> <si, di>
```

## Full definition

```nasm
cProc     ReadClock, <PUBLIC, FAR>, <si, di>
          parmW  <pd3, ptm>

cBegin
          call      getdat              ;Read date from system.
          mov       ah,2ch              ;Read time from system.
          int       21h
          mov       al,60               ;tm = 60 * hour + minute.
          mul       ch
          add       al,cl
          adc       ah,0
          mov       bx,ptm
          mov       [bx],ax
          or        ch,cl               ;Less than one minute after
                                        ;midnight?
          jne       timdatex            ;No.
          call      getdat              ;Yes, refetch the date to be sure
                                        ;the time and date are for the same
                                        ;same day.

timdatex:
cEnd
```

_Dialect note: this is MASM syntax; highlighted with the closest available Prism grammar (NASM)._

## Description

**** ReadClock Note - preserve SI and DI since we cannot be sure that they will not be changed by the DOS calls, and the C Compiler uses them for register variables (so callers of ReadClock may be using these registers and therefore need them preserved).

### Parameters

| Parameter | Notes |
| --- | --- |
| `pd3` | Declared as `parmW pd3`. See the source comment above. |
| `ptm` | Declared as `parmW ptm`. See the source comment above. |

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

- Registers referenced in the body: `al`, `ah`, `ax`, `bx`, `cl`, `ch`, `si`, `di`.
- Declared signature line: `ReadClock cProc \<PUBLIC, FAR\> \<si, di\>` (calling-convention flags, if any, are those written there).
- Stack effect beyond any `ret N` visible in the full definition above is not stated in the source.

- Behaviour summary is taken from the comment block preceding the definition in the source.
- Assembly particulars are read from the body below (registers referenced, public linkage, stack effect).
- Registers referenced in the body: `al`, `ah`, `ax`, `bx`, `cl`, `ch`, `si`, `di`.
- No immediate stack adjustment (`ret N`) is visible in the body.
- Software interrupts invoked in the body: `int 21h`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| CalInit | [WIN31/APPS/CALENDAR/CALINIT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALINIT.C#L565) | 565 | call | confirmed |
| CalTimer | [WIN31/APPS/CALENDAR/CALMAIN.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMAIN.C#L207) | 207 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L421) | 421 | call | confirmed |

## Usage examples

```nasm
// File: WIN31/APPS/CALENDAR/CALINIT.C, line 565

     /* Fetch the current date and time. */
     ReadClock(&vd3Cur, &vftCur.tm);
     vftCur.dt = DtFromPd3 (&vd3Cur);

```

```nasm
// File: WIN31/APPS/CALENDAR/CALMAIN.C, line 207

    /* Fetch the date and time. */
    ReadClock (&d3New, &tmNew);

    /* See if the time or date has changed.  Note that it's necessary
```

```nasm
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 421

/* From callib.asm : */
VOID PASCAL far ReadClock (D3 *, TM *);
BOOL PASCAL     FDosDelete (char *);
BOOL PASCAL     FDosRename (char *, char *);
```

## Calls

No calls to documented-scope functions were detected in this body.

## Related

- [mylmul](/functions/calendar/mylmul) (`WIN31/APPS/CALENDAR/CALDT.ASM:74`)
