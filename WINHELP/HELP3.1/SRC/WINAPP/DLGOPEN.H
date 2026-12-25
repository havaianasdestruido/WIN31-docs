/* dlgopen.h
 */


/*
 * Note:  The dialog definition has been moved to winhelp.rc
 * since Win3 rcinclude doesn't seem to work properly.
 */

#define DLGOPEN_EDIT		101
#define DLGOPEN_FILE_LISTBOX	102
#define DLGOPEN_DIR_LISTBOX	103
#define DLGOPEN_PATH		104
#define DLGOPEN_TEXT		105


int FAR PASCAL	 DlgfnOpen();
extern int FAR PASCAL DlgOpenFile (HWND, int, char *, int, char *);
