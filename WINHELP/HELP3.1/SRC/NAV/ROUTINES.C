/*****************************************************************************
*
*  ROUTINES.C
*
*  Copyright (C) Microsoft Corporation 1990.
*  All Rights reserved.
*
******************************************************************************
*
*  Module Intent: Encapuslates routines and data structures used for the
*                 macro language to find routines.
*
******************************************************************************
*
*  Testing Notes
*
******************************************************************************
*
*  Current Owner: Robert Bunney
*
******************************************************************************
*
*  Released by Development:     (date)
*
*****************************************************************************/

/*****************************************************************************
*
*  Revision History:
*
*  07/11/90  w-bethf  Fixed prototypes for Scroll and DestroyMenuItem
*  07/16/90  RobertBu Added DOS local export of proc20 and proc21
*  07/19/90  RobertBu Combined DOS and WINDOWS versions of bindLocalExport
*            so that CheckMacro() can check WinHelp macros.
*  07/22/90  RobertBu Added PopupContents, PopupId, and JumpId to macro
*            export list.
*  07/23/90  Added JumpHash() and PopupHash() as new macros.
*  07/25/90  RobertBu Fixed bad define preventing the test driver from
*            correctly running its tests.
*  07/30/90  RobertBu Added short forms for PopupContext and PopupId.  Changed
*            SetIndex to SetContents.
*  08/01/90  RobertBu Fixed a bad "prototype" for the JumpHelpOnHelp()
*            macro.
*  08/06/90  RobertBu Changed "ShowKeywords" to "JumpKeywords"
*  10/10/90  JohnSc   Changed "CBT_Launch" to "LaunchCBT"
*  10/04 90  LeoN Added SetHelpFocus
*  10/30/90  RobertBu Added ChangeButtonBinding() macro
*  11/04/90  RobertBu Added menu action functionality, and authorable menu
*            functionality.
*  11/06/90  RobertBu Added AddAccelerator()
*  12/08/90  RobertBu FHohQch -> SetHelpOn
*  12/12/90  Robertbu Changed the names of the button enabling routines
*  12/18/90  RobertBu Added new *Mark and conditional routines
*  01/04/91  RobertBu Changed "popup" to "menu" for menu routines
*  02/04/91  Maha     chnaged ints to INT
*  02/06/91  RobertBu Added LaunchCBTByName() to macro language
*  02/06/91  RobertBu Added short forms of LaunchCBT macros
*  02/08/91  RobertBu Made language case insensitive, made button and macro
*                     calls use near strings.
*  03/28/91  RobertBu Added InsertItem() macro #993
*  04/07/91  RobertBu Added short forms for many macros (#1023)
*  04/16/91  RobertBu Added PositionWindow, CloseWindow, and FocusWindow
*                     macros (#1037, #1031).
*  04/22/91  LeoN     Put "RegisterRoutines" back in the list (#1057)
*  05/20/91  LeoN     Add DiscardDLLList
*  05/28/91  LeoN     HELP31 #1145: Don't add registered routines to global
*                     list more than once.
*  05/29/91  LeoN     Fix that fix.
*  08/08/91  LeoN     Add HelpOnTop
*  22-Nov-91 BethF    HELP31 #1167: Added RemoveAccelerator, RA macros.
* 17-Dec-1991 RussPJ  3.1 #1285 - Added fMacroFlag semaphore
*
*****************************************************************************/

#define publicsw extern

#if defined (WIN) && !defined (SHED)
#define H_DE
#define H_MISCLYR
#define H_DLL
#define H_BUTTON
#define H_BINDING
#define H_NAV
#define H_GENMSG
#endif
#define H_LL
#define H_STR
#define H_SECWIN

#include <help.h>

#include "routines.h"

_subsystem(BINDING);


/*****************************************************************************
*                                                                            *
*                               Defines                                      *
*                                                                            *
*****************************************************************************/

#define SzDLLName(pgbind) ((QCH)(pgbind->rgbData+pgbind->ichDLL))
#define SzFunc(pgbind)    ((QCH)(pgbind->rgbData+pgbind->ichFunc))
#define SzProto(pgbind)   ((QCH)(pgbind->rgbData+pgbind->ichProto))
#define MAX_BINDDATA 255

/*****************************************************************************
*                                                                            *
*                               Typedefs                                     *
*                                                                            *
*****************************************************************************/

typedef struct                          /* Struct for table driven local    */
  {                                     /*   (i.e. within help) routines    */
  char *szFunc;
  char *szProto;
  FARPROC lpfn;
  } BIND, *PBIND;

