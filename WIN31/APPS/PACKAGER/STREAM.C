/* stream.c - OLE stream I/O routines.
 *
 * Created by Microsoft Corporation.
 */
 /* 
     WARNING!!
     The Mail Group is currently writing code that depends on the
     structures and constants used by the Packager. Please refrain
     from making unecessary changes to the structure of Package Objects,
     and coordinate any changes with the Mail Group. A future release
     of the Packager will incorporate the OLE "object handler" code being
     written by the Mail Group.
  */
#include <windows.h>
#include <ole.h>
#define  STREAM
#include "packager.h"
#include "picture.h"

/* Internal variables */
DWORD       vcbObject;
LPSTR FAR   *vlplpstr;
STREAMOP    vsop;

/* lread() - _lread that will handle > 64k reads.
 *
 * Note:    This function must be declared PASCAL so that it won't
 *          conflict with the _lread() function.
 */
DWORD FAR PASCAL lread(int hFile, void FAR *pBuffer, DWORD dwBytes) {
BYTE    huge *hpBuffer = pBuffer;
DWORD   dwByteCount = dwBytes;

    while (dwByteCount > MAXREAD) {
	if (_lread(hFile, hpBuffer, (WORD)MAXREAD) != MAXREAD)
            return 0;

        dwByteCount -= MAXREAD;
        hpBuffer += MAXREAD;
    }
    if ((DWORD)_lread(hFile, hpBuffer, (WORD)dwByteCount) != dwByteCount)
        return 0;

    return dwBytes;
}

/* lwrite() - _lwrite that will handle > 64k writes.
 *
 * Note:    This function must be declared PASCAL so that it won't
 *          conflict with the _lread() function.
 */
DWORD FAR PASCAL lwrite(int hFile, void FAR *pBuffer, DWORD dwBytes) {
DWORD   dwByteCount    = dwBytes;
BYTE    huge *hpBuffer = pBuffer;

    while (dwByteCount > MAXREAD) {
	if (_lwrite(hFile, (LPSTR)hpBuffer, (WORD)MAXREAD) != MAXREAD)
            return 0;
        dwByteCount -= MAXREAD;
        hpBuffer += MAXREAD;
    }

    if (_lwrite(hFile, (LPSTR)hpBuffer, (WORD)dwByteCount) != (WORD)dwByteCount)
        return 0;

    return dwBytes;
}

/* SetFile() - Set the file to be written.
 */
void SetFile(STREAMOP sop, int fh, LPSTR FAR *lplpstr) {
    switch (vsop = sop) {
        case SOP_FILE:
            lpStream->fh = fh;
            break;

        case SOP_MEMORY:
            vcbObject = 0L;
            vlplpstr = lplpstr;
            break;
    }
}

/* ReadStream() - Read bytes from memory, from a file, or just count them.
 */
DWORD FAR PASCAL ReadStream(LPAPPSTREAM lpStream, LPSTR lpstr, DWORD cb) {
    switch (vsop) {
        case SOP_FILE:
            if (cb < 0x00010000)
                return _lread(lpStream->fh, lpstr, (WORD) cb);

            return lread(lpStream->fh, lpstr, cb);
            break;

        case SOP_MEMORY:
            vcbObject += cb;
            if (vlplpstr)
                MemRead(vlplpstr, lpstr, cb);
            break;
    }
    return cb;
}

/* PosStream() - Reset the position of the file pointer.
 *
 * Note:  This is never used; luckily, or it would mess up the count.
 */
DWORD FAR PASCAL PosStream(LPAPPSTREAM lpStream, LONG pos, int iorigin) {
    return  _llseek(lpStream->fh, pos, iorigin);
}

/* WriteStream() - Write bytes to memory, to a file, or just count them.
 */
DWORD FAR PASCAL WriteStream(LPAPPSTREAM lpStream, LPSTR lpstr, DWORD cb) {
    switch (vsop) {
        case SOP_FILE:
            if (cb < 0x00010000)
                return _lwrite(lpStream->fh, lpstr, (WORD) cb);

            return lwrite(lpStream->fh, lpstr, cb);
            break;

        case SOP_MEMORY:
            vcbObject += cb;
            if (vlplpstr)
                MemWrite(vlplpstr, lpstr, cb);
            break;
    }
    return cb;
}

/********************* Memory read/write functions ********************/
/* MemRead() - Read bytes from the memory (stream).
 */
DWORD FAR MemRead(LPSTR FAR *lplpStream, LPSTR lpItem, DWORD dwSize) {
    DWORD       cb;
    char huge   *hpDest = lpItem;
    char huge   *hpSrc  = *lplpStream;

    for (cb = dwSize; cb; cb--)
        *hpDest++ = *hpSrc++;

    *lplpStream = hpSrc;
    return dwSize;
}

/* MemWrite() - Write bytes to the memory (stream).
 */
DWORD FAR MemWrite(LPSTR FAR *lplpStream, LPSTR lpItem, DWORD dwSize) {
    DWORD       cb;
    char huge   *hpDest = *lplpStream;
    char huge   *hpSrc  = lpItem;

    for (cb = dwSize; cb; cb--)
        *hpDest++ = *hpSrc++;

    *lplpStream = hpDest;
    return dwSize;
}
