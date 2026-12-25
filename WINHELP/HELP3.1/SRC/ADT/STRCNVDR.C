/*****************************************************************************
*                                                                            *
*  STRCNVDR.C                                                                *
*                                                                            *
*  Copyright (C) Microsoft Corporation 1990.                                 *
*  All Rights reserved.                                                      *
*                                                                            *
******************************************************************************
*                                                                            *
*  Module Intent: Provides a simple driver for testing STRCNV.C              *
*                                                                            *
******************************************************************************
*                                                                            *
*  Testing Notes: Can be built into a DOS module and verified with STRCNV.IN *
*                 and STRCNV.BL.                                             *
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

#define H_STR
#include <help.h>

#include <stdio.h>

/*****************************************************************************
*                                                                            *
*                               Prototypes                                   *
*                                                                            *
*****************************************************************************/

void cdecl main(void);

/***************************************************************************
 *
 -  Name:    Main
 -
 *  Purpose: Driver for STRCNV routines
 *
 ***************************************************************************/

void cdecl main(void)
  {
  ULONG ul;
  LONG l;
  UINT ui;
  INT i;

  char rgchBuffer[100];

  for (;;)
    {
    gets(rgchBuffer);                   /* Get and "reflect" comment        */
    printf("Comment: %s\n", rgchBuffer);

    gets(rgchBuffer);                   /* Get and "reflect" number         */
    printf("String to convert %s\n", rgchBuffer);
    if (rgchBuffer[0] == 'q')
      break;

    ul = ULFromQch(rgchBuffer);         /* Transform to all types           */
    l  = LFromQch(rgchBuffer);
    ui = UIFromQch(rgchBuffer);
    i  = IFromQch(rgchBuffer);

    printf("%ld : %lu : %d : %u\n", l, ul, i, ui);
    }
    printf("done\n");
  }
