/* dlgopen.h
 */

#define DLGOPEN_EDIT		101
#define DLGOPEN_FILE_LISTBOX	102
#define DLGOPEN_DIR_LISTBOX	103
#define DLGOPEN_PATH		104
#define DLGOPEN_TEXT		105

#ifdef RC_INVOKED

#include "dlgopen.dlg"

#else

int FAR PASCAL	 DlgfnOpen();
int FAR PASCAL DlgOpenFile (
	HWND		hwndParent,
	char		*szTitle,
	DWORD		flags,
	char		*szExtIn,
	int		cbFileNameMaxIn,
	char		*szFileNameIn
);

/*
 *  flags:
 *     The LOWORD is the standard FileOpen() flags
 *     the HIWORD can be any of the following
 */

#define OF_MUSTEXIST	0x00010000   /* file must exist if the user hits Ok */
#define OF_NOSHOWSPEC	0x00020000   /* DO NOT Show the search spec in the edit box */
#define OF_SHOWSPEC	0x00000000   /* Show the search spec in the edit box */
#define OF_SAVE 	0x00040000   /* Ok button will say "Save" */
#define OF_OPEN 	0x00080000   /* Ok button will say "Open" */
#endif
