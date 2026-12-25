---
title: "CalSetFocus function reference · WIN31-docs"
description: "Function defined in WIN31/APPS/CALENDAR/CAL.C, lines 677–682. Defined in WIN31/APPS/CALENDAR/CAL.C lines 677 to 682 in the calendar module of WIN31-docs."
keywords: ["CalSetFocus", "CalSetFocus", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/calsetfocus"
sidebar_label: "CalSetFocus"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "CalSetFocus function reference \u00b7 WIN31-docs", "name": "CalSetFocus", "description": "Function defined in WIN31/APPS/CALENDAR/CAL.C, lines 677\u2013682. Defined in WIN31/APPS/CALENDAR/CAL.C lines 677 to 682 in the calendar module of WIN31-docs.", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/calsetfocus", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "CalSetFocus", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/calsetfocus"}]}, {"@type": "SoftwareSourceCode", "name": "CalSetFocus", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CAL.C#L677-L682"}]}`}</script>
</Head>

# `CalSetFocus`

> **Inferred summary** (no descriptive comment precedes this definition in the source): Function defined in WIN31/APPS/CALENDAR/CAL.C, lines 677–682.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CAL.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CAL.C#L677-L682) |
| Line range | 677–682 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `6477a94997d562c2…` |
| Symbol ID | `CalSetFocus-8845fd59` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L166), lines 166–166

## Signature

```c
VOID PASCAL far CalSetFocus (hwnd) HWND hwnd;
```

## Full definition

```c
VOID PASCAL far CalSetFocus (hwnd)
     HWND hwnd;
     {
     if (!vfNoGrabFocus)
	  SetFocus (hwnd);
     }
```

## Description

No descriptive comment precedes this function in the source. The description below is limited to facts read from its signature and body; anything not stated there is marked as such.

### Parameters