typedef struct                          /* Struct for linked list global    */
  {                                     /*   (i.e. DLL) routines            */
  FARPROC lpfn;
  WORD ichDLL;
  WORD ichFunc;
  WORD ichProto;
  char rgbData[3];
  } GBIND, *PGBIND, FAR *QGBIND;

/*****************************************************************************
*                                                                            *
*                               Prototypes                                   *
*                                                                            *
*****************************************************************************/

BOOL  FAR PASCAL FRegisterDLL(QCH, QCH, QCH);

/*****************************************************************************
*                                                                            *
*                            Static Variables                                *
*                                                                            *
*****************************************************************************/

PRIVATE LL llGBind = nilLL;             /* Linked list for registered DLLs  */

PRIVATE BIND bindLocalExport[] =
  {
  NULL, NULL, 0,                  /* Invalid table entry              */
  "ExecProgram",           "Su",                   HelpExec,
  "EP",                    "Su",                   HelpExec,
  "FileOpen",               "",                    FileOpen,
  "Print",                  "",                    Print,
  "PrinterSetup",           "",                    PrinterSetup,
  "Exit",                   "",                    Exit,
  "Annotate",               "",                    Annotate,
  "CopyTopic",              "",                    Copy,
  "CopyDialog",             "",                    CopySpecial,
  "BookmarkDefine",         "",                    BookmarkDefine,
  "BookmarkMore",           "",                    BookmarkMore,
  "HelpOn",                 "",                    HelpOn,
  "HelpOnTop",                 "",                 HelpOnTop,
  "About",                  "",                    About,
  "Command",                "u",                   Command,
  "CreateButton",           "sss",                 VCreateAuthorButton,
  "CB",                     "sss",                 VCreateAuthorButton,
  "ChangeButtonBinding",    "ss",                  VChgAuthorButtonMacro,
  "CBB",                    "ss",                  VChgAuthorButtonMacro,
  "DestroyButton",           "s",                  VDestroyAuthorButton,
  "RegisterRoutine",        "SSS",                 FRegisterDLL,
  "RR",                     "SSS",                 FRegisterDLL,
  "JumpContext",            "SU",                  FJumpContext,
  "JC",                     "SU",                  FJumpContext,
  "PopupContext",           "SU",                  FPopupCtx,
  "PC",                     "SU",                  FPopupCtx,
  "JumpId",                 "SS",                  FJumpId,
  "JI",                     "SS",                  FJumpId,
  "PopupId",                "SS",                  FPopupId,
  "PI",                     "SS",                  FPopupId,
  "JumpHash",               "SU",                  FJumpHash,
  "PopupHash",              "SU",                  FPopupHash,
  "JumpContents",           "S",                   FJumpIndex,
  "JumpHelpOn",             "",                    FJumpHOH,
  "SetContents",            "SU",                  FSetIndex,
  "JumpKeyword",            "SS",                  FShowKey,
  "JK",                     "SS",                  FShowKey,
  "SetHelpOnFile",          "S",                   SetHelpOn,
  "DisableButton",          "s",                   DisableAuthorButton,
  "DB",                     "s",                   DisableAuthorButton,
  "EnableButton",           "s",                   EnableAuthorButton,
  "EB",                     "s",                   EnableAuthorButton,
  "Contents",               "",                    Index,
  "Search",                 "",                    Search,
  "Back",                   "",                    Back,
  "History",                "",                    History,
  "Prev",                   "",                    Prev,
  "Next",                   "",                    Next,
  "BrowseButtons",          "",                    BrowseButtons,
  "ExtInsertMenu",         "sssiu",                ExtInsertAuthorPopup,
  "InsertMenu",            "ssu",                  InsertAuthorPopup,
  "ExtInsertItem",          "ssssiu",              ExtInsertAuthorItem,
  "InsertItem",             "ssssi",               InsertAuthorItem,
  "AppendItem",             "ssss",                AppendAuthorItem,
  "ExtAbleItem",            "su",                  AbleAuthorItem,
  "EnableItem",             "s",                   EnableAuthorItem,
  "EI",                     "s",                   EnableAuthorItem,
  "DisableItem",            "s",                   DisableAuthorItem,
  "DI",                     "s",                   DisableAuthorItem,
  "CheckItem",              "s",                   CheckAuthorItem,
  "CI",                     "s",                   CheckAuthorItem,
  "UncheckItem",            "s",                   UncheckAuthorItem,
  "UI",                     "s",                   UncheckAuthorItem,
  "DeleteItem",             "s",                   DeleteAuthorItem,
  "ChangeItemBinding",      "ss",                  ChangeAuthorItem,
  "CIB",                    "ss",                  ChangeAuthorItem,
  "ResetMenu",              "",                    ResetAuthorMenus,
  "FloatingMenu",           "",                    FloatingAuthorMenu,
  "AddAccelerator",         "uus",                 AddAuthorAcc,
  "AA",                     "uus",                 AddAuthorAcc,
  "RemoveAccelerator",      "uu",                  RemAuthorAcc,
  "RA",                     "uu",                  RemAuthorAcc,
  "Generate",               "uUU",        (FARPROC)GenerateMessage,
  "IfThen",                 "iS",                  IfThen,
  "IfThenElse",             "iSS",                 IfThenElse,
  "Not",                    "i=i",                 FNot,
  "SaveMark",               "S",                   SaveMark,
  "GotoMark",               "S",                   GotoMark,
  "IsMark",                 "i=S",                 FMark,
  "DeleteMark",             "S",                   DeleteMark,
  "FocusWindow",            "s",                   FocusWin,
  "CloseWindow",            "s",                   CloseWin,
  "PW",                     "iiiius",              PositionWin,
  "PositionWindow",         "iiiius",              PositionWin,
#ifdef BINDDRV                          /* Used for BINDDRV.EXE             */
  "proc1",                  "uuuu",                proc1,
  "proc2",                  "uuUU",                proc2,
  "proc3",                  "uUs",                 proc3,
  "proc4",                  "",                    proc4,
  "proc5",                  "sss",                 proc5,
  "proc20",                 "iiii",                proc1,
  "proc21",                 "iiII",                proc2
#endif
  };

