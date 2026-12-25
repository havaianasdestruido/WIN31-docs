/*****************************************************************************
*                                                                            *
*  FSDLL.C                                                                   *
*                                                                            *
*  Copyright (C) Microsoft Corporation 1990.                                 *
*  All Rights reserved.                                                      *
*                                                                            *
******************************************************************************
*                                                                            *
*  Module Intent:  DLL entry point for FSDLL                                 *
*                                                                            *
******************************************************************************
*                                                                            *
*  Testing Notes                                                             *
*                                                                            *
******************************************************************************
*                                                                            *
*  Current Owner: Robert Bunney                                              *
*                                                                            *
******************************************************************************
*                                                                            *
*  Released by Development:     (date)                                       *
*                                                                            *
*****************************************************************************/

#define NOCOMM
#include <windows.h>
#define Unreferenced(x) x

/*******************
*
- Name:       LibMain
-
* Purpose:    Initialization point for the DLL
*
* Arguments:  hModule        - Module handle for the library.
*             cbHeap         - Size of the local heap.
*             qchCmdLine     - Pointer to the command line (not used ??)
*
* Returns:    TRUE if initialization went okay.
*             to the routine.
*
*******************/

BOOL NEAR PASCAL LibMain (HANDLE, INT, LPSTR);

BOOL NEAR PASCAL LibMain (hModule,cbHeap,qchCmdLine)
HANDLE hModule;
INT    cbHeap;
LPSTR  qchCmdLine;
  {
  Unreferenced(hModule);
  Unreferenced(cbHeap);
  Unreferenced(qchCmdLine);

  return TRUE;
  }
