---
title: "WinMain function reference · WIN31-docs (calmain)"
description: "WinMain ****/ Defined in WIN31/APPS/CALENDAR/CALMAIN.C lines 20 to 67 in the calendar module of WIN31-docs. Signature int PASCAL WinMain (hInstance"
keywords: ["WinMain", "WinMain", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/winmain"
sidebar_label: "WinMain"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "WinMain function reference \u00b7 WIN31-docs (calmain)", "name": "WinMain", "description": "WinMain ****/ Defined in WIN31/APPS/CALENDAR/CALMAIN.C lines 20 to 67 in the calendar module of WIN31-docs. Signature int PASCAL WinMain (hInstance", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/winmain", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "WinMain", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/winmain"}]}, {"@type": "SoftwareSourceCode", "name": "WinMain", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMAIN.C#L20-L67"}]}`}</script>
</Head>

# `WinMain`

WinMain ****/

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALMAIN.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMAIN.C#L20-L67) |
| Line range | 20–67 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `1fcd8d85f72b1672…` |
| Symbol ID | `WinMain-85f43d76` |

## Signature

```c
int PASCAL WinMain (hInstance, hPrevInstance, lpszCmdLine, cmdShow) HANDLE hInstance, hPrevInstance; LPSTR lpszCmdLine; int cmdShow;
```

## Full definition

```c
int PASCAL WinMain (hInstance, hPrevInstance, lpszCmdLine, cmdShow)
    HANDLE hInstance, hPrevInstance;
    LPSTR  lpszCmdLine;
    int    cmdShow;
    {
    MSG  msg;
    VOID (FAR PASCAL *lpfnRegisterPenApp)(WORD, BOOL) = NULL;

/* Bug 14494: PenWindow registration must be before creating an edit class
 * window.  Moved here, along with goto statement below for appropriate
 * cleanup.                 18 October 1991    Clark Cyr
 */
    if (lpfnRegisterPenApp = GetProcAddress(GetSystemMetrics(SM_PENWINDOWS),
	  "RegisterPenApp"))
	(*lpfnRegisterPenApp)(1, TRUE);

    if (!CalInit (hInstance, hPrevInstance, lpszCmdLine, cmdShow))
      {
        msg.wParam = FALSE;
        goto UnRegisterPenWindows;
      }

	// OK to process WM_ACTIVATE from now onwards
	fInitComplete = TRUE;

    while (GetMessage ((LPMSG)&msg, NULL, 0, 0))
        {
        /* Filter the special keys BEFORE calling translate message.
         * This way, the WM_KEYDOWN messages will get trapped before
         * the WM_CHAR messages are created so we need not worry about
         * trapping the latter messages.
         */
        if (!FKeyFiltered (&msg))
            {
            if (TranslateAccelerator (vhwnd0, vhAccel, (LPMSG)&msg) == 0)
                {
                TranslateMessage ((LPMSG)&msg);
                DispatchMessage ((LPMSG)&msg);
                }
            }
        }

UnRegisterPenWindows:
    if (lpfnRegisterPenApp)
	(*lpfnRegisterPenApp)(1, FALSE);

    return msg.wParam;
    }
```

## Description

WinMain ****/

### Parameters

| Parameter | Notes |
| --- | --- |
| `hInstance` | Declared as `hInstance`. See the source comment above. |
| `hPrevInstance` | Declared as `hPrevInstance`. See the source comment above. |
| `lpszCmdLine` | Declared as `lpszCmdLine`. See the source comment above. |
| `cmdShow` | Declared as `cmdShow`. See the source comment above. |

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
- Global(s) declared for this file referenced by name in the body: `FAR`, `FAR`, `FAR`, `FAR`, `FAR`, `lpszCmdLine`, `cmdShow`.
- Calls detected in the body (see Calls section): `calinit`, `fkeyfiltered`.

## Used by

No references found in the documented scope. This does **not** mean the function is dead code: callers outside the generated module scope, indirect dispatch, and binary-only callers are not counted here.

## Usage examples

No use sites were detected in the documented scope.

## Calls

- [CalInit](/functions/calendar/calinit) — `BOOL PASCAL far CalInit (hInstance, hPrevInstance, lpszCmdLine, cmdShow) HANDLE hInstance; HANDLE hPrevInstance; LPSTR lpszCmdLine; int cmdShow;`
- [FKeyFiltered](/functions/calendar/fkeyfiltered) — `BOOL FAR PASCAL FKeyFiltered (pmsg) MSG *pmsg;`

## Related

- [FKeyFiltered](/functions/calendar/fkeyfiltered) (`WIN31/APPS/CALENDAR/CALMAIN.C:74`)
- [CalTimer](/functions/calendar/caltimer) (`WIN31/APPS/CALENDAR/CALMAIN.C:187`)
- [AlarmCheck](/functions/calendar/alarmcheck) (`WIN31/APPS/CALENDAR/CALMAIN.C:321`)
- [AddMinsToFt](/functions/calendar/addminstoft) (`WIN31/APPS/CALENDAR/CALMAIN.C:383`)
- [CompareFt](/functions/calendar/compareft) (`WIN31/APPS/CALENDAR/CALMAIN.C:413`)
