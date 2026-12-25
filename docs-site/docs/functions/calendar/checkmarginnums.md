---
title: "CheckMarginNums function reference · WIN31-docs"
description: "Check valididity of margin values specified. Defined in WIN31/APPS/CALENDAR/CALCMD2.C lines 162 to 222 in the calendar module of WIN31-docs."
keywords: ["CheckMarginNums", "CheckMarginNums", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/checkmarginnums"
sidebar_label: "CheckMarginNums"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "CheckMarginNums function reference \u00b7 WIN31-docs", "name": "CheckMarginNums", "description": "Check valididity of margin values specified. Defined in WIN31/APPS/CALENDAR/CALCMD2.C lines 162 to 222 in the calendar module of WIN31-docs.", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/checkmarginnums", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "CheckMarginNums", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/checkmarginnums"}]}, {"@type": "SoftwareSourceCode", "name": "CheckMarginNums", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCMD2.C#L162-L222"}]}`}</script>
</Head>

# `CheckMarginNums`

Check valididity of margin values specified.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALCMD2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCMD2.C#L162-L222) |
| Line range | 162–222 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `a165e559abb970d7…` |
| Symbol ID | `CheckMarginNums-29079a42` |
| libclang USR | `c:@F@CheckMarginNums` |

## Signature

```c
int CheckMarginNums(HWND hWnd)
```

## Full definition

```c
int CheckMarginNums(HWND hWnd)
    {
    short   n;
    char    *pStr;
    char    szStr[PT_LEN];
    WORD    Left, Right, Top, Bottom;
    HANDLE  hPrintDC;
    WORD    xPixInch, yPixInch, xPrintRes, yPrintRes;

    for (n = IDCN_EDITHEADER+2; n <= IDCN_EDITHEADER+6; n++)
        {
        GetDlgItemText(hWnd, n, szStr, PT_LEN);
        pStr = szStr;

        while (*pStr)
            if (isdigit(*pStr) || *pStr == szDec[0])
                pStr = AnsiNext(pStr);
            else
                return (-n);
        }

    if (((int)(hPrintDC = GetPrinterDC())) < 0)
        return FALSE;

    xPrintRes = GetDeviceCaps(hPrintDC, HORZRES);
    yPrintRes = GetDeviceCaps(hPrintDC, VERTRES);
    xPixInch  = GetDeviceCaps(hPrintDC, LOGPIXELSX);
    yPixInch  = GetDeviceCaps(hPrintDC, LOGPIXELSY);

    DeleteDC(hPrintDC);

    /* margin values have int/float values. Do range check */
    GetDlgItemText(hWnd, IDCN_EDITMARGINLEFT, szStr, PT_LEN);
    Left     = atopix(szStr,xPixInch);

    GetDlgItemText(hWnd, IDCN_EDITMARGINRIGHT, szStr, PT_LEN);
    Right    = atopix(szStr, xPixInch);

    GetDlgItemText(hWnd, IDCN_EDITMARGINTOP, szStr, PT_LEN);
    Top      = atopix(szStr, yPixInch);

    GetDlgItemText(hWnd, IDCN_EDITMARGINBOT, szStr, PT_LEN);
    Bottom   = atopix(szStr, yPixInch);
    
    /* try to guess the invalid margin */

    if (Left >= xPrintRes)
        return -IDCN_EDITMARGINLEFT;        /* Left margin is invalid */
    else if (Right >= xPrintRes)
        return -IDCN_EDITMARGINRIGHT;       /* Right margin is invalid */
    else if (Top >= yPrintRes)
        return -IDCN_EDITMARGINTOP;         /* Top margin is invalid */
    else if (Bottom >= yPrintRes)
        return -IDCN_EDITMARGINBOT;         /* Bottom margin is invalid */
    else if (Left >= (xPrintRes-Right))
        return FALSE;                   /* can't guess, return FALSE */
    else if (Top >= (yPrintRes-Bottom))
        return FALSE;                   /* can't guess, return FALSE */
    
    return TRUE;
    }
```

## Description

Check valididity of margin values specified. return TRUE if margins are valid. returns -IDCN_EDITMARGINLEFT if Left margin is invalid, -IDCN_EDITMARGINRIGHT if Right margin is invalid -IDCN_EDITMARGINTOP if Top margin is invalid -IDCN_EDITMARGINBOTTOM if Bottom margin is invalid 0/FALSE if it cannot guess the invalid margin

### Parameters

| Parameter | Notes |
| --- | --- |
| `hWnd` | Declared as `HWND hWnd`. See the source comment above. |

### Returns

Returns a value of the declared type `int`.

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
- Calls detected in the body (see Calls section): `getprinterdc`, `atopix`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| FnPageSetup | [WIN31/APPS/CALENDAR/CALCMD2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCMD2.C#L122) | 122 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CALCMD2.C, line 122
                case IDOK:
                    /* Store the changes made only if margins are valid nums. */
                    id = CheckMarginNums(hwnd); 
                    if (id <= 0)       /* invalid margins */
                    {
```

## Calls

- [atopix](/functions/calendar/atopix) — `int atopix(char *ptr, int pix_per_in)`
- [GetPrinterDC](/functions/calendar/getprinterdc) — `int PASCAL far GetPrinterDC()`

## Related

- [CallSaveAsDialog](/functions/calendar/callsaveasdialog) (`WIN31/APPS/CALENDAR/CALCMD2.C:28`)
- [FnPageSetup](/functions/calendar/fnpagesetup) (`WIN31/APPS/CALENDAR/CALCMD2.C:91`)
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
