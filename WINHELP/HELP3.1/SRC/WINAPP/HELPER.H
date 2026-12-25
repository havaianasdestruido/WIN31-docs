/***************************************************************************
*
*  HELPER.H
*
*  Copyright (C) Microsoft Corporation 1989.
*  All Rights reserved.
*
*****************************************************************************
*
*  Program Description: Exports helper routines for HWPROC.C
*
*****************************************************************************
*
*  Revision History: Created 10/5/89 by Robert Bunney
* 05-Oct-1989 RobertBu  Created.
* 04-Oct-1990 LeoN      Add FCloneHde
* 19-Oct-1990 LeoN      Change FReplaceHde and FCloneHde to take a window
*                       member name instead of an hwnd.
* 04-Jan-1991 LeoN      Remove force param from EnableDisable
* 31-Jan-1991 LeoN      Add force param back to EnableDisable
* 01-Feb-1991 LeoN      Member names are now passed as near strings to avoid
*                       DS movement problems.
* 16-Oct-1991 BethF     Added UpdateWinIniValues() function.
*
*****************************************************************************
*
*  Known Bugs:
*
****************************************************************************/

PUBLIC VOID FAR PASCAL SizeWindows         (HWND, WORD, LONG, BOOL, BOOL);
PUBLIC BOOL FAR PASCAL DispatchProc        (HWND, GH);
PUBLIC BOOL FAR PASCAL ExecAPI             (QHLP);
PUBLIC BOOL FAR PASCAL FReplaceHde         (NSZ, FM, HDE);
PUBLIC BOOL FAR PASCAL FCloneHde           (NSZ, FM, HDE);
PUBLIC VOID FAR PASCAL SetCaptionHde       (HDE, HWND, BOOL);
PUBLIC VOID FAR PASCAL EnableDisable       (HDE, BOOL);
PUBLIC VOID FAR PASCAL Cleanup             (VOID);
PUBLIC LONG FAR PASCAL LGetSmallTextExtent (char FAR *qszText);
PUBLIC VOID FAR PASCAL UpdateWinIniValues  ( HDE, LPSTR );

PUBLIC VOID FAR cdecl  Goto                (HWND, WORD,...);
PUBLIC VOID FAR cdecl  TopicGoto           (WORD, QV);
