---
title: "FKeyFiltered function reference · WIN31-docs"
description: "Function defined in WIN31/APPS/CALENDAR/CALMAIN.C, lines 74–182. Defined in WIN31/APPS/CALENDAR/CALMAIN.C lines 74 to 182 in the calendar module of WIN31-docs."
keywords: ["FKeyFiltered", "FKeyFiltered", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/fkeyfiltered"
sidebar_label: "FKeyFiltered"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "FKeyFiltered function reference \u00b7 WIN31-docs", "name": "FKeyFiltered", "description": "Function defined in WIN31/APPS/CALENDAR/CALMAIN.C, lines 74\u2013182. Defined in WIN31/APPS/CALENDAR/CALMAIN.C lines 74 to 182 in the calendar module of WIN31-docs.", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/fkeyfiltered", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "FKeyFiltered", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/fkeyfiltered"}]}, {"@type": "SoftwareSourceCode", "name": "FKeyFiltered", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMAIN.C#L74-L182"}]}`}</script>
</Head>

# `FKeyFiltered`

> **Inferred summary** (no descriptive comment precedes this definition in the source): Function defined in WIN31/APPS/CALENDAR/CALMAIN.C, lines 74–182.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALMAIN.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMAIN.C#L74-L182) |
| Line range | 74–182 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `67a636bfe8632bf5…` |
| Symbol ID | `FKeyFiltered-bc3735f0` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L413), lines 413–413

## Signature

```c
BOOL FAR PASCAL FKeyFiltered (pmsg) MSG *pmsg;
```

## Full definition

```c
BOOL FAR PASCAL FKeyFiltered (pmsg)
    MSG  *pmsg;
    {
    register WORD wParam;
    register WORD wKey;

    wParam = pmsg -> wParam;

    /* Handle TIMER message here so we don't pull in another segment. */
    if (pmsg -> message == WM_TIMER)
       {
       CalTimer(FALSE);
       return TRUE;
       }

    /* Look for key down messages going to the edit controls.
       Karl Stock says there is no need to filter out the
       key up messages, and we will not call TranslateMessage
       for the filtered keys so there will be no WM_CHAR messages
       to filter.
    */
    if (pmsg -> message == WM_KEYDOWN)
        {
        if (pmsg -> hwnd == vhwnd2C)
            {
            /* In the notes area.  Tab means leave the notes area. */
            if (wParam == VK_TAB)
                {
                /* Leave the notes area. */
                if (!vfDayMode)
                    {
                    /* Give the focus to the monthly calendar. */
                    CalSetFocus (vhwnd2B);
                    }
                else
                    {
                    /* In day mode - give focus to the appointment
                       description edit control.
                    */
                    CalSetFocus (vhwnd3);
                    }
                return (TRUE);
                }
            return (FALSE);
            }

        else if (vfDayMode)
            {
            switch (wParam)
                {
                case VK_RETURN:
                case VK_DOWN:
                    /* If on last appointment, scroll up one appoinment.
                     * If not on last appointment in window, change
                     * focus to next appointment in window.
                     */
                    if (vlnCur == vlnLast)
                         ScrollUpDay (1, FALSE);
                    else
                         SetQdEc (vlnCur + 1);

                    break;

                case VK_UP:
                    /* If on first appointment in window, scroll down
                     * one appointment.
                     * If not on first appointment in window, change
                     * focus to previous appointment in window.
                     */
                    if (vlnCur == 0)
                        ScrollDownDay (1, FALSE, FALSE);
                    else
                        SetQdEc (vlnCur-1);

                    break;

                case VK_NEXT:
                case VK_PRIOR:
                    if (GetKeyState (VK_CONTROL) < 0)
                        {
                        /* Control Pg Up and Control Pg Dn are
                         * the accelerators for Show Previous and
                         * Show Next.  We want TranslateAccelerator
                         * to see them, so return FALSE.
                         */
                        return (FALSE);
                        }

                    /* Translate into a scroll command (as if area
                     * below or above thumb had been clicked).
                     */
                    SendMessage(vhwnd2B, WM_VSCROLL,
                                wParam==VK_NEXT ? SB_PAGEDOWN : SB_PAGEUP, 0L);
                    break;

                case VK_TAB:
                    /* Switch to the notes area. */
                    CalSetFocus (vhwnd2C);
                    break;

                default:
                    return (FALSE);
                }
            return (TRUE);
            }
        }

    return (FALSE);
    }
```

## Description

No descriptive comment precedes this function in the source. The description below is limited to facts read from its signature and body; anything not stated there is marked as such.

### Parameters

| Parameter | Notes |
| --- | --- |
| `pmsg` | Declared in the signature as `pmsg`. No further role is stated in the source comments. |

### Returns

Returns a value of the declared type `BOOL FAR PASCAL`.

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
- Global(s) declared for this file referenced by name in the body: `FAR`, `FAR`, `FAR`, `FAR`, `FAR`, `pmsg`.
- Calls detected in the body (see Calls section): `caltimer`, `calsetfocus`, `scrollupday`, `setqdec`, `scrolldownday`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| WinMain | [WIN31/APPS/CALENDAR/CALMAIN.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMAIN.C#L52) | 52 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L413) | 413 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CALMAIN.C, line 52
         * trapping the latter messages.
         */
        if (!FKeyFiltered (&msg))
            {
            if (TranslateAccelerator (vhwnd0, vhAccel, (LPMSG)&msg) == 0)
```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 413
/* From calmain.c */
int  PASCAL     WinMain (HANDLE, HANDLE, LPSTR, int);
BOOL FAR PASCAL FKeyFiltered (MSG *);
VOID FAR PASCAL CalTimer (BOOL);
VOID FAR PASCAL AlarmCheck (VOID);
```

## Calls

- [CalSetFocus](/functions/calendar/calsetfocus) — `VOID PASCAL far CalSetFocus (hwnd) HWND hwnd;`
- [CalTimer](/functions/calendar/caltimer) — `VOID FAR PASCAL CalTimer (fAdjust) BOOL fAdjust;`
- [ScrollDownDay](/functions/calendar/scrolldownday) — `VOID PASCAL far ScrollDownDay (ctmNew, fScrollBar, fSizing) int ctmNew; BOOL fScrollBar; BOOL fSizing;`
- [ScrollUpDay](/functions/calendar/scrollupday) — `VOID PASCAL far ScrollUpDay (ctmNew, fScrollBar) int ctmNew; BOOL fScrollBar;`
- [SetQdEc](/functions/calendar/setqdec) — `VOID PASCAL far SetQdEc (ln) int ln;`

## Related

- [WinMain](/functions/calendar/winmain) (`WIN31/APPS/CALENDAR/CALMAIN.C:20`)
- [CalTimer](/functions/calendar/caltimer) (`WIN31/APPS/CALENDAR/CALMAIN.C:187`)
- [AlarmCheck](/functions/calendar/alarmcheck) (`WIN31/APPS/CALENDAR/CALMAIN.C:321`)
- [AddMinsToFt](/functions/calendar/addminstoft) (`WIN31/APPS/CALENDAR/CALMAIN.C:383`)
- [CompareFt](/functions/calendar/compareft) (`WIN31/APPS/CALENDAR/CALMAIN.C:413`)
