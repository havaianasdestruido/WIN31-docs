/*****************************************************************************
*
*  BINDDRV.C
*
*  Copyright (C) Microsoft Corporation 1990.
*  All Rights reserved.
*
******************************************************************************
*
*  Module Intent: A DOS driver for testing the Macro binding logic
*
******************************************************************************
*
*  Testing Notes:  The driver first prompts for a comment and then for the
*                  actual macro to be executed.  The comment is sent to
*                  standard out so that the output can be "commented."  See
*                  binding.in for an example input file and binding.bl for
*                  a baseline for binding.in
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
*  07/16/90  RobertBu  Modified and added routines to drive new BINDING logic
*  07/19/90  RobertBu  Modified the calls to RegisterDLLs so that it went
*            through Execute() rather than executing FRegisterDLL() directly
*  10/15/90  LeoN      hwndTopic => hwndTopicCur
*  10/29/90  RobertBu  removed hwndTopicCur
*  02/04/91  Maha      chnaged ints to INT
*
*****************************************************************************/

#define H_STR
#define H_NAV
#include <help.h>
#include <stdlib.h>
#include <ctype.h>
#include "routines.h"
#include "binddrv.h"


/*******************************
*
* The following is code and a table for the Error() routine.
*
*******************************/

static char *rgszErrors[] =
  {
  "",
  "Routine not found.",
  "')' expected.",
  "',' expected.",
  "Parameter type wrong.",
  "Missing end quote.",
  "Bad routine name.",
  "Binding too long.",
  "Bad prototype for routine",
  "Missing right paren",
  "Missing colon",
  "Illegal return type",
  "Mismatch return type",
  "Undefined variable",
  "Syntax error"
  };



/***************************************************************************

 -  Name        Error
 -
 *  Purpose     This function emulates the function in MISCLYR.C that
 *              outputs errors.

 *  Arguments   nError  - error to report
 *              wAction - ignored.

 *  Returns     nothing

 ***************************************************************************/

VOID FAR PASCAL Error(nError, wAction)
INT  nError;
WORD wAction;
  {
  Unreferenced(wAction);

  if (nError > wERRS_MAX_ERROR)
    {
    printf("Bad error\n");
    return;
    }
  printf("%s\n", rgszErrors[nError]);
  }


/***************************************************************************

 -  Name        FarprocDLLGetEntry
 -
 *  Purpose     This function emulates the function in DLL.C that returns
 *              a proc address given a DLL and a function name.

 *  Arguments   qchDLLName - ignored
 *              qchEntry   - function to find

 *  Returns     the address for the function, or NULL if the function is
 *              not found.

 ***************************************************************************/

FARPROC FAR PASCAL FarprocDLLGetEntry(qchDLLName, qchEntry)
QCH qchDLLName;
QCH qchEntry;
  {
Unreferenced(qchDLLName);

  if      (!WCmpSz(qchEntry, "proc1"))
    return proc1;
  else if (!WCmpSz(qchEntry, "proc2"))
    return proc2;
  else if (!WCmpSz(qchEntry, "proc3"))
    return proc3;
  else if (!WCmpSz(qchEntry, "proc4"))
    return proc4;
  else if (!WCmpSz(qchEntry, "proc5"))
    return proc5;
  else if (!WCmpSz(qchEntry, "proc6"))
    return proc6;
  else if (!WCmpSz(qchEntry, "proc7"))
    return proc7;
  else if (!WCmpSz(qchEntry, "proc8"))
    return proc8;
  else if (!WCmpSz(qchEntry, "proc9"))
    return proc9;
  else if (!WCmpSz(qchEntry, "proc10a"))
    return proc10;
  else if (!WCmpSz(qchEntry, "proc10b"))
    return proc10;
  else if (!WCmpSz(qchEntry, "proc10c"))
    return proc10;
  else if (!WCmpSz(qchEntry, "proc10d"))
    return proc10;
  else if (!WCmpSz(qchEntry, "proc11"))
    return (FARPROC)proc11;
  else if (!WCmpSz(qchEntry, "proc12"))
    return proc12;
  else
    return NULL;
  }


/*##########################################################################*/
/*##########################################################################*/
/*##########################################################################*/

/*******************
**
**  DOS routines exported in ROUTINE.H for binding.  If more routines
**  are added, then entries need to be made in BINDDRV.H and exported
**  in ROUTINES.C.
**
*******************/

VOID PASCAL FAR proc1(a, b, c, d)
INT a, b, c, d;
  {
  printf("proc1 %d, %d, %d, %d\n", a, b, c, d);
  }

VOID PASCAL FAR proc2(a, b, c, d)
INT a, b;
long c, d;
  {
  printf("proc2 %d, %d, %ld, %ld\n", a, b, c, d);
  }

VOID PASCAL FAR proc3(a, b, c)
INT a;
long b;
char *c;
  {
  printf("proc3 %d, %ld, %s\n", a, b, c);
  }

VOID PASCAL FAR proc4(void)
  {
  printf("I am proc4!\n");
  }

VOID PASCAL FAR proc5(a, b, c)
char *a;
char *b;
char *c;
  {
  printf("proc5 %s, %s, %s\n", a, b, c);
  }

VOID PASCAL FAR proc6(a, b)
ULONG a;
char *b;
  {
  printf("proc6 %ld, %s\n", a, b);
  }

VOID PASCAL FAR proc7(a)
ULONG a;
  {
  printf("proc7 %ld\n", a);
  }

VOID PASCAL FAR proc8(a, b)
char *a;
ULONG b;
  {
  printf("proc8 %s, %ld\n", a, b);
  }

VOID PASCAL FAR proc9(a, b, c)
ULONG a;
ULONG b;
long c;
  {
  printf("proc9 %ld, %ld, %ld\n", a, b, c);
  }

VOID PASCAL FAR proc10(a, b, c, d)
ULONG a, b, c, d;
  {
  printf("proc10 %ld, %ld, %ld, %ld\n", a, b, c, d);
  }

ULONG PASCAL FAR proc11(void)
  {
  return 1234L;
  }

INT PASCAL FAR proc12(void)
  {
  return 4321;
  }


/*##########################################################################*/
/*##########################################################################*/
/*##########################################################################*/

/*******************
**
**  Main routine for driving when TEST mode.
**
*******************/


void cdecl main(void);

void cdecl main(void)
  {
  char rgchBuffer[500];
  BOOL f;

  f = Execute("RegisterDLL(` ', `proc6',  `Us')")
  +   Execute("RegisterDLL(` ', `proc7',  `U')")
  +   Execute("RegisterDLL(` ', `proc8',  `sU')")
  +   Execute("RegisterDLL(` ', `proc9',  `UUI')")
  +   Execute("RegisterDLL(` ', `proc10a', `UUUU')")
  +   Execute("RegisterDLL(` ', `proc10b', `UUUU')")
  +   Execute("RegisterDLL(` ', `proc10c', `UUUU')")
  +   Execute("RegisterDLL(` ', `proc10d', `UUUU')")
  +   Execute("RegisterDLL(` ', `proc11', `U=')")
  +   Execute("RegisterDLL(` ', `proc12', `i=')");

  if (f)
    printf("Failure in registering a DLL proc");

  for (;;)
    {
    printf("^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^\n");
    gets(rgchBuffer);                   /* Get comment for text             */
    printf("Comment: %s\n", rgchBuffer);
    gets(rgchBuffer);                   /* Get macro to execute             */
    printf("Command: %s\n", rgchBuffer);
    if (!WCmpiSz(rgchBuffer, "quit"))
      exit(0);
    Execute(rgchBuffer);
    printf("vvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvv\n");
    }
  }
