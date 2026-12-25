/*****************************************************************************
*
*  CHKMACRO.C
*
*  Copyright (C) Microsoft Corporation 1990.
*  All Rights reserved.
*
******************************************************************************
*
*  Module Intent: Does a pseudo execution of macros to check for errors.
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
*  Released by Development:
*
*****************************************************************************/

#define H_NAV
#include <help.h>
#include "routines.h"

PRIVATE WORD wRetGlobal;                 /* Global used for "nested" Executes*/
PRIVATE WORD cNest;                      /* Global for number of nests */

/*****************************************************************************
*
*  Revision History:  Created 07/19/90 by Robert Bunney
*    08/21/90 - RobertBu Added CreateButton() to check button macro at
*                        compile time.
*    10/15/90 - LeoN     hwndTopic => hwndTopicCur
*    10/29/90 - RobertBu Removed hwndTopicCur
*    11/04/90 - RobertBu Added InsItem() and AppItem() to test nested
*               macros.
*    11/06/90 - RobertBu Added ChgItem() and AddAcc() to test nested
*               macros.
*    12/19/90 - RobertBu Added IfThenTst() and IfThenElseTst()
*    01/21/90 - RobertBu Added ChangeButton() for nested macro checking
*    02/04/91 - Maha      chnaged ints to INT
*    02/08/91 - RobertBu Killed all the Unreferenced() macros.
*    03/29/91 - RobertBu Added EInsItem() for nested macro checking
*    07/03/91 - LarryPo  Added WerrsCheckSz().
*
*****************************************************************************/

/***************************************************************************
 *
 -  Name        WerrsCheckSz
 -
 *  Purpose     Used to recursively check a macro for an error.  Uses
 *              wRetGlobal and cNest to check for errors in nested
 *              macros.
 *
 *  Arguments   qch - macro to check
 *
 *  Returns     Error string value.  wERRS_NONE will be returned if the
 *              macro is okay.
 *
 ***************************************************************************/

WORD WerrsCheckSz( QCH qch )
  {
  register WORD wErrs;

  if ( cNest > 3 )
    return wERRS_TOODEEP;

  ++cNest;
  wErrs = Execute( qch );
  --cNest;

  if ( wRetGlobal != wERRS_NONE )
    return wRetGlobal;
  
  return wErrs;
  }

/***************************************************************************
 *
 -  Name        WCheckMacro
 -
 *  Purpose     Checks a macro for an error.
 *
 *  Arguments   qch - macro to check
 *
 *  Returns     Error string value.  wERRS_NONE will be returned if the
 *              macro is okay.
 *
 ***************************************************************************/

WORD FAR PASCAL WCheckMacro(qch)
QCH qch;
  {

  wRetGlobal = wERRS_NONE;
  cNest = 0;

  return WerrsCheckSz(qch);
  }

#ifndef BINDDRV
/***************************************************************************
 *
 -  Name        FarprocDLLGetEntry
 -
 *  Purpose     This function emulates the function in DLL.C that returns
 *              a proc address given a DLL and a function name.
 *
 *  Arguments   qchDLLName - ignored
 *              qchEntry   - ignored
 *
 *  Returns     the address for DoNothing
 *
 ***************************************************************************/

FARPROC FAR PASCAL FarprocDLLGetEntry(qchDLLName, qchEntry)
QCH qchDLLName;
QCH qchEntry;
  {
  return DoNothing;
  }
#endif

/***************************************************************************
 *
 -  Name        CreateButton
 -
 *  Purpose     Calls Execute() with macro binding to check "nested macro"
 *
 *  Arguments   qchName  - ignored
 *              qchMacro - Executed
 *
 *  Returns     Nothing
 *
 ***************************************************************************/

VOID FAR PASCAL CreateButton(qchId, qchName, qchMacro)
QCH qchId;
QCH qchName;
QCH qchMacro;
  {
  wRetGlobal = WerrsCheckSz(qchMacro);
  }


