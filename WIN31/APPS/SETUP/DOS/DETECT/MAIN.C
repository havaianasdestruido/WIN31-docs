

/*
 * det.c
 * w-johny
 * Sep 10, 1989
 *
 */

#include <stdio.h>
#include "..\dsu_hdr.h"
#include "..\hw_asm_c.inc"
#include "..\dsuglbls.h"

extern int GetNetID(unsigned long * pVersion);

void main (c, r)
int c;
char **r;
{
	unsigned long fVersion;
	unsigned iMajor, iMinor, iRev, fEnhance;
	int      type;

        type = GetNetID(&fVersion);

	printf("Found network %s ", NetType[type]);

	if (type)
	{
		iMajor =   (unsigned) ((fVersion & 0x00ff0000) >> 16);
		iMinor =   (unsigned) ((fVersion & 0x0000ff00) >> 8) ;
		iRev   =   (unsigned) (fVersion & 0x000000ff);
		fEnhance = (unsigned) ((fVersion & 0xff000000) >> 24);
		printf("with version %x.%-2x %s\n",
			iMajor, iMinor,
			(fEnhance) ? "Enhanced" : "");
		if (iRev)
			printf("Revision number %x\n", iRev);
	}

	printf("\n");

} /* end main */
