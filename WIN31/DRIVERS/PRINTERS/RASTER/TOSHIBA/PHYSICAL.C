#define NO_XMOVETO	1
#define NO_YMOVETO	1
#define NO_LINE_OUT	1
#define NO_DUMP 	1

#include "..\epson\physical.c"


struct {
    char  c1;
    char  c2;
    char  c3;
    char  c4;
} numbers = {'0','0','0','0'};

struct {
    char byte1;
    char byte2;
    char byte3;
    char byte4;
} widebyte = {'\0','\0','\0','\0'};

struct {
    char code[5];
    char n1;
    char n2;
    char n3;
    char lf;
} dely120 = { "\033~L03", 0, 0, 0, '\012' };	    /* 10/12/88 chaged to use 1/120" movement command */

struct {
    char code[2];
    char n1;
    char n2;
    char n3;
} dely48 = { "\033V" };        /* 10/12/88 chaged to use 1/48" movement command */


void NEAR PASCAL dump(lpDevice)
LPDEVICE lpDevice;
{
    register LPSTR bmp, temp;
    short x, y, offset, bufsize, m, n;
    LPSTR buffer;

    buffer = lpDevice->epBuf;
    bufsize = BUF_SIZE(lpDevice->epPageWidth);

    if (lpDevice->epType == DEV_LAND)
        {
        offset = lpDevice->epXOffset - BAND_HEIGHT;

        for (x = 0; x < BAND_LINE;x++)
            {
	    temp = buffer + bufsize - (NPINS/8);
	    bmp = (LPSTR) lpDevice->epBmp + x * (NPINS/8);
	    for (y = lpDevice->epPageWidth; y; --y, bmp += BAND_HEIGHT/8, temp -= (NPINS/8))
		    Copy(temp, bmp, (NPINS/8));

	    line_out(lpDevice, buffer, bufsize, x * NPINS + offset);
            }
        }
    else    /* portrait */
    {
        bmp = lpDevice->epBmp;
        offset = lpDevice->epYOffset - BAND_HEIGHT;
        for (x = 0; x < BAND_LINE; x++)
        {
	    short widthbits = lpDevice->epPageWidth;

	    buffer = lpDevice->epBuf;
	    for (n = 0; n < 3; n++)
		dmTranspose(bmp + widthbits * n, buffer + widthbits * n, lpDevice->epPageWidth >> 3);
	    for (m = 0 ; m < 3; m++)
		for (n = 0; n < widthbits; n++)
		    bmp[n * 3 + m] = *buffer++;
	    line_out(lpDevice, bmp, bufsize, x * NPINS + offset);
	    bmp += bufsize;
        }
    }
    /* when we finish dumping a band there should not be any character
       strings left in the queue */
    if (MinPQ(lpDevice->epYPQ) != PQERROR)
	FatalExit(MinPQ(lpDevice->epYPQ));
}


/* writes buflen worth of graphics output to the spool buffer.
   output this graphics buffer the y coordinate passed in.
   it also calls ch_line_out to output all the hardware text
   that should be dropped between y and y + NPINS */

