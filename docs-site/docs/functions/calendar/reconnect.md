---
title: "Reconnect function reference · WIN31-docs"
description: "Reconnect - reconnect DRs with their DDs, and make sure the selected date is in memory. Defined in WIN31/APPS/CALENDAR/CALFILE2.C lines 443 to 497 in the"
keywords: ["Reconnect", "Reconnect", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/reconnect"
sidebar_label: "Reconnect"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "Reconnect function reference \u00b7 WIN31-docs", "name": "Reconnect", "description": "Reconnect - reconnect DRs with their DDs, and make sure the selected date is in memory. Defined in WIN31/APPS/CALENDAR/CALFILE2.C lines 443 to 497 in the", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/reconnect", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "Reconnect", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/reconnect"}]}, {"@type": "SoftwareSourceCode", "name": "Reconnect", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L443-L497"}]}`}</script>
</Head>

# `Reconnect`

Reconnect - reconnect DRs with their DDs, and make sure the selected date is in memory.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L443-L497) |
| Line range | 443–497 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `c5dccd9502d9cd5b…` |
| Symbol ID | `Reconnect-4c4f9cb1` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L350), lines 350–350

## Signature

```c
VOID PASCAL Reconnect (fSaveOk) BOOL fSaveOk; /* FALSE if Save failed, TRUE if Save succeeded. */
```

## Full definition

```c
VOID PASCAL Reconnect (fSaveOk)
     BOOL fSaveOk;       /* FALSE if Save failed, TRUE if Save succeeded. */
     {
     register int idr;
     register DR *pdr;
     int  itdd;
     HWND   hwndFocus;

     /* Look at all the DRs. */
     for (idr = 0; idr < CDR; idr++)
          {
          /* Get a pointer to the DR. */
          pdr = PdrLock (idr);

          /* Skip over DRs that are not in use. */
          if (pdr -> dt != DTNIL)
               {
               /* Reconnect it to its DD.  Note that there must be a
                  DD for it since when FFlushDr deleted a DD it had
                  already marked the DR as free (which this one is not).
               */
               FSearchTdd (pdr -> dt, &itdd);
               (TddLock () + itdd) -> idr = idr;
               TddUnlock ();

               /* If the Save succeeded then the DR is now clean.  If
                  it failed we leave the dirty flag alone (it could be
                  be either dirty or clean, depending on it's state
                  before the Save was attempted).
               */
               if (fSaveOk)
                    pdr -> fDirty = FALSE;
               }

          DrUnlock (idr);
          }

     /* We need to make sure the selected date is in memory.  We know
        that this call to FGetDateDr cannot fail since the date is
        already in one of the DRs we just reconnected, or it has no
        data associated with it.  In either case, it cannot require
        a disk read so no error can occur.  It may no longer be in the
        tdd (FFlushDr may have deleted it), but in that case FGetDateDr
        will build a new DD for it, and we know there will be room for
        the new DD since it was in the tdd before the Save started
        and the DD could only have gotten smaller not larger.
        Also note that FGetDateDr will not have to kick out another
        date since the selected date was in a DR before the Save and
        we have not reassigned any of them, so no disk writes will
        be done either.  So no errors can occur.
     */
     hwndFocus = GetFocus();
     FGetDateDr (DtFromPd3 (&vd3Sel));
     CalSetFocus(hwndFocus);
     }
```

## Description

Reconnect - reconnect DRs with their DDs, and make sure the selected date is in memory. ***/

### Parameters

| Parameter | Notes |
| --- | --- |
| `fSaveOk` | Declared as `fSaveOk`. See the source comment above. |

### Returns

Returns a value of the declared type `VOID`.

### Side effects

Not stated in the source comments; see the calls and globals referenced in the body (above).

### Memory ownership

Not stated in the source comments.

### Thread safety

Not stated in the source comments.

### Interrupt safety

Not stated in the source comments.

### Complexity

Not stated in the source comments.

