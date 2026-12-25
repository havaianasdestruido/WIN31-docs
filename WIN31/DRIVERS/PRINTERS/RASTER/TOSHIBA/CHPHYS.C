#define NO_CHAR_OUT	1
#define NO_STR_OUT	1

#include "..\epson\chphys.c"

struct  {
        char n1;
        char n2;
        char n3;
        char n4;
} numbers1 = {'0','0','0','0'};

extern unsigned char Trans[];

long NEAR PASCAL str_out(lpDevice, lpString, count, lpFont, lpDrawMode, lpXform)
LPDEVICE lpDevice;
LPSTR lpString;
short count;
LPFONTINFO lpFont;
LPDRAWMODE lpDrawMode;
LPTEXTXFORM lpXform;
{
	short size, real, breaksize;
        char breakChar;
        short tbreakExtra, breakExtra, breakRem, breakCount, breakErr;
        short far *widthptr;

        if (real = (count > 0)) {
	    myWrite(lpDevice, (LPSTR) lpFont + ((LPPRDFONTINFO)lpFont)->bfont.offset, ((LPPRDFONTINFO)lpFont)->bfont.length);
            StartStyle(lpDevice, lpXform);
        } else
                count = - count;

        breakChar = lpFont->dfBreakChar + lpFont->dfFirstChar;

        if (lpFont->dfPitchAndFamily & 0x1)
                {
		short i;

                size = 0;
                widthptr = (short far *) ((LPSTR)lpFont + ((LPPRDFONTINFO)lpFont)->widthtable) - lpFont->dfFirstChar;
                breaksize = widthptr[breakChar];
		for (i = 0; i < count; i++)
			{
			unsigned char c;

			c = lpString[i];
			if (c < 0x20 || c >= 0x80)
				{
				if (c < TRANS_MIN)
				    c = 0x2e;
				else
				    c = Trans[(c - TRANS_MIN)*2];
				}
			size += widthptr[c];
			}
                }
        else
                size = (breaksize = lpFont->dfPixWidth) * count;

        breakCount = lpDrawMode->BreakCount;
        tbreakExtra = lpDrawMode->TBreakExtra;

	if ((tbreakExtra && breakCount) || lpDrawMode->CharExtra)
		{
		short width;

		if (real)
			lpDevice->epXcurwidth = breaksize;

                breakRem = lpDrawMode->BreakRem;
                breakErr = lpDrawMode->BreakErr;
                breakExtra = lpDrawMode->BreakExtra;

                for (; count; --count, lpString++)
                    {
                    width = lpDrawMode->CharExtra;

                    if (tbreakExtra && *lpString == breakChar)
                        {
                        width += breakExtra;
                        if ((breakErr -= breakRem) <= 0)
                            {
                            width++;
                            breakErr += breakCount;
                            }
                        }

                    size += width;
                    if (real)
			{
			char_out(lpDevice, *lpString);
			if (width)
			    if (lpFont->dfPitchAndFamily & 0x1)
				{
				/* must get out of proportional mode to
				   do relative movement */
				myWrite(lpDevice, (LPSTR) lpFont +
				    ((LPPRDFONTINFO)lpFont)->efont.offset,
				    ((LPPRDFONTINFO)lpFont)->efont.length);
				XMoveto(lpDevice, width, RELATIVE | MICROJUST);
				myWrite(lpDevice, (LPSTR) lpFont +
				    ((LPPRDFONTINFO)lpFont)->bfont.offset,
				    ((LPPRDFONTINFO)lpFont)->bfont.length);
				}
			    else
				XMoveto(lpDevice, width, RELATIVE | MICROJUST);
			}
                    }
		if (real)
			lpDevice->epXcurwidth = PICA_WIDTH;
		else
                        lpDrawMode->BreakErr = breakErr;

        } else
		if (real)
			for (;count;count--,lpString++)
			    char_out(lpDevice,*lpString);


        if (real) {
                EndStyle(lpDevice, lpXform);
		myWrite(lpDevice, (LPSTR) lpFont + ((LPPRDFONTINFO)lpFont)->efont.offset, ((LPPRDFONTINFO)lpFont)->efont.length);
                return size;
		}
	return MAKELONG(size, lpFont->dfPixHeight);
}


/* width is the extra pixel to insert after the output character */

void NEAR PASCAL char_out(lpDevice, c)
LPDEVICE lpDevice;
unsigned char c;
{
        short i;

	if (c < 0x20 || c >= 0x80)  /* non-printing or needs translation */
		if (c < 0xa0)	    /* non-printing, use default character */
			c = 0x2e;	/* default character */
		else
			{
			if (Trans[(c - TRANS_MIN) * 2 + 1]) /* two chars */
			    {
			    myWrite(lpDevice, (LPSTR)&Trans[(c - TRANS_MIN) * 2 + 1], 1);
			    myWrite(lpDevice, "\010", 1);
			    }
			c = Trans[(c - TRANS_MIN)*2];
			}
       	myWrite(lpDevice, (LPSTR) &c, 1);
}
