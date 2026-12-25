---
title: "PruneEcText function reference · WIN31-docs"
description: "PruneEcText - truncate edit control text since it won't fit in the DR. Defined in WIN31/APPS/CALENDAR/CALTQR.C lines 609 to 659 in the calendar module of"
keywords: ["PruneEcText", "PruneEcText", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/pruneectext"
sidebar_label: "PruneEcText"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "PruneEcText function reference \u00b7 WIN31-docs", "name": "PruneEcText", "description": "PruneEcText - truncate edit control text since it won't fit in the DR. Defined in WIN31/APPS/CALENDAR/CALTQR.C lines 609 to 659 in the calendar module of", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/pruneectext", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "PruneEcText", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/pruneectext"}]}, {"@type": "SoftwareSourceCode", "name": "PruneEcText", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALTQR.C#L609-L659"}]}`}</script>
</Head>

# `PruneEcText`

PruneEcText - truncate edit control text since it won't fit in the DR.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALTQR.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALTQR.C#L609-L659) |
| Line range | 609–659 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `0387b7d8c7641e27…` |
| Symbol ID | `PruneEcText-6a342e8e` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L282), lines 282–282

## Signature

```c
VOID PASCAL PruneEcText ()
```

## Full definition

```c
VOID PASCAL PruneEcText ()

     {

     BYTE rgbEcTextBuf [CBNOTESMAX];
     register BYTE *pbCur;
     int  cbEcText;
     int  cbTemp;

     /* That last change made the text too big to fit in
        the DR.  Truncate the text, and tell the user about it.
     */
     SendMessage (vhwndFocus, WM_GETTEXT, CBNOTESMAX, (LONG)(LPSTR)rgbEcTextBuf);

     /* Truncate what doesn't fit, being careful not
        to truncate in the middle of a multi-byte
        character (Kanji).
        Note that this loop is guaranteed to execute at
        least once (since 0 has to be <= vcbEcTectMax), so
        cbEcText will definitely get set.
     */
     for (pbCur = rgbEcTextBuf;
         (cbTemp = pbCur - rgbEcTextBuf) <= vcbEcTextMax;
         pbCur = (BYTE *)LOWORD((LONG)AnsiNext ((LPSTR)pbCur)))
             cbEcText = cbTemp;

     /* cbEcText now contains the count of bytes in the
        the characters that would fit (not including the
        string terminator).  Put in the terminator.
     */
     rgbEcTextBuf [cbEcText] = '\0';

     /* Put the shortened text back into the edit control.
        This will put the caret
        at the end of the text and redisplay.  (Putting
        the caret at the end is good since it draws the
        user's attention to where the chopping occurred.)

        Note that this WM_SETTEXT will cause an EN_CHANGE, but the
        text will no longer be too long so we will not end up
        recursing into PruneEcText (which we want to avoid due
        to the large buffer on the stack).
     */
     SetEcText(vhwndFocus, rgbEcTextBuf);

     /* Tell the user the bad news. */
     AlertBox (vszDateIsFull, vszTextTruncated,
      MB_APPLMODAL | MB_OK | MB_ICONEXCLAMATION);
     InvalidateRect(vhwnd2C, (LPRECT)NULL, TRUE);

     }
```

## Description

PruneEcText - truncate edit control text since it won't fit in the DR. This is a separate routine so that the large buffer on the stack would not be allocated in EcNotification. This is because EcNotification gets called recursively (because WM_SETTEXT causes an EN_CHANGE) and it also calls StoreNotes which also uses a large buffer on the stack.

### Parameters

This function declares no parameters.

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
- Global(s) declared for this file referenced by name in the body: `vcbEcTextMax`.
- Calls detected in the body (see Calls section): `setectext`, `alertbox`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| EcNotification | [WIN31/APPS/CALENDAR/CALTQR.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALTQR.C#L594) | 594 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L282) | 282 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CALTQR.C, line 594
                    if (vhwndFocus == (fQd ? vhwnd3 : vhwnd2C)
                        && ((int)SendMessage (vhwndFocus, WM_GETTEXTLENGTH,0,0L) > vcbEcTextMax))
                        PruneEcText ();

                    /* Fall into the return. */
```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 282
VOID PASCAL     SetNotesEc (VOID);
VOID PASCAL     EcNotification (WORD, WORD);
VOID PASCAL     PruneEcText (VOID);


```

## Calls

- [AlertBox](/functions/calendar/alertbox) — `int PASCAL AlertBox (szText1, szText2, wStyle) char *szText1; char *szText2; WORD wStyle;`
- [SetEcText](/functions/calendar/setectext) — `VOID PASCAL SetEcText(hwnd, sz) HWND hwnd; char * sz;`

## Related

- [FSearchTqr](/functions/calendar/fsearchtqr) (`WIN31/APPS/CALENDAR/CALTQR.C:29`)
- [StoreQd](/functions/calendar/storeqd) (`WIN31/APPS/CALENDAR/CALTQR.C:86`)
- [AdjustOtqr](/functions/calendar/adjustotqr) (`WIN31/APPS/CALENDAR/CALTQR.C:185`)
- [DeleteQr](/functions/calendar/deleteqr) (`WIN31/APPS/CALENDAR/CALTQR.C:201`)
- [FInsertQr](/functions/calendar/finsertqr) (`WIN31/APPS/CALENDAR/CALTQR.C:225`)
- [PbTqrLock](/functions/calendar/pbtqrlock) (`WIN31/APPS/CALENDAR/CALTQR.C:269`)
- [PdrLockCur](/functions/calendar/pdrlockcur) (`WIN31/APPS/CALENDAR/CALTQR.C:283`)
- [DrUnlockCur](/functions/calendar/drunlockcur) (`WIN31/APPS/CALENDAR/CALTQR.C:294`)
- [PdrLock](/functions/calendar/pdrlock) (`WIN31/APPS/CALENDAR/CALTQR.C:305`)
- [DrUnlock](/functions/calendar/drunlock) (`WIN31/APPS/CALENDAR/CALTQR.C:316`)
- [PbTqrFromPdr](/functions/calendar/pbtqrfrompdr) (`WIN31/APPS/CALENDAR/CALTQR.C:329`)
- [StoreNotes](/functions/calendar/storenotes) (`WIN31/APPS/CALENDAR/CALTQR.C:343`)
- [SetNotesEc](/functions/calendar/setnotesec) (`WIN31/APPS/CALENDAR/CALTQR.C:420`)
- [EcNotification](/functions/calendar/ecnotification) (`WIN31/APPS/CALENDAR/CALTQR.C:476`)