| Parameter | Notes |
| --- | --- |
| `hwnd` | Declared in the signature as `hwnd`. No further role is stated in the source comments. |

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
- Global(s) declared for this file referenced by name in the body: `PASCAL`, `hwnd`, `hwnd`, `hwnd`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| (file scope) | [WIN31/APPS/CALENDAR/CAL.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CAL.C#L523) | 523 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/CAL.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CAL.C#L571) | 571 | call | confirmed |
| CalCommand | [WIN31/APPS/CALENDAR/CALCMD.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCMD.C#L218) | 218 | call | confirmed |
| CalCommand | [WIN31/APPS/CALENDAR/CALCMD.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCMD.C#L271) | 271 | call | confirmed |
| FnPageSetup | [WIN31/APPS/CALENDAR/CALCMD2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCMD2.C#L114) | 114 | call | confirmed |
| FnPageSetup | [WIN31/APPS/CALENDAR/CALCMD2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCMD2.C#L130) | 130 | call | confirmed |
| FnDate | [WIN31/APPS/CALENDAR/CALCMD2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCMD2.C#L257) | 257 | call | confirmed |
| FnControls | [WIN31/APPS/CALENDAR/CALCMD2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCMD2.C#L323) | 323 | call | confirmed |
| FnSpecialTime | [WIN31/APPS/CALENDAR/CALCMD2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCMD2.C#L446) | 446 | call | confirmed |
| FnDaySettings | [WIN31/APPS/CALENDAR/CALCMD2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCMD2.C#L555) | 555 | call | confirmed |
| FnDaySettings | [WIN31/APPS/CALENDAR/CALCMD2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCMD2.C#L579) | 579 | call | confirmed |
| FnMarkDay | [WIN31/APPS/CALENDAR/CALCMD2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCMD2.C#L661) | 661 | call | confirmed |
| DayMode | [WIN31/APPS/CALENDAR/CALDAY.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALDAY.C#L52) | 52 | call | confirmed |
| SwitchToDate | [WIN31/APPS/CALENDAR/CALDAY.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALDAY.C#L118) | 118 | call | confirmed |
| FScrollDay | [WIN31/APPS/CALENDAR/CALDAY.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALDAY.C#L408) | 408 | call | confirmed |
| ScrollDownDay | [WIN31/APPS/CALENDAR/CALDAY.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALDAY.C#L465) | 465 | call | confirmed |
| ScrollUpDay | [WIN31/APPS/CALENDAR/CALDAY.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALDAY.C#L564) | 564 | call | confirmed |
| SetQdEc | [WIN31/APPS/CALENDAR/CALDAY.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALDAY.C#L728) | 728 | call | confirmed |
| SetQdEc | [WIN31/APPS/CALENDAR/CALDAY.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALDAY.C#L763) | 763 | call | confirmed |
| FGetDateDr | [WIN31/APPS/CALENDAR/CALFILE.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE.C#L313) | 313 | call | confirmed |
| FGetDateDr | [WIN31/APPS/CALENDAR/CALFILE.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE.C#L324) | 324 | call | confirmed |
| FGetDateDr | [WIN31/APPS/CALENDAR/CALFILE.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE.C#L399) | 399 | call | confirmed |
| FGetDateDr | [WIN31/APPS/CALENDAR/CALFILE.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE.C#L424) | 424 | call | confirmed |
| Reconnect | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L496) | 496 | call | confirmed |
| CleanSlate | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L877) | 877 | call | confirmed |
| FKeyFiltered | [WIN31/APPS/CALENDAR/CALMAIN.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMAIN.C#L106) | 106 | call | confirmed |
| FKeyFiltered | [WIN31/APPS/CALENDAR/CALMAIN.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMAIN.C#L113) | 113 | call | confirmed |
| FKeyFiltered | [WIN31/APPS/CALENDAR/CALMAIN.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMAIN.C#L171) | 171 | call | confirmed |
| MouseSelectDay | [WIN31/APPS/CALENDAR/CALMON2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMON2.C#L129) | 129 | call | confirmed |
| FCalKey | [WIN31/APPS/CALENDAR/CALMON2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMON2.C#L353) | 353 | call | confirmed |
| FFetchTargetDate | [WIN31/APPS/CALENDAR/CALMON2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMON2.C#L465) | 465 | call | confirmed |
| MonthMode | [WIN31/APPS/CALENDAR/CALMONTH.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMONTH.C#L591) | 591 | call | confirmed |
| MonthMode | [WIN31/APPS/CALENDAR/CALMONTH.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMONTH.C#L623) | 623 | call | confirmed |
| FnPrint | [WIN31/APPS/CALENDAR/CALPRINT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALPRINT.C#L124) | 124 | call | confirmed |
| FnDlgAbortPrint | [WIN31/APPS/CALENDAR/CALPRINT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALPRINT.C#L1024) | 1024 | call | confirmed |
| FnRemove | [WIN31/APPS/CALENDAR/CALREM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALREM.C#L56) | 56 | call | confirmed |
| Remove | [WIN31/APPS/CALENDAR/CALREM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALREM.C#L133) | 133 | call | confirmed |
| Remove | [WIN31/APPS/CALENDAR/CALREM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALREM.C#L187) | 187 | call | confirmed |
| InsertSpecial | [WIN31/APPS/CALENDAR/CALSPECL.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALSPECL.C#L80) | 80 | call | confirmed |
| DeleteSpecial | [WIN31/APPS/CALENDAR/CALSPECL.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALSPECL.C#L125) | 125 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L166) | 166 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CAL.C, line 523
		    */
		    if (!wlParamHi)
			 CalSetFocus (vhwndFocus);

		    /* Tell the user about any alarms that went off while
```

```c
// File: WIN31/APPS/CALENDAR/CAL.C, line 571
                     * parent gets focus.
                     */
                    CalSetFocus (vhwndFocus);
	       else
		    fActed = FALSE;
```

```c
// File: WIN31/APPS/CALENDAR/CALCMD.C, line 218
                    * overwritten with the current notes. why? who knows!
                    */
                   CalSetFocus(vhwnd2B);
                   JumpDate (&vd3Cur);
                   }
```

```c
// File: WIN31/APPS/CALENDAR/CALCMD.C, line 271
                          * overwritten with the current notes. why? who knows!
                          */
                         CalSetFocus(vhwnd2B);
                         JumpDate (&vd3To);
                         }
```

```c
// File: WIN31/APPS/CALENDAR/CALCMD2.C, line 114

            SendDlgItemMessage(hwnd, IDCN_EDITHEADER, EM_SETSEL, 0, (LONG)PT_LEN-1);
            CalSetFocus (GetDlgItem (hwnd, IDCN_EDITHEADER));
            break;

```

```c
// File: WIN31/APPS/CALENDAR/CALCMD2.C, line 130
                        else 
                        {
                            CalSetFocus(GetDlgItem (hwnd, -id));
                            return FALSE;
                        }
```

```c
// File: WIN31/APPS/CALENDAR/CALCMD2.C, line 257
			      /* line added to fix keyboard hang problem
				 when running under 1.11 */
			      CalSetFocus (GetDlgItem(hwnd, IDCN_TODATE));
                              /* Select entire contents of edit control. */
                              /*  16 July 1989  Clark Cyr                */
```

```c
// File: WIN31/APPS/CALENDAR/CALCMD2.C, line 323
			      /* line added to fix keyboard hanging problem
				 in ver 1.11 */
			      CalSetFocus (GetDlgItem( hwnd, IDCN_EARLYRING));
			      break;
			      }
```

```c
// File: WIN31/APPS/CALENDAR/CALCMD2.C, line 446
				 enter a proper time or cancel.
			      */
			      CalSetFocus (GetDlgItem (hwnd, IDCN_EDIT));

			      break;
```

```c
// File: WIN31/APPS/CALENDAR/CALCMD2.C, line 555
		  FALSE to tell Windows that we have done our own SetFocus.
	       */
	       CalSetFocus (GetDlgItem (hwnd, idcnInterval = IDCN_MIN15 +
		vmdInterval));
	       return (FALSE);
```

```c
// File: WIN31/APPS/CALENDAR/CALCMD2.C, line 579
			      /* line added to fix keyboard hang problem
				 while running under 3.0 ver 1.11 */
			      CalSetFocus (GetDlgItem (hwnd, IDCN_STARTINGTIME));
			      break;
			      }
```

```c
// File: WIN31/APPS/CALENDAR/CALCMD2.C, line 661
	    CheckDlgButton( hwnd, IDCN_MARKUNDERSCORE, (viMarkSymbol & MARK_UNDERSCORE));

	    CalSetFocus (GetDlgItem (hwnd, IDCN_MARKBOX));
	    return FALSE;

```

```c
// File: WIN31/APPS/CALENDAR/CALDAY.C, line 52
	     otherwise set up to give focus to appointment description.
	  */
	  CalSetFocus ((HWND)NULL);
	  if (vhwndFocus != vhwnd2C)
	       vhwndFocus = vhwnd3;
```

```c
// File: WIN31/APPS/CALENDAR/CALDAY.C, line 118
     */
     if (vhwndFocus == vhwnd2C)
	  CalSetFocus (vhwnd2C);

     /* Set the scroll bar range and thumb position.  (The scroll bar range
```

```c
// File: WIN31/APPS/CALENDAR/CALDAY.C, line 408
	       /* Record current edits (before changing the tld). */
	       if (vhwndFocus == vhwnd3)
		    CalSetFocus ((HWND)NULL);
	       FillTld (TmFromItm (posNew));

```

```c
// File: WIN31/APPS/CALENDAR/CALDAY.C, line 465
     /* Register current changes and hide the caret. */
     if (vhwndFocus == vhwnd3)
	  CalSetFocus ((HWND)NULL);

     tmFirstOld = vtld [0].tm;
```

```c
// File: WIN31/APPS/CALENDAR/CALDAY.C, line 564
     /* Register current edits and hide the caret. */
     if (vhwndFocus == vhwnd3)
	  CalSetFocus ((HWND)NULL);

     for (ctm = 0; ctm < (ctmNew) && FGetNextLd (vtld [vlnLast].tm, &ldTemp);
```

```c
// File: WIN31/APPS/CALENDAR/CALDAY.C, line 728
     /* Store edits for current appointment description. */
     if (vhwndFocus == vhwnd3)
	  CalSetFocus ((HWND)NULL);

     /* Set the new current ln. */
```

```c
// File: WIN31/APPS/CALENDAR/CALDAY.C, line 763
     */
     if (vhwndFocus == vhwnd3)
          CalSetFocus (vhwnd3);

     InvalidateParentQdEc (nOldLn);  /* Bug 6932: redraw over old focus */
```

```c
// File: WIN31/APPS/CALENDAR/CALFILE.C, line 313
     */
     hwndFocus = GetFocus ();
     CalSetFocus ((HWND)NULL);

     /* See if this date is already in the tdd. */
```

<details>
<summary>Additional use sites</summary>

```c
// File: WIN31/APPS/CALENDAR/CALFILE.C, line 324
                  already put up the error message.
               */
               CalSetFocus (hwndFocus);
               return (FALSE);
               }
```

```c
// File: WIN31/APPS/CALENDAR/CALFILE.C, line 399
               DrUnlock (idrKickOut);
               DeleteEmptyDd (itdd);
               CalSetFocus (hwndFocus);
               return (FALSE);
               }
```

```c
// File: WIN31/APPS/CALENDAR/CALFILE.C, line 424
               */
               DeleteEmptyDd (itdd);
               CalSetFocus (hwndFocus);
               return (FALSE);
               }
```

```c
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 496
     hwndFocus = GetFocus();
     FGetDateDr (DtFromPd3 (&vd3Sel));
     CalSetFocus(hwndFocus);
     }

```

```c
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 877
        be gone.)
      */
     CalSetFocus ((HWND)NULL);


```

```c
// File: WIN31/APPS/CALENDAR/CALMAIN.C, line 106
                    {
                    /* Give the focus to the monthly calendar. */
                    CalSetFocus (vhwnd2B);
                    }
                else
```

```c
// File: WIN31/APPS/CALENDAR/CALMAIN.C, line 113
                       description edit control.
                    */
                    CalSetFocus (vhwnd3);
                    }
                return (TRUE);
```

```c
// File: WIN31/APPS/CALENDAR/CALMAIN.C, line 171
                case VK_TAB:
                    /* Switch to the notes area. */
                    CalSetFocus (vhwnd2C);
                    break;

```

```c
// File: WIN31/APPS/CALENDAR/CALMON2.C, line 129
          /* Give the focus to the calendar if it doesn't already have it. */
          if (GetFocus () != vhwnd2B)
               CalSetFocus (vhwnd2B);

          /* Switch to day mode for the day the user double clicked on. */
```

```c
// File: WIN31/APPS/CALENDAR/CALMON2.C, line 353
               case VK_TAB:
                    /* Switch to the notes area. */
                    CalSetFocus (vhwnd2C);
                    break;

```

```c
// File: WIN31/APPS/CALENDAR/CALMON2.C, line 465
     hwndFocus = GetFocus ();
     fOk = FGetDateDr (DtFromPd3 (&vd3To));
     CalSetFocus (hwndFocus);
     return (fOk);
     }
```

```c
// File: WIN31/APPS/CALENDAR/CALMONTH.C, line 591
             get set to the wrong thing (like Wnd3)).
          */
          CalSetFocus ((HWND)NULL);

          /* Say we are in Month mode. */
```

```c
// File: WIN31/APPS/CALENDAR/CALMONTH.C, line 623
             the calendar.
          */
          CalSetFocus (vhwndFocus == vhwnd2C ? vhwnd2C : vhwnd2B);
          }
     }
```

```c
// File: WIN31/APPS/CALENDAR/CALPRINT.C, line 124
			 /* line added to fix keyboard hanging when Calendar
			    is run under ver3.0 rel 1.11 */
			 CalSetFocus (GetDlgItem(hwnd, IDCN_FROMDATE));
			 break;

```

```c
// File: WIN31/APPS/CALENDAR/CALPRINT.C, line 1024
	       SetDlgItemText (hwnd, IDCN_PATH,
		(LPSTR)PFileInPath (vszFileSpec));
	       CalSetFocus (hwnd);
	       return (TRUE);

```

```c
// File: WIN31/APPS/CALENDAR/CALREM.C, line 56
			 /* line added to fix keyboard hanging problem when
			    Calendar is run under ver 3.0 rel 1.11 */
			 CalSetFocus (GetDlgItem (hwnd, IDCN_FROMDATE));
                         break;

```

```c
// File: WIN31/APPS/CALENDAR/CALREM.C, line 133
        into a DR that has been removed.
     */
     CalSetFocus ((HWND)NULL);

     /* Free up any DRs within the range of dates to be removed. */
```

```c
// File: WIN31/APPS/CALENDAR/CALREM.C, line 187
             so the correct day will get selected by UpdateMonth.
          */
          CalSetFocus (vhwndFocus);
          vd3To = vd3Sel;
          UpdateMonth ();
```

```c
// File: WIN31/APPS/CALENDAR/CALSPECL.C, line 80
        with the tqr).
     */
     CalSetFocus ((HWND)NULL);

     /* Insert a new QR for the special time with the special time bit set.
```

```c
// File: WIN31/APPS/CALENDAR/CALSPECL.C, line 125
        with the tqr).
     */
     CalSetFocus ((HWND)NULL);

     /* Before deleting the QR, see if it had an alarm. */
```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 166
int  PASCAL     XcoWnd1 (VOID);
int  PASCAL     YcoWnd1 (VOID);
VOID PASCAL     far CalSetFocus (HWND);
VOID PASCAL     InitMenuItems (VOID);
VOID PASCAL     CalWinIniChange(VOID);
```

</details>

## Calls

No calls to documented-scope functions were detected in this body.

## Related

- [FCalSize](/functions/calendar/fcalsize) (`WIN31/APPS/CALENDAR/CAL.C:24`)
- [FileDragOpen](/functions/calendar/filedragopen) (`WIN31/APPS/CALENDAR/CAL.C:147`)
- [doDrop](/functions/calendar/dodrop) (`WIN31/APPS/CALENDAR/CAL.C:163`)
- [CalWndProc](/functions/calendar/calwndproc) (`WIN31/APPS/CALENDAR/CAL.C:183`)
- [XcoWnd1](/functions/calendar/xcownd1) (`WIN31/APPS/CALENDAR/CAL.C:628`)
- [YcoWnd1](/functions/calendar/ycownd1) (`WIN31/APPS/CALENDAR/CAL.C:652`)
- [InitMenuItems](/functions/calendar/initmenuitems) (`WIN31/APPS/CALENDAR/CAL.C:687`)
- [CalWinIniChange](/functions/calendar/calwininichange) (`WIN31/APPS/CALENDAR/CAL.C:771`)