void NEAR PASCAL line_out(lpDevice, buf, buflen, y)
LPDEVICE lpDevice;
LPSTR buf;
short buflen;
short y;
{
        register WORD far *bufptr;
        register short tmp;
	short	blackcnt, i, j;

	if (buflen % 2)
		FatalExit(0x9999);

	/* treat it as word array */
	buflen /= 2;
        for (bufptr = (WORD far *)buf + buflen; buflen; --buflen)
                if (*--bufptr != 0xffff)
                    break;


        if (buflen)
        {
		buflen = (buflen + 2) / 3 * 3;
                epsstrip((WORD far *)buf, buflen);
		YMoveTo(lpDevice, y);
                for (bufptr = (WORD far *)buf; !*bufptr;)
                        bufptr++;

		tmp = ((LPSTR)bufptr - buf) / 3;
                tmp -= XMoveTo(lpDevice, tmp, FALSE);

		/* now treat it as byte array */
		buflen *= 2;
		buflen -= tmp * 3;
		buf = (LPSTR)buf + tmp * 3;

		/* if printing a block of black, interlace */
		if (lpDevice->epCaps & INTERLACE)
		    {
		    /* 3 came from NPINS/8 */

		    BYTE byte[3];

		    blackcnt = 0;
		    for (j = 0; j < 3; j++)
			byte[j] = 0xff;

		    for (i = 0; i < buflen - 2; i+=3)
			{
			if ((byte[0] &= buf[i])
			    || (byte[1] &= buf[i + 1])
			    || (byte[2] &= buf[i + 2]))
			    blackcnt++;
			else
			    {
			    blackcnt = 0;
			    for (j = 0; j < 3; j++)
				byte[j] = 0xff;
			    }

			/* this 32 is just a guess how how the hardware works
			   need to get data from toshiba */
			if (blackcnt++ > 32)
			    break;
			}

		    if (blackcnt > 32)
			 blackcnt = 2;
		    else
			 blackcnt = 0 ;
		    }
		else
		    blackcnt = 0;

		// if blackcnt is 2:  first pass of interlace
		// if blackcnt is 1:  second pass of interlace
		// if blackcnt is 0 no intelace

		/* supress birectional printing before graphics */
		if (lpDevice->epCaps & BIDIRABLE)   /* can do bidirectional */
		    myWrite(lpDevice, (LPSTR)UNIDIRECTION);

		/* interlace if printing a big block of black */
		do  {
		    XMoveTo(lpDevice, tmp, MICROJUST);
		    myWrite(lpDevice, (LPSTR)GRAPH);
		    numconv((LPSTR)&numbers,buflen/3);
		    myWrite(lpDevice,(LPSTR)&numbers,4);
		    shiftbits(lpDevice,(LPSTR)buf,buflen, blackcnt);
		    lpDevice->epCurx += buflen/3;
		    } while (--blackcnt > 0);

		if (lpDevice->epCaps & BIDIRABLE)   /* can do bidirectional */
		    myWrite(lpDevice, (LPSTR)BIDIRECTION);
        }
        /* output all character string before this line of graphics */
        if ((lpDevice->epMode & TEXTFLAG) && !ch_line_out(lpDevice, y + NPINS))
                lpDevice->epMode &= ~TEXTFLAG;
}


NEAR PASCAL shiftbits(lpDevice, buf, buflen, interlace)
LPDEVICE    lpDevice;
unsigned    char far * buf;
short	    buflen;
short	    interlace;
{
	short n;
	char outbuf[4];

	for (n = 0; n < buflen; n+=3, buf+=3)
	    {
	    /* output only even positions in when interlace == 2 */
	    /* output only odd positions in when interlace == 1 */

	    if (interlace && (n + interlace) & 0x01)
		outbuf[0] = outbuf[1] = outbuf[2] = outbuf[3] = 0;
	    else
		{
		outbuf[0] = *buf >> 2;
		outbuf[1] = ((*buf & 0x03) << 4) | (buf[1] >> 4);
		outbuf[2] = ((buf[1] & 0x0f) << 2) | (buf[2] >> 6);
		outbuf[3] = buf[2] & 0x3f;
		}
	    myWrite(lpDevice, (LPSTR)outbuf, 4);
	    }
}

/* moves the cursor the position y, and update the lpDevice->epCury
   to reflect the changes, this y moveto carries a round off error and
   makes corrections.  Between raster outputs there is a fudge factor
   for the round off.  There are better ways to avoid the fudge factor
   It will be implemented in the generic driver ...
*/

