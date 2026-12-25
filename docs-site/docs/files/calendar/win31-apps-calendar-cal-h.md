---
title: "CAL.H file reference · WIN31-docs"
description: "Source file WIN31/APPS/CALENDAR/CAL.H in the calendar module of WIN31-docs: 662 lines, C (tree-sitter), documenting 0 function definitions and prototypes with"
keywords: ["CAL.H", "calendar", "C", "WIN31-docs"]
slug: "/files/calendar/win31-apps-calendar-cal-h"
sidebar_label: "CAL.H"
---

# `WIN31/APPS/CALENDAR/CAL.H`

Windows Calendar Copyright (c) 1985 by Microsoft Corporation, all rights reserved. Written by Mark L. Chamberlin, consultant to Microsoft. ***** cal.h

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| Lines | 662 |
| Parse method | tree-sitter |
| Degraded parse | no |
| Source | [WIN31/APPS/CALENDAR/CAL.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CAL.H) |

## Functions and prototypes

No functions were detected in this file.

## Globals

| Name | Line | Declaration |
| --- | --- | --- |
| `DT` | 43 | `typedef unsigned DT; /*** DT - date packed into 2 bytes - the number` |
| `OBK` | 61 | `typedef WORD OBK; /*** Offset in Blocks within a file -` |
| `DL` | 67 | `typedef WORD DL; /*** DL - Date Location. Bit 15 is 0` |
| `LPBYTE` | 106 | `typedef BYTE FAR *LPBYTE;` |
| `TM` | 121 | `typedef int TM; /*** - Time packed into an int - the number of` |

## Types and macros

- Structs/classes: none detected.
- Enums: none detected.