/***************************************************************************
 *
 -  Name        EInsItem
 -
 *  Purpose     Calls Execute() with macro binding to check "nested macro"
 *
 *  Returns     Nothing
 *
 ***************************************************************************/

VOID FAR PASCAL EInsItem( qszOwnerId, qszId, qszText, qszBinding, wPos, wFlags)
SZ qszOwnerId;
SZ qszId;
SZ qszText;
SZ qszBinding;
WORD wPos;
WORD wFlags;
  {
  wRetGlobal = WerrsCheckSz(qszBinding);
  }

/***************************************************************************
 *
 -  Name        InsItem
 -
 *  Purpose     Calls Execute() with macro binding to check "nested macro"
 *
 *  Returns     Nothing
 *
 ***************************************************************************/

VOID FAR PASCAL InsItem( qszOwnerId, qszId, qszText, qszBinding, wPos)
SZ qszOwnerId;
SZ qszId;
SZ qszText;
SZ qszBinding;
WORD wPos;
  {
  wRetGlobal = WerrsCheckSz(qszBinding);
  }



/***************************************************************************
 *
 -  Name        AppItem
 -
 *  Purpose     Calls Execute() with macro binding to check "nested macro"
 *
 *  Returns     Nothing
 *
 ***************************************************************************/

VOID FAR PASCAL AppItem( qszOwnerId, qszId, qszText, qszBinding )
SZ qszOwnerId;
SZ qszId;
SZ qszText;
SZ qszBinding;
  {
  wRetGlobal = WerrsCheckSz(qszBinding);
  }


/***************************************************************************
 *
 -  Name        AddAcc
 -
 *  Purpose     Calls Execute() with macro binding to check "nested macro"
 *
 *  Returns     Nothing
 *
 ***************************************************************************/

VOID FAR PASCAL AddAcc( wKey, wShift, qszBinding )
WORD wKey;
WORD wShift;
SZ qszBinding;
  {
  wRetGlobal = WerrsCheckSz(qszBinding);
  }



/***************************************************************************
 *
 -  Name        AddAcc
 -
 *  Purpose     Calls Execute() with macro binding to check "nested macro"
 *
 *  Returns     Nothing
 *
 ***************************************************************************/

VOID FAR PASCAL ChgItem( qszId, qszBinding )
SZ qszId;
SZ qszBinding;
  {
  wRetGlobal = WerrsCheckSz(qszBinding);
  }



/***************************************************************************
 *
 -  Name        IfThenTst
 -
 *  Purpose     Calls Execute() with macro binding to check "nested macro"
 *
 *  Returns     Nothing
 *
 ***************************************************************************/

VOID FAR PASCAL IfThenTst( f, qszBinding )
INT f;
SZ qszBinding;
  {
  wRetGlobal = WerrsCheckSz(qszBinding);
  }

/***************************************************************************
 *
 -  Name        IfThenElseTst
 -
 *  Purpose     Calls Execute() with macro binding to check "nested macro"
 *
 *  Returns     Nothing
 *
 ***************************************************************************/

VOID FAR PASCAL IfThenElseTst( f, qszBinding1, qszBinding2)
INT f;
SZ qszBinding1;
SZ qszBinding2;
  {
  wRetGlobal = WerrsCheckSz(qszBinding1);
  if (wRetGlobal == 0)
    wRetGlobal = WerrsCheckSz(qszBinding2);
  }

/***************************************************************************
 *
 -  Name        ChangeButtonIfThenElseTst
 -
 *  Purpose     Calls Execute() with macro binding to check "nested macro"
 *
 *  Returns     Nothing
 *
 ***************************************************************************/

VOID FAR PASCAL ChangeButton(szButton, szNewBinding)
SZ szButton;
SZ szNewBinding;
  {
  wRetGlobal = WerrsCheckSz(szNewBinding);
  }
