/*----------------------------------------------------------------------------*\
|   wsshell.c - Copy pif files to the users HARD Disk                          |
|                                                                              |
|   History:                                                                   |
|	01/01/88 toddla     Created					       |
|                                                                              |
\*----------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------*\
|                                                                              |
|   i n c l u d e   f i l e s                                                  |
|                                                                              |
\*----------------------------------------------------------------------------*/
#include "winenv.h"
#include "sulib.h"
#include "ws.h"


BOOL PUBLIC wsBootShell()
{
#if 0
    BOOL EXPORT wsShellDlg( HWND, unsigned, WORD, LONG);
    return fDialog(DLG_SHELL,hwndWS,wsShellDlg);
#else

	PINF pinf;
	char szShell[MAXSTR];
	char szBoot[MAXSTR];
	char buf[MAXSTR];
   char szSect[MAX_SECT_NAME_LEN];
   char szOld[256+MAX_PROF_LINE_LEN];     // Max RHS + MAX profile len.

   /* Here is another hack. We have to assure that the Symbol (truetype) font
      is at the end of the fonts section is win.ini */

   wsLoadSz(IDS_FONTS,szSect,sizeof(szSect));
   wsLoadSz(IDS_SYMBOL_TTF,buf,sizeof(buf));

   if ( GetProfileString(szSect,buf,"",szOld,sizeof(szOld)) ) {
      WriteProfileString(szSect,buf,NULL);    // Delete the Symbol TTF entry.
      WriteProfileString(szSect,buf,szOld);   // Re-add it to the end of the section.
   }
   /* Restore or setup task manager */

   wsLoadSz(IDS_BOOT,szSect,sizeof(szSect));
   GetPrivateProfileString(szSect,"taskman.exe","t",szOld,sizeof(szOld),szSystemIni);
   if (!szOld[0])
       WritePrivateProfileString(szSect,"taskman.exe",NULL,szSystemIni);

   /* Take care of shell= line. */

   wsLoadSz(IDS_SHELL,szShell,sizeof(szShell));

   GetPrivateProfileString(szSect,szShell,"",szOld,sizeof(szOld),szSystemIni);

   wsLoadSz(IDS_SETUP, szBoot, sizeof(szBoot));
   if (! lstrcmpi(szOld,szBoot) ) {
	   pinf = infFindSection(NULL,szShell);
	   WinAssert(pinf);
	   wsLoadSz(IDS_BOOT, szBoot, sizeof(szBoot));

	   if (pinf) {
        	infParseField(pinf,1,buf,sizeof(buf));
        	WritePrivateProfileString(szBoot,szShell,FileName(buf),szSystemIni);
        	DPRINTF(("Shell:  %s!%s.%s = %s\n",szSystem,szBoot,szShell,FileName(buf)))
		   return TRUE;
	   }
      else
		   return FALSE;
   }
   else
      DPRINTF(("Shell:  %s!%s.%s = %s\n",szSystem,szBoot,szShell,FileName(szOld)))

   return TRUE;

#endif
}


#if 0

/*----------------------------------------------------------------------------*\
|   wsShellDlg( hDlg, uiMessage, wParam, lParam )                              |
|                                                                              |
|   Returns:                                                                   |
|       TRUE if message has been processed, else FALSE                         |
|                                                                              |
\*----------------------------------------------------------------------------*/
BOOL EXPORT wsShellDlg( hDlg, uiMessage, wParam, lParam )
HWND     hDlg;
unsigned uiMessage;
WORD     wParam;
long     lParam;
{
   PINF pinf;
   HWND hLB, hCB;
   int  i;
   char buf[MAXSTR];
   char szSystemIni[MAXSTR];
   char szShellIni[MAXSTR];
   char szBoot[MAXSTR];

   switch (uiMessage)
   {
      case WM_COMMAND:
	      switch (wParam)
	      {
            case ID_OK:
               // Set the boot shell.

               hLB = GetDlgItem(hDlg, ID_LB);
               i = (int)SendMessage(hLB, LB_GETCURSEL, 0, 0L);

               pinf = infFindSection(NULL, wsLoadSz(IDS_SHELL, NULL, 0));
               while (pinf && i > 0)
               {
                  pinf = infNextLine(pinf);
                  i--;
               }

               WinAssert(pinf);

               infParseField(pinf, 1, buf,sizeof(buf));

               wsLoadSz(IDS_BOOT,     szBoot,      sizeof(szBoot));
               wsLoadSz(IDS_SHELLINI, szShellIni,  sizeof(szShellIni));
               wsLoadSz(IDS_SYSTEMINI,szSystemIni, sizeof(szSystemIni));

               if (LOBYTE(GetVersion()) >= 3)
                  WritePrivateProfileString(szBoot, szShellIni,
                                            FileName(buf), szSystemIni);

               DPRINTF(("Shell: %s!%s.%s = %s\n", szSystemIni, szBoot,
                       szShellIni, FileName(buf)))

               EndDialog(hDlg, TRUE);
               break;

            case ID_LB:
               switch(HIWORD(lParam))
               {
                  case LBN_SELCHANGE:
                        break;

                  case LBN_DBLCLK:
                        PostMessage(hDlg, WM_COMMAND, ID_OK, 0L);
                        break;
               }
               break;

            case ID_CANCEL:
               EndDialog(hDlg, FALSE);
               break;

            default:
               return(FALSE);
	      }
	      return(TRUE);

      case WM_INITDIALOG:
         wsDlgInit(hDlg);

         // Fill list box with all posible shells.

         pinf = infFindSection(NULL, wsLoadSz(IDS_SHELL, NULL, 0));
	      hLB = GetDlgItem(hDlg, ID_LB);

	      /*
   	    * NOTE the listbox CAN'T have the sort style, the order
  	       * is assumed!!!
	       */
	      WinAssert(! (GetWindowLong(hLB, GWL_STYLE) & LBS_SORT));

         while (pinf)
	      {
            /*
	          * Get the "title" field from the file name.
	          * If not present use the file name (first field).
	          */
            if (! infParseField(pinf, 2, buf,sizeof(buf)) || ! *buf)
               infParseField(pinf, 1, buf,sizeof(buf));

            SendMessage(hLB, LB_ADDSTRING, 0, (LONG)(LPSTR)buf);
            pinf = infNextLine(pinf);
         }

         SendMessage(hLB, LB_SETCURSEL, 0, 0L);

         /*
          * If there is ONLY 1 shell set it up without showing the
          * dialog.
          */
         if (SendMessage(hLB, LB_GETCOUNT, 0, 0L) == 1)
         {
            SendMessage(hDlg, WM_COMMAND, ID_OK, 0L);
            return(FALSE);
         }
         else
            return(TRUE);
   }

   return(FALSE);
}

#endif