| Macro | Line | Replacement |
| --- | --- | --- |
| `PT_LEN` | 46 | `50` |
| `DTNIL` | 49 | `0xFFFF /* An impossible DT. Note that by making this` |
| `DTFIRST` | 58 | `0 /* The DT for January 1, 1980. */` |
| `DTLAST` | 59 | `0xAB35 /* The DT for December 31, 2099. */` |
| `DLNIL` | 74 | `0xFFFF /* An impossible DL - it means the date is` |
| `DLNOCHANGE` | 77 | `0xFFFE /* An impossible DL that means don't change` |
| `DLSPECIALLOW` | 80 | `0xFFFE /* The lowest special DL. */` |
| `DLFCHANGEFILEMASK` | 82 | `0x8000 /* Mask for getting at the change file` |
| `DLOBKMASK` | 85 | `0x7FFF /* Mask for getting at the OBK in a DL. */` |
| `BLOCKWRITE` | 86 | `0x0010 /* mask for disallowing other copies of` |
| `MONTHJAN` | 115 | `0 /* Representation of January in a D3.wMonth */` |
| `MONTHFEB` | 116 | `1 /* Representation of February in a D3.wMonth */` |
| `MONTHDEC` | 117 | `11 /* Representation of December in a D3.wMonth */` |
| `YEAR1980` | 118 | `0 /* Representation of 1980 in a D3.wYear */` |
| `YEAR2099` | 119 | `119 /* Representation of 2099 in a D3.wYear */` |
| `TMLAST` | 124 | `(24 * 60 - 1)` |
| `TMNILHIGH` | 125 | `(TMLAST + 1)` |
| `TMNILLOW` | 126 | `-1` |
| `TMNOON` | 127 | `(12 * 60)` |
| `OTQRNIL` | 135 | `0xFFFF` |
| `CBQRHEAD` | 157 | `(sizeof (QR) - sizeof (char))` |
| `CCHQDMAX` | 169 | `80 /* Maximum number of text characters in` |
| `PAGENUMMAX` | 174 | `4 /* max num. digits of page number displayable` |
| `CCHJUST` | 177 | `3 /* size of array containing justified` |
| `CCHNONJUST` | 180 | `10 /* size of array containing non-justified` |
| `CBNOTESMAX` | 187 | `400 /* Maximum length of notes including unformatted` |
| `CLNNOTES` | 191 | `3 /* The number of lines of notes. */` |
| `CBSOFTBREAKSMAX` | 197 | `(3 * (CLNNOTES - 1))` |
| `CBNOTESTEXTMAX` | 203 | `(CBNOTESMAX - 1 - CBSOFTBREAKSMAX)` |
| `CBBK` | 214 | `64 /*** BK - disk block. The size of a disk block` |
| `CBKDRMAX` | 225 | `32` |
| `CBDRMAX` | 226 | `(CBKDRMAX * CBBK)` |
| `CBDRHEAD` | 229 | `(sizeof (WORD) + sizeof (DT) + sizeof (BOOL) \\` |
| `CBDRDATAMAX` | 233 | `(CBDRMAX - CBDRHEAD)` |
| `CBTQRMAX` | 236 | `(CBDRDATAMAX - CBNOTESMAX)` |
| `CDR` | 254 | `3 /* The number of DRs in memory. */` |
| `IDRNIL` | 255 | `0xFFFF /* An inpossible idr. */` |
| `CCHFILESPECMAX` | 260 | `128` |
| `CCHFILTERMAX` | 261 | `64 /* max. length of filter string for Fileopen */` |
| `CCHFILENAMEANDEXTMAX` | 265 | `12` |
| `CCHSZWINDOWTEXTMAX` | 270 | `(CCHSZCALENDARDASH + CCHFILENAMEANDEXTMAX)` |
| `CBMAGIC` | 273 | `8` |
| `CBCDD` | 274 | `sizeof (int)` |
| `CBMINEARLYRING` | 275 | `sizeof (WORD)` |
| `CBFSOUND` | 276 | `sizeof (BOOL)` |
| `CBMDINTERVAL` | 277 | `sizeof (int)` |
| `CBMININTERVAL` | 278 | `sizeof (int)` |
| `CBFHOUR24` | 279 | `sizeof (BOOL)` |
| `CBTMSTART` | 280 | `sizeof (TM)` |
| `OBMAGIC` | 283 | `0` |
| `OBCDD` | 284 | `(OBMAGIC + CBMAGIC)` |
| `OBMINEARLYRING` | 285 | `(OBCDD + CBCDD)` |
| `OBFSOUND` | 286 | `(OBMINEARLYRING + CBMINEARLYRING)` |
| `OBMDINTERVAL` | 287 | `(OBFSOUND + CBFSOUND)` |
| `OBMININTERVAL` | 288 | `(OBMDINTERVAL + CBMDINTERVAL)` |
| `OBFHOUR24` | 289 | `(OBMININTERVAL + CBMININTERVAL)` |
| `OBTMSTART` | 290 | `(OBFHOUR24 + CBFHOUR24)` |
| `CBMONTHARRAY` | 293 | `56 /* Number of bytes in the month array. was 49 */` |
| `GRAYOUT` | 295 | `(DWORD)0x00FA0089 /* dest = dest OR pattern */` |
| `CCHMONTH` | 297 | `20 /* The longest month name. */` |
| `CCHYEAR` | 298 | `4 /* Chars in a year (e.g., 1985). */` |
| `CCHTIMESZ` | 299 | `12 /* Absolute maximum number of chars in a zero` |
| `SAMPLETIME` | 304 | `600 /* arbitrary time used for calculating` |
| `CCHDATEDISP` | 307 | `64 /* The number of characters in a zero` |
| `CCHBUFMAX` | 313 | `256` |
| `LRMARGINMAX` | 314 | `30 /* max. allowable left+right margin */` |
| `TBMARGINMAX` | 315 | `15 /* max. allowabe top+bottom margin */` |
| `CCHDASHDATE` | 316 | `11 /* Maximum length of zero terminated` |
| `MAXHDRFTRLENGTH` | 320 | `80 /* maximum length of header/footer */` |
| `MARK_BOX` | 322 | `128 /* Bit indicating the date is marked. */` |
| `MARK_PARENTHESES` | 323 | `256 /* Bit indicating the date is marked. */` |
| `MARK_CIRCLE` | 324 | `512 /* Bit indicating the date is marked. */` |
| `MARK_CROSS` | 325 | `1024 /* Bit indicating the date is marked. */` |
| `MARK_UNDERSCORE` | 326 | `2048 /* Bit indicating the date is marked. */` |
| `TODAY` | 329 | `64 /* Bit indicating the date is today. */` |
| `CLEARMARKEDBITS` | 331 | `127 /* bit mask for clearing marked bits */` |
| `SCROLLMONTHLAST` | 333 | `1439 /* Can scroll from 0 to SCROLLMONTHLAST while` |
| `TWELVEHOURS` | 336 | `720 /* number of minutes in half a day */` |
| `MDINTERVAL15` | 337 | `0 /* Interval is 15 minutes. */` |
| `MDINTERVAL30` | 338 | `1 /* Interval is 30 minutes. */` |
| `MDINTERVAL60` | 339 | `2 /* Interval is 60 minutes. */` |
| `LNNIL` | 341 | `-1 /* An invalid ln. */` |
| `ALARMBEEP` | 343 | `0 /* Value sent to MessageBeep. */` |
| `CALARMBEEPS` | 344 | `4 /* The total number of beeps in an alarm. */` |
| `IDCM_NEW` | 349 | `0` |
| `IDCM_OPEN` | 350 | `1` |
| `IDCM_SAVE` | 351 | `2` |
| `IDCM_SAVEAS` | 352 | `3` |
| `IDCM_PRINT` | 353 | `4` |
| `IDCM_REMOVE` | 354 | `5` |
| `IDCM_CUT` | 356 | `6` |
| `IDCM_COPY` | 357 | `7` |
| `IDCM_PASTE` | 358 | `8` |
| `IDCM_DAY` | 360 | `9` |
| `IDCM_MONTH` | 361 | `10` |
| `IDCM_TODAY` | 363 | `11` |
| `IDCM_PREVIOUS` | 364 | `12` |
| `IDCM_NEXT` | 365 | `13` |
| `IDCM_DATE` | 366 | `14` |
| `IDCM_SET` | 368 | `15` |
| `IDCM_CONTROLS` | 369 | `16` |
| `IDCM_MARK` | 371 | `17` |
| `IDCM_SPECIALTIME` | 372 | `18` |
| `IDCM_DAYSETTINGS` | 373 | `19` |
| `IDCM_ABOUT` | 375 | `20` |
| `IDCM_DEL` | 376 | `21` |
| `IDCM_EXIT` | 377 | `22` |
| `IDCM_START` | 380 | `23` |
| `IDCM_START12` | 381 | `24` |
| `IDCM_PAGESETUP` | 385 | `132` |
| `IDCM_PRINTERSETUP` | 386 | `100` |
| `IDCM_ACTIVEWINDOW` | 387 | `134` |
| `IDCM_SEARCH` | 391 | `33` |
| `IDCM_USINGHELP` | 393 | `40` |
| `IDCM_HELP` | 394 | `41` |
| `CIDD` | 403 | `10 /* The number of dialog ids in` |
| `IDD_SAVEAS` | 408 | `1` |
| `IDD_PRINT` | 409 | `2` |
| `IDD_REMOVE` | 410 | `3` |
| `IDD_DATE` | 411 | `4` |
| `IDD_CONTROLS` | 412 | `5` |
| `IDD_SPECIALTIME` | 413 | `6` |
| `IDD_DAYSETTINGS` | 414 | `7` |
| `IDD_ABOUT` | 415 | `8` |
| `IDD_ACKALARMS` | 416 | `9` |
| `IDD_PAGESETUP` | 417 | `10 /* for the new Page Setup Dialog */` |
| `IDD_OPEN` | 419 | `11 /* The open dialog is not included in` |
| `IDD_MARK` | 424 | `12 /* putting this in vrglpfnDialog and` |
| `IDD_ABORTPRINT` | 427 | `14 /* The abort print dialog is not included` |
| `IDCN_IGNORE` | 437 | `-1` |
| `IDCN_EDIT` | 441 | `3` |
| `IDCN_LISTBOX` | 442 | `4` |
| `IDCN_PATH` | 443 | `5` |
| `IDCN_FROMDATE` | 444 | `6` |
| `IDCN_TODATE` | 445 | `7` |
| `IDCN_EARLYRING` | 446 | `8` |
| `IDCN_SOUND` | 447 | `9` |
| `IDCN_INSERT` | 448 | `10` |
| `IDCN_DELETE` | 449 | `11` |
| `IDCN_MIN15` | 450 | `12` |
| `IDCN_MIN30` | 451 | `13` |
| `IDCN_MIN60` | 452 | `14` |
| `IDCN_HOUR12` | 453 | `15` |
| `IDCN_HOUR24` | 454 | `16` |
| `IDCN_STARTINGTIME` | 455 | `17` |
| `IDCN_MARKBOX` | 459 | `18` |
| `IDCN_MARKPARENTHESES` | 460 | `19` |
| `IDCN_MARKCIRCLE` | 461 | `20` |
| `IDCN_MARKCROSS` | 462 | `21` |
| `IDCN_MARKUNDERSCORE` | 463 | `22` |
| `IDCN_AM` | 465 | `23` |
| `IDCN_PM` | 466 | `24` |
| `IDCN_LISTBOXDIR` | 467 | `25 /* for the new Open File Dialog */` |
| `IDCN_TEXT` | 468 | `26 /* for new Open File Dialog */` |
| `IDCN_READONLY` | 469 | `27 /* for new Open File Dialog */` |
| `IDCN_EDITHEADER` | 473 | `28` |
| `IDCN_EDITFOOTER` | 474 | `29` |
| `IDCN_EDITMARGINLEFT` | 475 | `30` |
| `IDCN_EDITMARGINRIGHT` | 476 | `31` |
| `IDCN_EDITMARGINTOP` | 477 | `32` |
| `IDCN_EDITMARGINBOT` | 478 | `33` |
| `IDECQD` | 481 | `100 /* ID of appointment description` |
| `IDECNOTES` | 484 | `101 /* ID of notes area edit control. */` |
| `IDHORZSCROLL` | 488 | `201` |
| `IDFILEORIGINAL` | 496 | `0` |
| `IDFILECHANGE` | 497 | `1` |
| `IDFILENEW` | 498 | `2` |
| `CFILE` | 499 | `3 /* Number of files. */` |
| `CCHSZCALENDARDASH` | 502 | `50 /* Length of string "Calendar - ",` |
| `IDS_UNTITLED` | 510 | `0` |
| `IDS_CALENDAR` | 511 | `1` |
| `IDS_BADDATE` | 512 | `2` |
| `IDS_BADDATERANGE` | 513 | `3` |
| `IDS_BADTIME` | 514 | `4` |
| `IDS_NOCREATECHANGEFILE` | 515 | `5` |
| `IDS_NOCHANGEFILE` | 516 | `6` |
| `IDS_ERRORWRITINGCHANGES` | 517 | `7` |
| `IDS_ERRORREADINGDATE` | 518 | `8` |
| `IDS_TIMETOSAVE` | 519 | `9` |
| `IDS_OUTOFMEMORY` | 520 | `10` |
| `IDS_RENAMEFAILED` | 521 | `11` |
| `IDS_SAVEFAILED` | 522 | `12` |
| `IDS_DISKFULL` | 523 | `13` |
| `IDS_FILEEXISTS` | 524 | `14` |
| `IDS_SAVECHANGES` | 525 | `15` |
| `IDS_FILENOTFOUND` | 526 | `16` |
| `IDS_NOTCALFILE` | 527 | `17` |
| `IDS_CANNOTREADFILE` | 528 | `18` |
| `IDS_BADEARLYRING` | 529 | `19` |
| `IDS_NOTSPECIALTIME` | 530 | `20` |
| `IDS_NOSUCHTIME` | 531 | `21` |
| `IDS_TIMEALREADYINUSE` | 532 | `22` |
| `IDS_CANNOTPRINT` | 533 | `23` |
| `IDS_CALENDARDASH` | 534 | `24` |
| `IDS_TOOMANYDATES` | 535 | `25` |
| `IDS_DATEISFULL` | 536 | `26` |
| `IDS_TEXTTRUNCATED` | 537 | `27` |
| `IDS_GIVEMEFIRST` | 543 | `28` |
| `IDS_GIVEMEORIGINAL` | 544 | `28` |
| `IDS_GIVEMECHANGEFILE` | 545 | `29` |
| `IDS_GIVEMENEW` | 546 | `30` |
| `IDS_BADFILENAME` | 548 | `31` |
| `IDS_NEDSTP` | 550 | `32` |
| `IDS_NEMTP` | 551 | `33` |
| `IDS_ALARMSYNC` | 552 | `34` |
| `IDS_NOTIMER` | 553 | `35` |
| `IDS_DATERANGE` | 554 | `36` |
| `IDS_DATESUBRANGE` | 555 | `37` |
| `IDS_TIMESUBRANGE` | 556 | `38` |
| `IDS_NOCREATE` | 557 | `39` |
| `IDS_MERGE1` | 558 | `40` |
| `IDS_FILEEXTENSION` | 559 | `41` |
| `IDS_FILEREADONLY` | 561 | `42 /* string id for Read Only error msg */` |
| `IDS_BLANK` | 562 | `43 /* " " " a blank character */` |
| `IDS_MARKCIRCLE` | 563 | `44 /* " " " a "o" mark symbol */` |
| `IDS_MARKLEFTPAREN` | 564 | `45 /* " " " a "(" mark symbol */` |
| `IDS_MARKRIGHTPAREN` | 565 | `46 /* " " " a ")" mark symbol */` |
| `IDS_MARKCROSS` | 566 | `47 /* " " " a "*" mark symbol */` |
| `IDS_PNAMEPREFIX` | 567 | `48 /* " " " "\\\\*" string */` |
| `IDS_BLANKSTRING` | 568 | `49 /* string composed of blank characters */` |
| `IDS_HELPFILE` | 569 | `50 /* Help filename */` |
| `IDS_INCORRECTSYNTAX` | 570 | `51` |
| `IDS_LETTERS` | 571 | `52 /* letters used in Page Setup */` |
| `IDS_FILTERTEXT` | 572 | `53 /* Filter text for File/Open dialog */` |
| `IDS_ALLFILES` | 573 | `54 /* more Filter text */` |
| `IDS_OPENCAPTION` | 574 | `55 /* caption text for fileopen dlg */` |
| `IDS_SAVEASCAPTION` | 575 | `56 /* caption text for saveas dlg */` |
| `IDS_PRNSETUPDRVFAIL` | 576 | `57 /* PrintDlg gave PDERR_LOADDRVFAILURE */` |
| `IDS_HEADER` | 578 | `100 /* Page Setup stuff. */` |
| `IDS_FOOTER` | 579 | `101` |
| `IDS_LEFT` | 580 | `102` |
| `IDS_RIGHT` | 581 | `103` |
| `IDS_TOP` | 582 | `104` |
| `IDS_BOTTOM` | 583 | `105` |
| `CSTRINGS` | 586 | `57 /* The number of strings loaded from the` |
| `CCHSTRINGSMAX` | 590 | `4096 /* The total length of all loaded strings` |
| `CM_PROCALARMS` | 601 | `WM_USER+100` |
| `vszUntitled` | 606 | `vrgsz [IDS_UNTITLED]` |
| `vszCalendar` | 607 | `vrgsz [IDS_CALENDAR]` |
| `vszBadDate` | 608 | `vrgsz [IDS_BADDATE]` |
| `vszBadDateRange` | 609 | `vrgsz [IDS_BADDATERANGE]` |
| `vszBadTime` | 610 | `vrgsz [IDS_BADTIME]` |
| `vszNoCreateChangeFile` | 611 | `vrgsz [IDS_NOCREATECHANGEFILE]` |
| `vszNoChangeFile` | 612 | `vrgsz [IDS_NOCHANGEFILE]` |
| `vszErrorWritingChanges` | 613 | `vrgsz [IDS_ERRORWRITINGCHANGES]` |
| `vszErrorReadingDate` | 614 | `vrgsz [IDS_ERRORREADINGDATE]` |
| `vszTimeToSave` | 615 | `vrgsz [IDS_TIMETOSAVE]` |
| `vszOutOfMemory` | 616 | `vrgsz [IDS_OUTOFMEMORY]` |
| `vszRenameFailed` | 617 | `vrgsz [IDS_RENAMEFAILED]` |
| `vszFileExtension` | 618 | `vrgsz [IDS_FILEEXTENSION]` |
| `vszSaveFailed` | 619 | `vrgsz [IDS_SAVEFAILED]` |
| `vszDiskFull` | 620 | `vrgsz [IDS_DISKFULL]` |
| `vszFileExists` | 621 | `vrgsz [IDS_FILEEXISTS]` |
| `vszSaveChanges` | 622 | `vrgsz [IDS_SAVECHANGES]` |
| `vszFileNotFound` | 623 | `vrgsz [IDS_FILENOTFOUND]` |
| `vszNotCalFile` | 624 | `vrgsz [IDS_NOTCALFILE]` |
| `vszCannotReadFile` | 625 | `vrgsz [IDS_CANNOTREADFILE]` |
| `vszBadEarlyRing` | 626 | `vrgsz [IDS_BADEARLYRING]` |
| `vszNotSpecialTime` | 627 | `vrgsz [IDS_NOTSPECIALTIME]` |
| `vszNoSuchTime` | 628 | `vrgsz [IDS_NOSUCHTIME]` |
| `vszTimeAlreadyInUse` | 629 | `vrgsz [IDS_TIMEALREADYINUSE]` |
| `vszCannotPrint` | 630 | `vrgsz [IDS_CANNOTPRINT]` |
| `vszCalendarDash` | 631 | `vrgsz [IDS_CALENDARDASH]` |
| `vszTooManyDates` | 632 | `vrgsz [IDS_TOOMANYDATES]` |
| `vszDateIsFull` | 633 | `vrgsz [IDS_DATEISFULL]` |
| `vszTextTruncated` | 634 | `vrgsz [IDS_TEXTTRUNCATED]` |
| `vszBadFileName` | 635 | `vrgsz [IDS_BADFILENAME]` |
| `vszAlarmSync` | 636 | `vrgsz [IDS_ALARMSYNC]` |
| `vszFileReadOnly` | 637 | `vrgsz [IDS_FILEREADONLY]` |
| `vszBlank` | 638 | `vrgsz [IDS_BLANK]` |
| `vszPathnamePrefix` | 639 | `vrgsz [IDS_PNAMEPREFIX]` |
| `vszMarkLeftParen` | 640 | `vrgsz [IDS_MARKLEFTPAREN]` |
| `vszMarkRightParen` | 641 | `vrgsz [IDS_MARKRIGHTPAREN]` |
| `vszMarkCircle` | 642 | `vrgsz [IDS_MARKCIRCLE]` |
| `vszMarkCross` | 643 | `vrgsz [IDS_MARKCROSS]` |
| `vszBlankString` | 644 | `vrgsz [IDS_BLANKSTRING]` |
| `vszHelpFile` | 645 | `vrgsz [IDS_HELPFILE]` |
| `vszIncorrectSyntax` | 646 | `vrgsz [IDS_INCORRECTSYNTAX]` |
| `vszTooManyDates` | 647 | `vrgsz [IDS_TOOMANYDATES]` |
| `vszDateIsFull` | 648 | `vrgsz [IDS_DATEISFULL]` |
| `vszTextTruncated` | 649 | `vrgsz [IDS_TEXTTRUNCATED]` |
| `vszFilterText` | 650 | `vrgsz [IDS_FILTERTEXT]` |
| `vszAllFiles` | 651 | `vrgsz [IDS_ALLFILES]` |
| `vszOpenCaption` | 652 | `vrgsz [IDS_OPENCAPTION]` |
| `vszSaveasCaption` | 653 | `vrgsz [IDS_SAVEASCAPTION]` |
| `vszLoadDrvFailed` | 654 | `vrgsz [IDS_PRNSETUPDRVFAIL]` |
