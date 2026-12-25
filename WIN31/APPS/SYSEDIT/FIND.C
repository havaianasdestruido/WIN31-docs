#include "sysedit.h"
#include "..\common\lstrfns.h"

BOOL fCase=FALSE;
char szSearch[160]="";
BOOL fReverse = FALSE;

/* search forward or backward in the edit control text for the given pattern */
void FAR Search(
    char *szKey)
{
    HANDLE hText;
    char *pStart, *pMatch;
    int StartIndex, LineNum, EndIndex;
    int SelStart, SelEnd, i;
    DWORD dwSel;

    if (!*szKey)
        return;

    dwSel = SendMessage(hwndActiveEdit, EM_GETSEL, 0, 0L);
    SelStart = LOWORD(dwSel);
    SelEnd = HIWORD(dwSel);

    hText = (HANDLE)SendMessage(hwndActiveEdit, EM_GETHANDLE, 0, 0L);
    pStart = LocalLock(hText);

    if (fReverse)
    {
        /* Get current line number */
        LineNum = SendMessage(hwndActiveEdit, EM_LINEFROMCHAR, SelStart, 0);
        /* Get index to start of the line */
        StartIndex = SendMessage(hwndActiveEdit, EM_LINEINDEX, LineNum, 0);
        /* Set upper limit for search text */
        EndIndex = SelStart;
        pMatch = NULL;
        /* Search line by line, from LineNum to 0 */
        for (i = LineNum; i >= 0; i--)
        {
            if (fCase)
                pMatch = StrRStr(pStart+StartIndex, pStart+EndIndex, szKey);
            else
                pMatch = StrRStrI(pStart+StartIndex, pStart+EndIndex, szKey);
            if (pMatch)
                break;
            /* current StartIndex is the upper limit for the next search */
            EndIndex = StartIndex;
            /* Get start of the next line */
            if ((i-1) >= 0)
                StartIndex = SendMessage(hwndActiveEdit, EM_LINEINDEX, i-1, 0);
        }
    }
    else
    {
        if (fCase)
            pMatch = StrStr(pStart+SelEnd, szKey);
        else
            pMatch = StrStrI(pStart+SelEnd, szKey);
    }
    LocalUnlock(hText);

    if (pMatch == NULL)
    {
        MPError(hwndFrame,MB_OK|MB_ICONEXCLAMATION,IDS_CANTFIND,(LPSTR)szSearch);
        PostMessage(hwndFrame, WM_SETFOCUS, 0, 0);
    }
    else
    {
        SelStart = pMatch - pStart;
        SendMessage(hwndActiveEdit, EM_SETSEL, 0, MAKELONG(SelStart, SelStart+lstrlen(szKey)));
    }
}

/*
 *  FindDlgProc
 *
 *  Dialog procedure for Search/Find... command.  Prompts user for
 *  target string, case flag, and forward/backward buttons.
 */
BOOL FAR PASCAL FindDlgProc(
    HWND hwnd, 
    WORD msg, 
    WORD wParam, 
    LONG lParam)
{
    int i;

    switch (msg)
    {
        case WM_INITDIALOG:
            /* set up case flag */
            CheckDlgButton(hwnd,IDD_CASE, fCase);

            /* default is previous value */
            SetDlgItemText(hwnd,IDD_SEARCH,szSearch);

            /* allow search only if nonempty target */
            if (!lstrlen(szSearch))
            {
                EnableWindow(GetDlgItem(hwnd,IDOK),FALSE);
                EnableWindow(GetDlgItem(hwnd,IDD_PREV),FALSE);
            }
            break;

        case WM_COMMAND:
        {
            switch (wParam)
            {
                /* if the search target becomes non-empty, allow searching
                 */
                case IDD_SEARCH:
                    if (HIWORD(lParam)==EN_CHANGE)
                    {
                        if ((WORD)SendDlgItemMessage(hwnd,IDD_SEARCH,WM_GETTEXTLENGTH,0,0L))
                            i = TRUE;
                        else
                            i = FALSE;
                        EnableWindow(GetDlgItem(hwnd,IDOK),i);
                        EnableWindow(GetDlgItem(hwnd,IDD_PREV),i);
                    }
                    break;

                /* switch case flag on button click */
                case IDD_CASE:
                    CheckDlgButton(hwnd,IDD_CASE,!IsDlgButtonChecked(hwnd,IDD_CASE));
                    break;

                /* search backwards */
                case IDD_PREV:
                    fReverse= TRUE;
                    /* save case selection */
                    fCase = IsDlgButtonChecked(hwnd,IDD_CASE);

                    /* get search text */
                    GetDlgItemText(hwnd,IDD_SEARCH,szSearch,sizeof(szSearch));
                    Search(szSearch);
                    EndDialog(hwnd,0);
                    break;  
                
                case IDOK:
                    fReverse= FALSE;
                    /* save case selection */
                    fCase = IsDlgButtonChecked(hwnd,IDD_CASE);

                    /* get search text */
                    GetDlgItemText(hwnd,IDD_SEARCH,szSearch,sizeof(szSearch));
                    Search(szSearch);
                    EndDialog(hwnd,0);
                    break;  

                /* take dialog away */
                case IDCANCEL:
                    EndDialog(hwnd,0);
                    break;  

                default:
                    return FALSE;
            }
            break;
        }

        default:
            return FALSE;
    }
    return TRUE;
}

/*
 *  Sets up Find dialog to do all the work
 */
void FAR PASCAL Find(
    void)
{
    FARPROC lpfn;

    lpfn=MakeProcInstance(FindDlgProc,hInst);
    DialogBox(hInst,IDD_FIND,hwndFrame,lpfn);
    FreeProcInstance(lpfn);
}
    
