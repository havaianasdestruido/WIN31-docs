#define ISWHITE(c)  ((c) == ' '  || (c) == '\t')
#define ISEOL(c)    ((c) == '\r' || (c) == '\n')
#define TRUE  1
#define FALSE 0
#define MAXBUF 1000

#ifdef DOS
    extern  int  far pascal _lopen(char far *,int);
    extern  void far pascal _lclose(int);
    extern  int  far pascal _lread(int,char far *,int);

    #define FOPEN(sz)           _lopen(sz,0)
    #define FCLOSE(fh)          _lclose(fh)
    #define FREAD(fh,buf,len)   _lread(fh,buf,len)
#else
    #include <windows.h>

    #define FOPEN(sz)           _lopen(sz,0)
    #define FCLOSE(fh)          _lclose(fh)
    #define FREAD(fh,buf,len)   _lread(fh,buf,len)
#endif

static int near pascal
strncmp(char far *pch1, char far *pch2, int n)
{
    while (*pch1 && --n > 0 && *pch1 == *pch2)
	*pch1++,*pch2++;
    return *pch1 != *pch2;
}

static void near pascal
strlower(char far *pch)
{
    for (; *pch; pch++)
    {
	if (*pch >= 'A' && *pch <= 'Z')
	    *pch += 'a' - 'A';
    }
}

/*
 *  Open the users CONFIG.SYS and try to guess at the drive name
 *
 *  currently assumes CONFIG.SYS is in the ROOT of drive C:
 *	we must be able to ask DOS where it is?
 *
 *  look for the following
 *
 *  ^device = ???????????????????? /D:????????
 *
 */
int far pascal FindDriverName(char far *buf)
{
    int     fh;
    char    ach[MAXBUF];
    char    far *pch;
    int     cb;
    short   f;

    fh = FOPEN("c:/config.sys");

    if (fh == -1)
	return FALSE;

    cb = FREAD(fh,ach,MAXBUF-1);
    ach[cb] = 0;
    strlower(ach);
    pch = ach;

    while (*pch)
    {
	while (ISWHITE(*pch))
	    pch++;

	/* must find 'device =' at the begining of line */
	if (strncmp(pch,"device",6))
	    goto next;

	pch += 6;
	while (ISWHITE(*pch))
	    pch++;

	if (*pch != '=')
	    goto next;

	/* now look for /D:<name> */
	for (; *pch && !ISEOL(*pch); pch++)
	{
	    if (pch[0] == '/' && (pch[1] == 'd') && pch[2] == ':')
	    {
		pch += 3;
		while (ISWHITE(*pch))
		    pch++;
                while (!ISWHITE(*pch) && !ISEOL(*pch))
		    *buf++ = *pch++;

		*buf = 0;
		f = TRUE;
		goto exit;
	    }
	}

next:
	/*
	 *  Skip to the beging of the next line.
	 */
	while (*pch && !ISEOL(*pch))
	    pch++;

	while (ISEOL(*pch))
	    pch++;
    }
exit:
    FCLOSE(fh);
    return f;
}
