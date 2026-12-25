/*****************************************************************************
*                                                                            *
*  ASSERTF.C                                                                 *
*                                                                            *
*  Copyright (C) Microsoft Corporation 1988.                                 *
*  All Rights reserved.                                                      *
*                                                                            *
******************************************************************************
*                                                                            *
*  Program Description: Routine to print message and exit                    *
*                                                                            *
******************************************************************************
*                                                                            *
*  Revision History:                                                         *
*                                                                            *
*  07/24/90  JohnSc    My first revision history comment!  Oh boy!
*                      Write to stdout rather than stderr so testers can
*                      save messages in a file more easily.
*                                                                            *
******************************************************************************
*                                                                            *
*  Known Bugs: None                                                          *
*                                                                            *
*                                                                            *
*                                                                            *
*****************************************************************************/

#define H_ASSERT
#include  <help.h>

#include <string.h>
#include <io.h>
#include <stdlib.h>

#ifdef DEBUG

/*------------------------------------------------------------------------
|   Name:   FatalPchW                                                    |
|   Purpose:Prints error and quits.                                      |
|   Usage:  Called primarily due to a general assertion failure.         |
|   Returns:DOES NOT RETURN 
------------------------------------------------------------------------*/
void far PASCAL FatalPchW (pchzfile, wLine)
    PSTR        pchzfile;
    int         wLine;
    {
    char rgchNum[6];

    write( fileno( stdout ), "Assert failed:  File ", 21 );
    write( fileno( stdout ), pchzfile, strlen( pchzfile ));
    write( fileno( stdout ), ", line ", 7 );

    rgchNum[0] = (char)(wLine/1000) + (char)'0';
    wLine = wLine%1000;
    rgchNum[1] = (char)(wLine/100)  + (char)'0';
    wLine = wLine%100;
    rgchNum[2] = (char)(wLine/10)   + (char)'0';
    wLine = wLine%10;
    rgchNum[3] = (char)(wLine)      + (char)'0';
    rgchNum[4] = '.';
    rgchNum[5] = '\n';

    write( fileno( stdout ), rgchNum, 6 );

    exit( 1 );
    }
#endif