- Behaviour summary is taken from the comment block preceding the definition in the source.
- Global(s) declared for this file referenced by name in the body: `pdr`, `fSaveOk`.
- Calls detected in the body (see Calls section): `pdrlock`, `fsearchtdd`, `tddlock`, `tddunlock`, `drunlock`, `fgetdatedr`, `dtfrompd3`, `calsetfocus`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| FSaveFile | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L293) | 293 | call | confirmed |
| FSaveFile | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L422) | 422 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L350) | 350 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 293

     /* Reconnect the DRs with their DDs. */
     Reconnect (TRUE);


```

```c
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 422

     /* Reconnect the DRs with their DDs. */
     Reconnect (FALSE);

error1:   /* Error attempting to create the new file. */
```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 350
BOOL PASCAL     FCopyToNewFile (int, DR *, DD *, DD *);
BOOL PASCAL     FSaveFile (char *, BOOL);
VOID PASCAL     Reconnect (BOOL);
int  PASCAL     GetDrive (char *);
char * PASCAL   PchFileName (char *);
```

## Calls

- [CalSetFocus](/functions/calendar/calsetfocus) — `VOID PASCAL far CalSetFocus (hwnd) HWND hwnd;`
- [DrUnlock](/functions/calendar/drunlock) — `VOID PASCAL DrUnlock (idr) int idr;`
- [DtFromPd3](/functions/calendar/dtfrompd3) — `DT PASCAL far DtFromPd3 (pd3) D3 *pd3;`
- [FGetDateDr](/functions/calendar/fgetdatedr) — `BOOL PASCAL FGetDateDr (dtTarget) DT dtTarget;`
- [FSearchTdd](/functions/calendar/fsearchtdd) — `BOOL PASCAL FSearchTdd (dt, pitdd) DT dt; /* Input - Date to search for. */ int *pitdd; /* Output - index of match or insertion point if no match. */`
- [PdrLock](/functions/calendar/pdrlock) — `DR * PASCAL PdrLock (idr) int idr;`
- [TddLock](/functions/calendar/tddlock) — `DD * PASCAL TddLock ()`
- [TddUnlock](/functions/calendar/tddunlock) — `VOID PASCAL TddUnlock ()`

## Related

- [FCopyToNewFile](/functions/calendar/fcopytonewfile) (`WIN31/APPS/CALENDAR/CALFILE2.C:34`)
- [FSaveFile](/functions/calendar/fsavefile) (`WIN31/APPS/CALENDAR/CALFILE2.C:155`)
- [GetDrive](/functions/calendar/getdrive) (`WIN31/APPS/CALENDAR/CALFILE2.C:506`)
- [FFlushDr](/functions/calendar/fflushdr) (`WIN31/APPS/CALENDAR/CALFILE2.C:540`)
- [FCloseFile](/functions/calendar/fclosefile) (`WIN31/APPS/CALENDAR/CALFILE2.C:639`)
- [FWriteHeader](/functions/calendar/fwriteheader) (`WIN31/APPS/CALENDAR/CALFILE2.C:661`)
- [FWriteFile](/functions/calendar/fwritefile) (`WIN31/APPS/CALENDAR/CALFILE2.C:717`)
- [FDeleteFile](/functions/calendar/fdeletefile) (`WIN31/APPS/CALENDAR/CALFILE2.C:760`)
- [FReopenFile](/functions/calendar/freopenfile) (`WIN31/APPS/CALENDAR/CALFILE2.C:786`)
- [SetTitle](/functions/calendar/settitle) (`WIN31/APPS/CALENDAR/CALFILE2.C:800`)
- [FCondClose](/functions/calendar/fcondclose) (`WIN31/APPS/CALENDAR/CALFILE2.C:846`)
- [CleanSlate](/functions/calendar/cleanslate) (`WIN31/APPS/CALENDAR/CALFILE2.C:861`)
- [OpenCal](/functions/calendar/opencal) (`WIN31/APPS/CALENDAR/CALFILE2.C:942`)
- [OpenCal](/functions/calendar/opencal-2) (`WIN31/APPS/CALENDAR/CALFILE2.C:974`)
- [LoadCal](/functions/calendar/loadcal) (`WIN31/APPS/CALENDAR/CALFILE2.C:1021`)
- [PFileInPath](/functions/calendar/pfileinpath) (`WIN31/APPS/CALENDAR/CALFILE2.C:1218`)
