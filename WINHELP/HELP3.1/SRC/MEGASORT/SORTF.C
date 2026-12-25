/*****************************************************************************
*                                                                            *
*  SORTF.C                                                                   *
*                                                                            *
*  Copyright (C) Microsoft Corporation 1991.                                 *
*  All Rights reserved.                                                      *
*                                                                            *
******************************************************************************
*                                                                            *
*  Module Intent                                                             *
*                                                                            *
*  This is a test program for the sort package.  Sorts a file, and reports   *
*  the error.                                                                *
*                                                                            *
******************************************************************************
*                                                                            *
*  Testing Notes                                                             *
*                                                                            *
*  Right now, it just displays the rc code.  Look in inc\rc.h to find out    *
*  what it is.                                                               *
*                                                                            *
******************************************************************************
*                                                                            *
*  Current Owner:  Larrypo                                                   *
*                                                                            *
*****************************************************************************/

#define H_RC
#define H_SORT
#define H_FM

#include <help.h>
_subsystem( sort );

/*****************************************************************************
*                                                                            *
*                               Prototypes                                   *
*                                                                            *
*****************************************************************************/

VOID CDECL main ( int cArg, char ** rgszArg )
  {
  RC rc;
  FM fmIn, fmOut;

  if ( cArg != 3 )
    {
    printf( "Usage:  sortf [input] [output].\n" );
    exit( 1 );
    }

  fmIn = FmNewSzDir( rgszArg[1], dirCurrent );
  fmOut = FmNewSzDir( rgszArg[2], dirCurrent );
  rc = RcSortFm( fmIn, fmOut, KT_SZI );
  if ( rc != rcSuccess )
    {
    printf( "Sort failed!  rc = %d.\n", rc );
    exit( 1 );
    }
  }
