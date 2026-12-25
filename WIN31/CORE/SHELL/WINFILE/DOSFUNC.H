/* docfunc.h
 *
 *  declares dos functions used by file manager
 */

WORD  FAR PASCAL DosFindFirst(LPDOSDTA, LPSTR, WORD);
WORD  FAR PASCAL DosFindNext(LPDOSDTA);
BOOL  FAR PASCAL DosDelete(LPSTR);
WORD  FAR PASCAL GetFileAttributes(LPSTR);
WORD  FAR PASCAL SetFileAttributes(LPSTR, WORD);
DWORD FAR PASCAL GetFreeDiskSpace(WORD);
DWORD FAR PASCAL GetTotalDiskSpace(WORD);
int   FAR PASCAL GetVolumeLabel(int, LPSTR, BOOL);
int   FAR PASCAL SetVolumeLabel(int, BOOL, LPSTR);