/*------------------------------------------------------------*\
| This is a semphore for un-interruptable macros
\*------------------------------------------------------------*/
static  BOOL  fMacroFlag = fFalse;

/**************************************************************\
|
| Routines
|
\**************************************************************/

/*****************************
-
-  Name:       QprocFindLocalRoutine
*
*  Purpose:    Finds entry in bind for function
*
*  Arguments:  sz       - Null terminated string containing function name
*              pchProto - Buffer to place prototype for function
*
*  Returns:    Function pointer of routine to call
*
*  Method:     Simple linear search of table with comparison
*
******************************/

_public FARPROC PASCAL FAR QprocFindLocalRoutine(sz, pchProto)
char *sz;
char *pchProto;
  {
  WORD i;
  for (i = 1; i < sizeof(bindLocalExport)/sizeof(bindLocalExport[0]); i++)
    if (!WCmpiSz(sz, bindLocalExport[i].szFunc))
       break;
  if (i < sizeof(bindLocalExport)/sizeof(bindLocalExport[0]))
    {
    if (CbLenSz(bindLocalExport[i].szProto) <= cchMAXPROTO)
      {
      SzCopy(pchProto, bindLocalExport[i].szProto);
      return bindLocalExport[i].lpfn;
      }
    }
  return NULL;
  }


/*****************************
*
-  Name:       QprocFindGlobalRoutine
-
*  Purpose:    Finds entry in bind for function
*
*  Arguments:  sz       - Null terminated string containing function name
*              pchProto - Buffer to place prototype for function
*
*  Returns:    Function pointer of routine to call
*
*  Method:     Lookup in a linked list
*
*****************************/

_public FARPROC PASCAL FAR QprocFindGlobalRoutine(sz, pchProto)
char *sz;
char *pchProto;
  {
  QGBIND qgbind;
  HLLN hlln = nilHLLN;
  FARPROC lpfn;

  while (hlln = WalkLL(llGBind, hlln))
    {
    qgbind = (QGBIND)QVLockHLLN(hlln);
    if (!WCmpiSz((QCH)sz, SzFunc(qgbind)))
      {
      if (qgbind->lpfn == NULL)
        qgbind->lpfn = FarprocDLLGetEntry((QCH)SzDLLName(qgbind), (QCH)SzFunc(qgbind));
      lpfn = qgbind->lpfn;
      SzCopy(pchProto, SzProto(qgbind));
      UnlockHLLN(hlln);
      return lpfn;
      }
    UnlockHLLN(hlln);
    }
  return NULL;
  }


