---
title: "FnPageSetup function reference · WIN31-docs"
description: "Function defined in WIN31/APPS/CALENDAR/CALCMD2.C, lines 91–150. Defined in WIN31/APPS/CALENDAR/CALCMD2.C lines 91 to 150 in the calendar module of WIN31-docs."
keywords: ["FnPageSetup", "FnPageSetup", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/fnpagesetup"
sidebar_label: "FnPageSetup"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "FnPageSetup function reference \u00b7 WIN31-docs", "name": "FnPageSetup", "description": "Function defined in WIN31/APPS/CALENDAR/CALCMD2.C, lines 91\u2013150. Defined in WIN31/APPS/CALENDAR/CALCMD2.C lines 91 to 150 in the calendar module of WIN31-docs.", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/fnpagesetup", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "FnPageSetup", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/fnpagesetup"}]}, {"@type": "SoftwareSourceCode", "name": "FnPageSetup", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCMD2.C#L91-L150"}]}`}</script>
</Head>

# `FnPageSetup`

> **Inferred summary** (no descriptive comment precedes this definition in the source): Function defined in WIN31/APPS/CALENDAR/CALCMD2.C, lines 91–150.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALCMD2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCMD2.C#L91-L150) |
| Line range | 91–150 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `54c0d27ac8c8579d…` |
| Symbol ID | `FnPageSetup-4d02449b` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L303), lines 303–303

## Signature

```c
BOOL FAR PASCAL FnPageSetup (hwnd, message, wParam, lParam) HWND hwnd; unsigned message; WORD wParam; LONG lParam;
```

## Full definition

```c
BOOL FAR PASCAL FnPageSetup (hwnd, message, wParam, lParam)
    HWND hwnd;
    unsigned message;
    WORD wParam;
    LONG lParam;
{
    short    id;

    switch (message)
    {
        case WM_INITDIALOG :
            EnableWindow (GetDlgItem (hwnd, IDOK), TRUE);

            /* Set the Dialog Items to what they were before.  Also handles case
             * when Page Setup is chosen for the first time. */

            for (id=IDCN_EDITHEADER; id < IDCN_EDITHEADER+6; id++)
            {
                SendDlgItemMessage(hwnd, id, EM_LIMITTEXT, PT_LEN-1, 0L);
                SetDlgItemText(hwnd, id, (LPSTR)chPageText[id-IDCN_EDITHEADER]);
            }

            SendDlgItemMessage(hwnd, IDCN_EDITHEADER, EM_SETSEL, 0, (LONG)PT_LEN-1);
            CalSetFocus (GetDlgItem (hwnd, IDCN_EDITHEADER));
            break;

        case WM_COMMAND :
            switch (wParam)
            {
                case IDOK:
                    /* Store the changes made only if margins are valid nums. */
                    id = CheckMarginNums(hwnd); 
                    if (id <= 0)       /* invalid margins */
                    {
                        MessageBox(hwnd, vszIncorrectSyntax, vszCalendar, MB_OK | MB_ICONEXCLAMATION);
                        if (id == 0)   /* can't guess invalid margin */
                            return TRUE;    /* continue the dialog */
                        else 
                        {
                            CalSetFocus(GetDlgItem (hwnd, -id));
                            return FALSE;
                        }
                    }
                    /* store the margin values */

                    for (id = IDCN_EDITHEADER; id <= IDCN_EDITHEADER+6; id++)
                        GetDlgItemText(hwnd, id, chPageText[id-IDCN_EDITHEADER], PT_LEN-1);

                    EndDialog (hwnd, TRUE);
                    break;

              case IDCANCEL :
                 EndDialog (hwnd, FALSE);
                 break;
            }
            return TRUE;
    }

    return FALSE;
}
```

## Description

No descriptive comment precedes this function in the source. The description below is limited to facts read from its signature and body; anything not stated there is marked as such.

### Parameters

| Parameter | Notes |
| --- | --- |
| `hwnd` | Declared in the signature as `hwnd`. No further role is stated in the source comments. |
| `message` | Declared in the signature as `message`. No further role is stated in the source comments. |
| `wParam` | Declared in the signature as `wParam`. No further role is stated in the source comments. |
| `lParam` | Declared in the signature as `lParam`. No further role is stated in the source comments. |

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
- Global(s) declared for this file referenced by name in the body: `FAR`, `FAR`, `FAR`, `FAR`, `FAR`, `FAR`, `PASCAL`, `hwnd`, `message`, `wParam`, `lParam`, `hwnd`, `message`, `wParam`, `lParam`, `hwnd`, `message`, `wParam`, `lParam`, `hwnd`, `message`, `wParam`, `lParam`, `hwnd`, `message`, `wParam`, `lParam`, `hwnd`, `message`, `wParam`, `lParam`, `hwnd`, `message`.
- Calls detected in the body (see Calls section): `calsetfocus`, `checkmarginnums`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L303) | 303 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 303
BOOL FAR PASCAL FnControls (HWND, unsigned, WORD, LONG);
BOOL FAR PASCAL FnSpecialTime (HWND, unsigned, WORD, LONG);
BOOL FAR PASCAL FnPageSetup (HWND, unsigned, WORD, LONG);
BOOL PASCAL     ProcessDlgText(BOOL);
int  PASCAL     ChangeToPM ( TM *);
```

## Calls

- [CalSetFocus](/functions/calendar/calsetfocus) — `VOID PASCAL far CalSetFocus (hwnd) HWND hwnd;`
- [CheckMarginNums](/functions/calendar/checkmarginnums) — `int CheckMarginNums(HWND hWnd)`

## Related

- [CallSaveAsDialog](/functions/calendar/callsaveasdialog) (`WIN31/APPS/CALENDAR/CALCMD2.C:28`)
- [CheckMarginNums](/functions/calendar/checkmarginnums) (`WIN31/APPS/CALENDAR/CALCMD2.C:162`)
- [FnDate](/functions/calendar/fndate) (`WIN31/APPS/CALENDAR/CALCMD2.C:225`)
- [FnControls](/functions/calendar/fncontrols) (`WIN31/APPS/CALENDAR/CALCMD2.C:280`)
- [FnSpecialTime](/functions/calendar/fnspecialtime) (`WIN31/APPS/CALENDAR/CALCMD2.C:356`)
- [FnDaySettings](/functions/calendar/fndaysettings) (`WIN31/APPS/CALENDAR/CALCMD2.C:517`)
- [FnMarkDay](/functions/calendar/fnmarkday) (`WIN31/APPS/CALENDAR/CALCMD2.C:641`)
- [AlertBox](/functions/calendar/alertbox) (`WIN31/APPS/CALENDAR/CALCMD2.C:715`)
- [MergeStrings](/functions/calendar/mergestrings) (`WIN31/APPS/CALENDAR/CALCMD2.C:743`)
- [AddDefExt](/functions/calendar/adddefext) (`WIN31/APPS/CALENDAR/CALCMD2.C:795`)
- [CheckButtonEnable](/functions/calendar/checkbuttonenable) (`WIN31/APPS/CALENDAR/CALCMD2.C:815`)
- [FCheckSave](/functions/calendar/fchecksave) (`WIN31/APPS/CALENDAR/CALCMD2.C:833`)
- [RecordEdits](/functions/calendar/recordedits) (`WIN31/APPS/CALENDAR/CALCMD2.C:885`)
- [DateTimeAlert](/functions/calendar/datetimealert) (`WIN31/APPS/CALENDAR/CALCMD2.C:898`)
