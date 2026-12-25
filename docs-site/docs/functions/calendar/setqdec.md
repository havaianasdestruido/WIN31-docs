---
title: "SetQdEc function reference · WIN31-docs"
description: "Function defined in WIN31/APPS/CALENDAR/CALDAY.C, lines 714–766. Defined in WIN31/APPS/CALENDAR/CALDAY.C lines 714 to 766 in the calendar module of WIN31-docs."
keywords: ["SetQdEc", "SetQdEc", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/setqdec"
sidebar_label: "SetQdEc"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "SetQdEc function reference \u00b7 WIN31-docs", "name": "SetQdEc", "description": "Function defined in WIN31/APPS/CALENDAR/CALDAY.C, lines 714\u2013766. Defined in WIN31/APPS/CALENDAR/CALDAY.C lines 714 to 766 in the calendar module of WIN31-docs.", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/setqdec", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "SetQdEc", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/setqdec"}]}, {"@type": "SoftwareSourceCode", "name": "SetQdEc", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALDAY.C#L714-L766"}]}`}</script>
</Head>

# `SetQdEc`

> **Inferred summary** (no descriptive comment precedes this definition in the source): Function defined in WIN31/APPS/CALENDAR/CALDAY.C, lines 714–766.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALDAY.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALDAY.C#L714-L766) |
| Line range | 714–766 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `7cd4ab9e4757ca89…` |
| Symbol ID | `SetQdEc-ef07f140` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L251), lines 251–251

## Signature

```c
VOID PASCAL far SetQdEc (ln) int ln;
```

## Full definition

```c
VOID PASCAL far SetQdEc (ln)

int  ln;

     {

     register BYTE *pbTqr;
     register char *pchQd;
     WORD otqr;
     RECT rc;
     int nOldLn = vlnCur;  /* Bug #6932: invalidate after resetting focus */

     /* Store edits for current appointment description. */
     if (vhwndFocus == vhwnd3)
	  CalSetFocus ((HWND)NULL);

     /* Set the new current ln. */
     vlnCur = ln;

     /* do this to fix bug when scrolling before window is
      * actually painted on screen.  the movewindow below
      * forces the parents update region to clip out where
      * the child window was, and it would not get erased.
      * if in the scrollup/dn code, don't do the update or
      * you get an unnecessary flash.  vfUpdate will be false.
      * 27-Oct-1987. davidhab.
      */
     if (vfUpdate && GetUpdateRect(vhwnd2B, (LPRECT)&rc, FALSE)) {
        GetWindowRect(vhwnd3, (LPRECT)&rc);
        UpdateWindow(vhwnd2B);
     }

     MoveWindow (vhwnd3, vxcoQdFirst, YcoFromLn (ln),
      vxcoQdMax - vxcoQdFirst , vcyFont, FALSE);

     pbTqr = PbTqrLock ();
     pchQd = "";
     if ((otqr = vtld [ln].otqr) != OTQRNIL)
	  pchQd = (char *)(pbTqr + otqr + CBQRHEAD);
     /*SendMessage (vhwnd3, WM_SETREDRAW, FALSE, 0L);*/
     SetEcText(vhwnd3, pchQd);
     /*SendMessage (vhwnd3, WM_SETREDRAW, TRUE, 0L);
     ValidateRect (vhwnd3, (LPRECT)NULL);*/
     DrUnlockCur ();

     /* If not in the notes area, give the focus to the appointment
	description edit control.
     */
     if (vhwndFocus == vhwnd3)
          CalSetFocus (vhwnd3);

     InvalidateParentQdEc (nOldLn);  /* Bug 6932: redraw over old focus */
     }
```

## Description

No descriptive comment precedes this function in the source. The description below is limited to facts read from its signature and body; anything not stated there is marked as such.

### Parameters

| Parameter | Notes |
| --- | --- |
| `ln` | Declared in the signature as `ln`. No further role is stated in the source comments. |

### Returns

Returns a value of the declared type `VOID PASCAL far`.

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

