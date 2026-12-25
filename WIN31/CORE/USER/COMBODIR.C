/****************************************************************************/
/*									    */
/*  COMBODIR.C -    						            */
/*									    */
/*	Directory Combo Box Routines					    */
/*									    */
/****************************************************************************/

#define CTLMGR
#define LSTRING
#include "user.h"
#include "lb.h"


#define CCHDIR	     45
#define ICHATTR      21
#define ICHFILENAME  30
#define BITATTREXC   0x8000
#define BITATTRDRIVE 0x4000
#define BITATTRPOST  0x2000
#define BITATTRDIR   0x0010

/*
 * These procs are defined in lboxctl3.c, which is in the same segment as this
 * code.
 */
int NEAR PASCAL DlgDirListHelper(HWND, LPSTR, int, int, WORD, BOOL);

int FAR PASCAL CBDir(pcbox, attrib, lhszFileSpec)
register PCBOX pcbox;
WORD           attrib;
LPSTR          lhszFileSpec;
/*
 * effects: Supports the CB_DIR message which adds a list of files from the
 * current directory to the combo box.
 */
{
  PLBIV plb;
  int   errorValue;

  plb = (PLBIV)GetWindowWord(pcbox->listboxHwnd, 0);

  errorValue = LbDir(plb, attrib, lhszFileSpec);

  switch (errorValue)
    {
       case LB_ERR:
         return(CB_ERR);
         break;

       case LB_ERRSPACE:
         return(CB_ERRSPACE);
         break;

       default:
         return(errorValue);
         break;
    }
}

/*
 * effects: Retrieves the current selection from the listbox of a combobox.
 * It assumes that the combo box was filled by the DlgDirListComboBox function
 * and that the selection is a drive letter, a file, or a directory name.
 */
BOOL API IDlgDirSelectComboBox(hwndDlg, lpchIn, idComboBox)
HWND  hwndDlg;
LPSTR lpchIn;
int   idComboBox;
{
    int FAR DlgDirSelectHelper(HWND hwndDlg, LPSTR lpszPathSpec, HWND hwndListBox);

    HWND           hwndComboBox;
    PCBOX          pcbox;

    hwndComboBox = GetDlgItem(hwndDlg, idComboBox);
    pcbox = (PCBOX) GetWindowWord(hwndComboBox,0);
    if (!pcbox)
        return(0);


    return(DlgDirSelectHelper(hwndComboBox, lpchIn, pcbox->listboxHwnd));
}

BOOL WINAPI IDlgDirSelectComboBoxEx(HWND hwndDlg, LPSTR lpszPath, int cch, int idComboBox)
{
    BOOL    fDir;
    char    ach[128];

    fDir = DlgDirSelectComboBox(hwndDlg, ach, idComboBox);

    if (cch > 128)
        cch = 128;

    if (cch)
    {
        ach[cch-1] = 0;
        LCopyStruct(ach, lpszPath, cch);
    }

    return(fDir);
}

int API IDlgDirListComboBox(hwndDlg, lpchIn, idComboBox, idStaticPath, attrib)
register HWND hwndDlg;
LPSTR	       lpchIn;
int	      idComboBox;
int	      idStaticPath;
WORD	      attrib;
{

 return(DlgDirListHelper(hwndDlg, lpchIn, idComboBox, idStaticPath, attrib, FALSE));

}
