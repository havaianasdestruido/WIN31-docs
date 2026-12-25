/*
 *  dragdrop.c -
 *
 *  Code for Drag/Drop API's.
 *
 *  This code assumes something else does all the dragging work; it just
 *  takes a list of files after all the extra stuff.
 *
 *  The File Manager is responsible for doing the drag loop, determining
 *  what files will be dropped, formatting the file list, and posting
 *  the WM_DROPFILES message.
 *
 *  The list of files is a sequence of zero terminated filenames, fully
 *  qualified, ended by an empty name (double NUL).  The memory is allocated
 *  DDESHARE.
 */

#include <windows.h>
#include "shell.h"

BOOL FAR PASCAL DragQueryPoint(HDROP hDrop, LPPOINT lppt)
{
    LPDROPFILESTRUCT lpdfs;
    BOOL fNC;

    lpdfs = (LPDROPFILESTRUCT)GlobalLock((HGLOBAL)hDrop);

    *lppt = lpdfs->pt;
    fNC = lpdfs->fNC;
    GlobalUnlock((HGLOBAL)hDrop);
    return !fNC;
}

void FAR PASCAL DragAcceptFiles(HWND hwnd, BOOL fAccept)
{
    long exstyle;

    exstyle = GetWindowLong(hwnd,GWL_EXSTYLE);
    if (fAccept)
	exstyle |= WS_EX_ACCEPTFILES;
    else
	exstyle &= (~WS_EX_ACCEPTFILES);
    SetWindowLong(hwnd,GWL_EXSTYLE,exstyle);
}

WORD FAR PASCAL DragQueryFile(
    HDROP hDrop,
    WORD iFile,
    LPSTR lpFile,
    WORD cb)
{
    LPSTR lpList;
    register int i;
    LPDROPFILESTRUCT lpdfs;

    lpdfs = (LPDROPFILESTRUCT)GlobalLock((HGLOBAL)hDrop);
    lpList = (LPSTR)lpdfs + lpdfs->pFiles;

    /* find either the number of files or the start of the file
     * we're looking for
     */
    for (i = 0; ((int)iFile == -1 || i != (int)iFile) && *lpList; i++)
      {
	while (*lpList++)
	    ;
      }
    if (iFile == -1)
	goto Exit;

    iFile = i = lstrlen(lpList);

    if (!i || !cb || !lpFile)
	goto Exit;

    cb--;
    if (cb < i)
	i = cb;

    StrCpyN(lpFile, lpList, i);

    i = iFile;

Exit:
    GlobalUnlock((HGLOBAL)hDrop);

    return i;
}

void FAR PASCAL DragFinish(HDROP hDrop)
{
    GlobalFree((HGLOBAL)hDrop);
}