FAR PASCAL YMoveTo(lpDevice, y)
LPDEVICE lpDevice;
short y;
{
	short diff;

        if ((diff = y - lpDevice->epCury) <= 0)
                return TRUE;

        /* do not do super or subscripts in draftmode */

        /*
         * if (lpDevice->epMode & DRAFTFLAG)
         *       if (diff < VDPI / 8)
         *              return TRUE;
         */

        /* move the printer head down by diff scan lines */

	/*
	for (; diff > 0; diff --)
		myWrite(lpDevice, (LPSTR)&toshdely, sizeof(toshdely));
	*/

	/* format for more efficient y movement */
	/* multiply diff by 2.	This command is 120 DPI */
	/* only available for P351sx, P341sl, P321SL(c) */
	if (lpDevice->epCaps & Y120ABLE)
	    {
	    /* use 360 as master unit
	       move by 1/120", VDPI is 180 */
	    diff <<= 1;
	    diff += lpDevice->epXRemain;
	    lpDevice->epXRemain = diff % 3;
	    diff /= 3;
	    dely120.n1 = diff / 100 + '0'; diff %= 100;
	    dely120.n2 = diff / 10  + '0';
	    dely120.n3 = diff % 10 + '0';
	    myWrite(lpDevice, (LPSTR)&dely120, sizeof(dely120));
	    }
	else
	    {
	    /* move by 1/180" but command is in 1/48" */
	    diff <<= 2;
	    /* decide to truncate or round up depending on how big
	       the remainder is.  This is only a fudge factor.	To get
	       things working right all the time, the dump routine should
	       be rewritten */
	    /* 10 is derived from (NPINS * 4 % 15 + 15) / 2 */
	    if (diff % 15 > 10)
		diff += 4;
	    diff /= 15;

	    dely48.n1 = diff / 256 + '@'; diff %= 256;
	    dely48.n2 = diff / 16  + '@';
	    dely48.n3 = diff % 16 + '@';
	    myWrite(lpDevice, (LPSTR)&dely48, sizeof(dely48));
	    if (diff == 1)
		myWrite(lpDevice, (LPSTR)&dely48, sizeof(dely48));
	    }

	lpDevice->epCury =  y;

        /* for some printers feed causes an immediate carriage return
           this will take care of those printers */

        myWrite(lpDevice, ESCEXP(escapecode.cr));
        lpDevice->epCurx = 0;
        return TRUE;
}

/* moves the cursor postion to x, with or without microspace justification
   as specified by ms.
   returs the difference between actual cursor position and the x
   position requested */

short FAR PASCAL XMoveTo(lpDevice, x, flag)
LPDEVICE lpDevice;
short x;
short flag;	    /* use ms justification or not, relative or absolute */
{
        register short curwidth;
        register short charsp;

	if (flag & RELATIVE)
		x += lpDevice->epCurx;

        if (x < 0 || x > lpDevice->epPageWidth)
                {   /* should never happen */
                return -1;
                }

	if (!(lpDevice->epMode & DRAFTFLAG) && x < lpDevice->epCurx)
                {
        	myWrite(lpDevice, ESCEXP(escapecode.cr));
        	lpDevice->epCurx = 0;
        	charsp = x;
                }
        else
                charsp = x - lpDevice->epCurx;

        if (!charsp)
               return 0;

        curwidth = lpDevice->epXcurwidth;

        for (; charsp >= curwidth; charsp -= curwidth)
               myWrite(lpDevice, (LPSTR) EP_BLANK);

	if ((flag & MICROJUST) && charsp)
                {
                /* go into graphics mode to move charsp pixels */
		if (lpDevice->epCaps & BIDIRABLE)   /* can do bidirectional */
		    myWrite(lpDevice, (LPSTR)UNIDIRECTION);
		myWrite(lpDevice, (LPSTR)GRAPH);
		numconv((LPSTR)&numbers,charsp);
		myWrite(lpDevice,(LPSTR)&numbers,4);

		for (; charsp; --charsp)
			myWrite(lpDevice, (LPSTR)"\0\0\0\0", 4);
		if (lpDevice->epCaps & BIDIRABLE)   /* can do bidirectional */
		    myWrite(lpDevice, (LPSTR)BIDIRECTION);
                }
        lpDevice->epCurx = x - charsp;
        return charsp;
}

void NEAR PASCAL mixbits(lpDevice,str1,n1)
LPDEVICE lpDevice;
LPSTR str1;
short n1;
{
    short i;

    for (i=0; i<n1; i++) {
        make3((LPSTR)&widebyte, (BYTE)str1[i]);
        myWrite(lpDevice,(LPSTR)&widebyte,4);
    }
}
