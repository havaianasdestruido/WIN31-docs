//-----------------------------------------------------------------------------
// This files contains the module name for this mini driver.  Each mini driver
// must have a unique module name.  The module name is used to obtain the
// module handle of this Mini Driver.  The module handle is used by the
// generic library to load in tables from the Mini Driver.
//-----------------------------------------------------------------------------

#include  <windows.h>

char *rgchModuleName = "oki9";


short  FAR PASCAL WriteSpoolBuf(LPBYTE, LPSTR, WORD);


short FAR PASCAL  OEMWriteSpoolBuf(lpdv, lpBuf, len)
LPBYTE  lpdv;
LPSTR  lpBuf;
WORD   len;
{
    //    do in C until rewrite is necessary.
    //    have a static FirstTime

    static  BYTE  FlipTable[256] = {0};
    BYTE  localBuf[128], temp;   //  max value for nBytes is half the arraysize
    short  bytesRem,  //  to be processed
            nBytes, i;
    LPBYTE  lpSrc, lpTgt;

    if (!FlipTable[1])      //  need to initialize table
    {
        for(i = 0 ; i < 256 ; i++)
        {
            BYTE  rot;  //  store mirror image of 'i' in FlipTable[i]

            rot = i;
            FlipTable[i]  = 0x10 & (rot <<= 1);
            FlipTable[i] |= 0x20 & (rot <<= 2);
            FlipTable[i] |= 0x40 & (rot <<= 2);
            FlipTable[i] |= 0x80 & (rot <<= 2);
            rot = i;
            FlipTable[i] |= 0x08 & (rot >>= 1);
            FlipTable[i] |= 0x04 & (rot >>= 2);
            FlipTable[i] |= 0x02 & (rot >>= 2);
            FlipTable[i] |= 0x01 & (rot >>= 2);
        }
    }
    bytesRem = len;
    lpSrc = lpBuf;

    while(bytesRem > 0)
    {
        nBytes = (bytesRem > 64) ? 64 : bytesRem;
        bytesRem -= nBytes;
        lpTgt = localBuf;

        for(i = 0 ; i < nBytes ; i++)
        {
            *lpTgt++ = temp = FlipTable[*lpSrc++];
            if(temp == 3)
                *lpTgt++ = 3;
        }
        WriteSpoolBuf(lpdv, localBuf, (PBYTE)lpTgt - (PBYTE)localBuf);
    }
}