/*******************
**
** Name:       FRegisterDLL()
**
** Purpose:    Makes WinHelp aware of DLLs and DLL entry points
**
** Arguments:  qchDLLName - name of the DLL.  An extension of
**                          .EXE or .DLL is assumed.
**             qchEntry    - exported entry to find in DLL
**             qchProto    - prototype for the function
**
** Returns:    TRUE iff it successfully registers the call
**
*******************/
_public BOOL FAR PASCAL FRegisterDLL(qchDLLName, qchFunc, qchProto)
QCH qchDLLName;
QCH qchFunc;
QCH qchProto;
  {
  WORD cbDLLName;
  WORD cbFunc;
  WORD cbProto;
  WORD cb;
  HLLN hlln = nilHLLN;
  BYTE rgbBuffer[MAX_BINDDATA+1];
  PGBIND pgbind = (PGBIND)rgbBuffer;
  QGBIND qgbind;

  if (llGBind == nilLL && ((llGBind = LLCreate()) == nilLL))
    return fFalse;

  /* Walk the existing list. If the function already exists on the list, then
   * simply avoid putting the definition on a second time.
   */
  while ((hlln = WalkLL(llGBind, hlln)) != hNil)
    {
    qgbind = (QGBIND)QVLockHLLN(hlln);
    if (!WCmpiSz(qchFunc, SzFunc(qgbind)))
      {
      UnlockHLLN(hlln);
      return fTrue;
      }
    UnlockHLLN(hlln);
    }

  cbDLLName = CbLenSz(qchDLLName);
  cbFunc    = CbLenSz(qchFunc);
  cbProto   = CbLenSz(qchProto);

  if (cbDLLName == 0 || cbFunc == 0)
    return fFalse;

  cb = sizeof(GBIND)+cbDLLName+cbFunc+cbProto;

  if (cb >= MAX_BINDDATA)
    return fFalse;

  pgbind->lpfn = NULL;
  pgbind->ichDLL = 0;
  pgbind->ichFunc = cbDLLName + 1;
  pgbind->ichProto = cbDLLName + cbFunc + 2;

  SzCopy(SzDLLName(pgbind), qchDLLName);
  SzCopy(SzFunc(pgbind), qchFunc);
  SzCopy(SzProto(pgbind), qchProto);

  if (!InsertLL(llGBind, (QV)pgbind, (LONG)cb))
    return fFalse;

  return fTrue;
  }

/*******************
**
** Name:       DiscardDLLList ()
**
** Purpose:    Free's the linked list of DLL routines
**
** Arguments:  None
**
** Returns:    Nothing
**
*******************/
_public
VOID FAR PASCAL DiscardDLLList () {
  DestroyLL(llGBind);
  llGBind = hNil;
  }

VOID PASCAL FAR DoNothing(VOID)
  {
  }

/***************************************************************************
 *
 -  Name:         FRaiseMacroFlag
 -
 *  Purpose:      Sets a semaphore for those macros that shouldn't
 *                be interrupted by others.
 *
 *  Arguments:    none
 *
 *  Returns:      fTrue if the semaphore wasn't previously set
 *
 *  Globals Used: fMacroFlag
 *
 *  +++
 *
 *  Notes:        This function itself is not re-entrant.
 *
 ***************************************************************************/

BOOL FAR PASCAL FRaiseMacroFlag( void )
  {
  if (fMacroFlag)
    return fFalse;
  else
    return fMacroFlag = fTrue;
  }

/***************************************************************************
 *
 -  Name:           ClearMacroFlag
 -
 *  Purpose:        Resets a semaphore used by macros that can't be
 *                  interrupted by other macros.
 *
 *  Arguments:      none
 *
 *  Returns:        nothing
 *
 *  Globals Used:   fMacroFlag
 *
 *  +++
 *
 *  Notes:          This code makes a critical section wrt FRaiseMacroFlag
 *
 ***************************************************************************/

void FAR PASCAL ClearMacroFlag( void )
  {
  fMacroFlag = fFalse;
  }

/***************************************************************************
 *
 -  Name:         FTestMacroFlag
 -
 *  Purpose:      Tests semaphore used by exclusive macros
 *
 *  Arguments:    none
 *
 *  Returns:      fTrue if semaphore is set, else fFalse
 *
 *  Globals Used: fMacroFlag
 *
 *  +++
 *
 *  Notes:        Another critical section
 *
 ***************************************************************************/

BOOL FAR PASCAL FTestMacroFlag( void )
  {
  return fMacroFlag != fFalse;
  }
