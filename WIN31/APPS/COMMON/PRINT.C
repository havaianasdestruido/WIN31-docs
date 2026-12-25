/* ** print.c - routines apps use for printing */
#include "windows.h"

/* ** GetPrinterDc()
        Get Dc for current device on current output port according to
        info in win.ini.
            returns
                DC > 0 if success
                error code < 0 if failure

            error codes (to be extended):
                -1 error reading user profile
                -2 CreateDC failed.
*/
int PASCAL far GetPrinterDC()
{
    char msgbuf[128];
    LPSTR   lpch;
    LPSTR lpchFile;
    LPSTR lpchPort;
    HDC hPrintDC;

    /* getprofilestring always works because print is grayed otherwise */
    if (!GetProfileString((LPSTR)"windows", (LPSTR)"Device", (LPSTR)"", (LPSTR)msgbuf, 128))
        return -1;

    for (lpch = (LPSTR)msgbuf; *lpch && *lpch != ','; lpch = AnsiNext(lpch))
        ;
    if (*lpch)
        *lpch++=0;
    while(*lpch && *lpch <= ' ')
        lpch = AnsiNext(lpch);
    lpchFile = lpch;
    while(*lpch && *lpch != ',' && *lpch > ' ')
        lpch = AnsiNext(lpch);
    if (*lpch)
        *lpch++ = 0;
    while (*lpch && (*lpch <= ' ' || *lpch == ','))
        lpch = AnsiNext(lpch);
    lpchPort = lpch;
    while (*lpch && *lpch > ' ')
        lpch = AnsiNext(lpch);
    *lpch = 0;

    if (!(hPrintDC = CreateDC((LPSTR)lpchFile, (LPSTR)msgbuf, (LPSTR)lpchPort, (LPSTR)NULL)))
        return -2;

    return hPrintDC;
}