- Summary marked **Inferred** from the file header/signature only — no descriptive comment precedes this definition.
- Global(s) declared for this file referenced by name in the body: `vfUpdate`, `PASCAL`, `PASCAL`, `PASCAL`, `code`, `ln`, `ln`, `ln`.
- Calls detected in the body (see Calls section): `calsetfocus`, `ycofromln`, `pbtqrlock`, `setectext`, `drunlockcur`, `invalidateparentqdec`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| (file scope) | [WIN31/APPS/CALENDAR/CAL.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CAL.C#L471) | 471 | call | confirmed |
| SwitchToDate | [WIN31/APPS/CALENDAR/CALDAY.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALDAY.C#L112) | 112 | call | confirmed |
| FScrollDay | [WIN31/APPS/CALENDAR/CALDAY.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALDAY.C#L419) | 419 | call | confirmed |
| FScrollDay | [WIN31/APPS/CALENDAR/CALDAY.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALDAY.C#L422) | 422 | call | confirmed |
| ScrollDownDay | [WIN31/APPS/CALENDAR/CALDAY.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALDAY.C#L515) | 515 | call | confirmed |
| ScrollUpDay | [WIN31/APPS/CALENDAR/CALDAY.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALDAY.C#L632) | 632 | call | confirmed |
| FKeyFiltered | [WIN31/APPS/CALENDAR/CALMAIN.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMAIN.C#L133) | 133 | call | confirmed |
| FKeyFiltered | [WIN31/APPS/CALENDAR/CALMAIN.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMAIN.C#L146) | 146 | call | confirmed |
| SpecialTimeFin | [WIN31/APPS/CALENDAR/CALSPECL.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALSPECL.C#L202) | 202 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L251) | 251 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CAL.C, line 471
			    UpdateWindow (vhwnd0);

			    SetQdEc (lnT);
			 }

```

```c
// File: WIN31/APPS/CALENDAR/CALDAY.C, line 112

     FillTld (vtmStart);
     SetQdEc (0);

     /* If focus is on notes area put it there.  Otherwise it has already
```

```c
// File: WIN31/APPS/CALENDAR/CALDAY.C, line 419

#if DISABLE
	       SetQdEc (0);
#endif
	       SetDayScrollPos (posNew);
```

```c
// File: WIN31/APPS/CALENDAR/CALDAY.C, line 422
#endif
	       SetDayScrollPos (posNew);
               SetQdEc(posNew - GetScrollPos(vhwnd2B, SB_VERT));
	       InvalidateRect (vhwnd2B, (LPRECT)NULL, TRUE);
	       break;
```

```c
// File: WIN31/APPS/CALENDAR/CALDAY.C, line 515

     vfUpdate = FALSE;
     SetQdEc (ln);
     vfUpdate = TRUE;

```

```c
// File: WIN31/APPS/CALENDAR/CALDAY.C, line 632

     vfUpdate = FALSE;
     SetQdEc (ln);
     vfUpdate = TRUE;

```

```c
// File: WIN31/APPS/CALENDAR/CALMAIN.C, line 133
                         ScrollUpDay (1, FALSE);
                    else
                         SetQdEc (vlnCur + 1);

                    break;
```

```c
// File: WIN31/APPS/CALENDAR/CALMAIN.C, line 146
                        ScrollDownDay (1, FALSE, FALSE);
                    else
                        SetQdEc (vlnCur-1);

                    break;
```

```c
// File: WIN31/APPS/CALENDAR/CALSPECL.C, line 202
     */
     vhwndFocus = vhwnd3;
     SetQdEc (ln);

     /* Set the thumb, and repaint the appointments. */
```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 251
int  PASCAL     YcoFromLn (int);
int  PASCAL     LnFromYco (int);
VOID PASCAL far SetQdEc (int);


```

## Calls

- [CalSetFocus](/functions/calendar/calsetfocus) — `VOID PASCAL far CalSetFocus (hwnd) HWND hwnd;`
- [DrUnlockCur](/functions/calendar/drunlockcur) — `VOID PASCAL DrUnlockCur ()`
- [InvalidateParentQdEc](/functions/calendar/invalidateparentqdec) — `VOID PASCAL InvalidateParentQdEc (ln) int ln;`
- [PbTqrLock](/functions/calendar/pbtqrlock) — `BYTE * PASCAL PbTqrLock ()`
- [SetEcText](/functions/calendar/setectext) — `VOID PASCAL SetEcText(hwnd, sz) HWND hwnd; char * sz;`
- [YcoFromLn](/functions/calendar/ycofromln) — `int PASCAL YcoFromLn (ln) int ln;`

## Related

- [DayMode](/functions/calendar/daymode) (`WIN31/APPS/CALENDAR/CALDAY.C:31`)
- [SwitchToDate](/functions/calendar/switchtodate) (`WIN31/APPS/CALENDAR/CALDAY.C:93`)
- [DayPaint](/functions/calendar/daypaint) (`WIN31/APPS/CALENDAR/CALDAY.C:146`)
- [FillTld](/functions/calendar/filltld) (`WIN31/APPS/CALENDAR/CALDAY.C:235`)
- [ScrollDownTld](/functions/calendar/scrolldowntld) (`WIN31/APPS/CALENDAR/CALDAY.C:284`)
- [ScrollUpTld](/functions/calendar/scrolluptld) (`WIN31/APPS/CALENDAR/CALDAY.C:299`)
- [FGetNextLd](/functions/calendar/fgetnextld) (`WIN31/APPS/CALENDAR/CALDAY.C:311`)
- [FGetPrevLd](/functions/calendar/fgetprevld) (`WIN31/APPS/CALENDAR/CALDAY.C:341`)
- [FScrollDay](/functions/calendar/fscrollday) (`WIN31/APPS/CALENDAR/CALDAY.C:376`)
- [ScrollDownDay](/functions/calendar/scrolldownday) (`WIN31/APPS/CALENDAR/CALDAY.C:438`)
- [ScrollUpDay](/functions/calendar/scrollupday) (`WIN31/APPS/CALENDAR/CALDAY.C:549`)
- [InvalidateParentQdEc](/functions/calendar/invalidateparentqdec) (`WIN31/APPS/CALENDAR/CALDAY.C:668`)
- [YcoFromLn](/functions/calendar/ycofromln) (`WIN31/APPS/CALENDAR/CALDAY.C:690`)
- [LnFromYco](/functions/calendar/lnfromyco) (`WIN31/APPS/CALENDAR/CALDAY.C:701`)
