/*****************************************************************************
*                                                                            *
*  WINEXEC.C                                                                 *
*                                                                            *
*  Copyright (C) Microsoft Corporation 1990.                                 *
*  All Rights reserved.                                                      *
*                                                                            *
******************************************************************************
*                                                                            *
*  Module Intent                                                             *
*                                                                            *
*  If executed from DOS, this module will execute Windows first, then WinHelp*
*                                                                            *
******************************************************************************
*                                                                            *
*  Testing Notes                                                             *
*                                                                            *
*                                                                            *
******************************************************************************
*                                                                            *
*  Current Owner:  RobertBu                                                  *
*                                                                            *
******************************************************************************
*                                                                            *
*  Released by Development:                                                  *
*                                                                            *
*****************************************************************************/

/*****************************************************************************
*
*  Revision History:  Created by ToddLa
*
*  07/09/90  RobertBu  Added call to FShell
*
*****************************************************************************/

extern DosExec(char*,char*);
extern CmdLine(char *);
extern FShell();

char* aszExe[] =
{
    "win.com",
    "Win86.exe",
    "win286.exe",
    "Win386.exe",
    0
} ;

main(int argc, char**argv)
{
    char szCmd[128];
    char szExe[128];
    char **ppch;

    /*
     *  Build a new command line that contains the name of our program followed
     *  by the original parameters.
     *
     */
    if (FShell())                       /* We do not run in a Window's shell*/
      {
      printf("This program cannot be executed in a Window's shell.\n");
      return 1;
      }

    strcpy(szCmd,argv[0]);
    strcat(szCmd," ");
    CmdLine(szCmd + strlen(szCmd));

    /*
     *  Locate a version of windows to run
     */
    for (ppch = aszExe; *ppch; ppch++)
    {
        _searchenv(*ppch,"PATH",szExe);

        if (*szExe)
        {
            DosExec(szExe,szCmd);
        }
    }
    /*
     *  No windows found, barf all over the place
     */
    printf("This program requires Windows.\n");
}
