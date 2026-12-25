//-----------------------------------------------------------------------------
// This files contains the module name for this mini driver.  Each mini driver
// must have a unique module name.  The module name is used to obtain the
// module handle of this Mini Driver.  The module handle is used by the
// generic library to load in tables from the Mini Driver.
//-----------------------------------------------------------------------------

#include <windows.h>
#include <dos.h>

char *rgchModuleName = "TOSHIBA";

    static char chLeftOver[2];
    static int cchLeftOver = 0;

#undef BUGFIXED


short FAR PASCAL WriteSpoolBuf (LPBYTE, LPSTR, WORD);


VOID Convert3to4( LPSTR lpBits, LPSTR localbuf)
    {
    union REGS rg;

    rg.h.ah = *(lpBits);
    rg.h.al = *(lpBits+1);
    rg.h.bh = rg.h.al;
    rg.h.bl = *(lpBits+2);
    rg.x.bx <<= 2;
    rg.h.bh &= 0x3F;
    rg.h.bl >>= 2;
    rg.x.ax >>= 2;
    rg.h.al >>= 2;
    localbuf[0] = rg.h.ah;
    localbuf[1] = rg.h.al;
    localbuf[2] = rg.h.bh;
    localbuf[3] = rg.h.bl;
    }

short FAR PASCAL CBFilterGraphics (LPBYTE lpdv, LPSTR lpBits, WORD wByteCount)
{
    short bytes;
    char localbuf[4];
    char szTemp[3];
    int i;


    bytes = wByteCount;

#ifdef BUGFIXED

    if (wByteCount % 3)
        {
        FatalAppExit(0, "CBFilterGraphics  Number of bytes % 3 !=0 \r\n");
        }
#endif

    if (cchLeftOver)
        {

        i=0;

        while (cchLeftOver > 0)
            {
            szTemp[i] = chLeftOver[i];
            i++;
            cchLeftOver--;
            }

        while (i < 3)
            {
            szTemp[i] = *lpBits;
            i++;
            lpBits++;
            bytes--;
            }

        Convert3to4( (LPSTR) szTemp, localbuf);
        WriteSpoolBuf (lpdv, localbuf,4);
        }


    do {

    if (bytes < 3 )
        {
        /* Need to remember extra bytes to make a lump of 3 next time around */

        cchLeftOver = bytes;

        i=0;

        while (bytes > 0)
            {
            chLeftOver[i++] = *lpBits;
            bytes--;
            lpBits++;
            }
        }
     else
        {
        Convert3to4(lpBits, localbuf);
        WriteSpoolBuf (lpdv, localbuf,4);
        lpBits += 3;
        bytes -= 3;
        }
   } while (bytes > 0);

//   WriteSpoolBuf (lpdv,lpBits,wByteCount);

  return wByteCount;
}
