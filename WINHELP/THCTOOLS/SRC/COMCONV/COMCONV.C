#define ID	"Comment Converter 0.02"
#define	NO_EXT_KEYS
/************************************************************************
**
** comconv
** Convert double slash comments to /* form. Derived from list.c
**
*************************************************************************/
#include <ctype.h>
#include <malloc.h>
#include <stdio.h>

#define	TRUE	1
#define	FALSE	0

#define BUFSZ	8192			/* buffer sizes 		*/

/************************************************************************
**
** definitions
**
*************************************************************************/
#define	DETAB	8			/* default detabing		*/
#define	MAXLINE	256			/* max input line length	*/

/************************************************************************
**
** global vars
**
*************************************************************************/
int  detab	= DETAB;	/* detabing count and flag		*/
char fentab	= FALSE;	/* entabulation flag			*/
int  page	= 0;		/* Page number being printed		*/
int  tabs[MAXLINE];		/* tab stop array			*/

/*************************************************************************
**
** main program.
** decode arguments and switches.
**
*************************************************************************/
main(argc,argv)
int	argc;				/* argument count		*/
char	**argv;				/* argument strings		*/
{

char	c;				/* switch character		*/
FILE	*Fh;				/* input file handle		*/
int	exitl;				/* exit loop flag		*/

settabs(tabs);

if (argc == 1)				/* if there are no arguments	*/
    do_list(stdin,"");			/* then just copy input		*/
else {

    while (--argc > 0) {
	argv++;				/* point at next argument	*/
	exitl = 0;

	if (**argv == '-') {		/* if switch			*/
	    c = *(++(*argv));		/* point at next character	*/
	    if (c == 0) do_list(stdin,"");/* if standard in request	*/
	    else while (c) {		/* while a switch character	*/
		switch (c) {		/* switch on it			*/

		    case 'd':		/* detab the input		*/
			c = *(++(*argv));/* get next character		*/
			if ((c < '0') || (c > '9'))
			    fprintf(stderr,"illegal detab setting [%c]\n",c);
			else
			    detab = c - '0';
			break;

		    case 'e':		/* toggle entabulation		*/
			fentab = !fentab;
			break;

		    case 'h':
			help();		/* print ID and help		*/
			break;

		    default:
	    		fprintf(stderr,"Unknown switch [%c] ignored\n",c);
			break;
		    }
		if (exitl)
                    break;
		c = *(++(*argv));	/* point at next character	*/
		}
	    }

	else {
	    if ((Fh = fopen(*argv,"r")) == NULL)
		fprintf(stderr,"comstrip: Cannot open [%s]\n",*argv);
	    else {
		do_list(Fh,*argv);
		fclose(Fh);
		}
	    }
	}
    }
/* end main */}

/************************************************************************
**
** do_list
** list a file
**
*************************************************************************/
do_list(Fh,Fn)
FILE	*Fh;				/* file handle to do		*/
char	*Fn;				/* filename			*/
{
char	szBf[MAXLINE];			/* working line buffer		*/
int     fCommentState;                  /* TRUE => in comment           */

fCommentState = FALSE;
while (fgets(szBf,MAXLINE,Fh) != NULL) {
    if (detab)
        UnTab(szBf,detab);	        /* if detabing, then detab	*/
    RmCtl(szBf);			/* strip control characters	*/
    RmTrail(szBf);			/* strip trailing spaces	*/

    fCommentState = ParseComment (szBf, fCommentState);

    RmTrail(szBf);			/* strip trailing spaces	*/

    if (fentab)
        EnTab(szBf,tabs);	        /* entabulate line		*/
    printf("%s\n",szBf);
    }

/* end list */}

/***************************************************************************
 *
 -  Name: ParseComment
 -
 *  Purpose:
 *    Parses C comments, and turns single-line comments into /* style.
 *
 *  Arguments:
 *    sz        - a line of C source code
 *    fInComment- TRUE => currently in a /* comment, else live code
 *
 *  Returns:
 *    new value for fInComment
 *
 *  Notes:
 *    Turns // comments into /* by changing the second / to a *, and
 *    appending " ", "*" and "/" to the line. Anything prettier is left as
 *    an exercise to the user.
 *
 ***************************************************************************/
ParseComment (
char  *sz,
int   fInComment
) {
  while (*sz)
    {
    if (fInComment)
      {
      if ((*sz == '*') && (*(sz+1) == '/'))
        {
        sz++;
        fInComment = FALSE;
        }
      }
    else
      {
      if ((*sz == '/') && (*(sz+1) == '*'))
        {
        sz++;
        fInComment = TRUE;
        }
      else if ((*sz == '/') && (*(sz+1) == '/'))
        {
        if (*(sz+2))
          {
          *(sz+1) = '*';
          strcat (sz, " */");
          }
        else
          *sz = 0;
        return FALSE;
        }
      }
    sz++;
    }
  return fInComment;
  }

/*************************************************************************
**
** RmCtl
** remove control characters from line
**
*************************************************************************/
RmCtl(pszBf)
char *pszBf;				/* string to convert		*/
{

char *tp;				/* pointer to it		*/

tp = pszBf;				/* point at the temp string	*/
do
    if ((*pszBf != '\015') 		/* do not copy CR's		*/
    	    && (*pszBf != '\032')) 	/* do not copy ctrl-z's		*/
	*tp++ = *pszBf;
while (*pszBf++);

return 0;
/* end RmCtl */}

/*************************************************************************
**
** RmTrail
** Removes trailing white space from a line. "Remembers" any trailing form
** feeds, and re appends them when done.
**
*************************************************************************/
RmTrail(pszBf)
char	*pszBf;				/* pointer to working buffer	*/
{

int	FormFeed;			/* form feed encountered flag	*/
char	*pszT;				/* temp pointer			*/

FormFeed = 0;
pszT = pszBf;

/*
** first, we figure out where the end of the line is....
*/
while (*pszT++);
pszT--;					/* point at null		*/

/*
** now, working backwards, strip trailing garbage...
*/
while (--pszT >= pszBf) {		/* while in line		*/
    if (*pszT == '\014')		/* if a form feed		*/
	FormFeed = 1;
    else if (  (*pszT != ' ')
	    && (*pszT != '\011')
	    && (*pszT != '\n')
	    ) break;
    }
pszT++;					/* point at last space		*/

/*
** We've found the first non-space. If we encountered a form feed, append
** that, and then terminate the string.
*/
if (FormFeed) *pszT++ = '\014';
*pszT = 0;

return 0;
/* end RmTrail */}

/*************************************************************************
**
** EnTab
** Entabulate a line buffer, replacing spaces with tabs, whenever possible.
**
*************************************************************************/
EnTab(pszSrc,tabs)
char	*pszSrc;			/* pointer to the source buffer	*/
int	tabs[MAXLINE];			/* tab position buffer		*/
{

char	c;				/* temp character		*/
int	iDst;				/* col of next destination	*/
int	iSrc;				/* col of next source		*/
char	*pszDst;			/* destination pointer		*/

pszDst = pszSrc;			/* set source = destination	*/
iSrc = 1;				/* we start at column 1		*/

while (1) {
    iDst = iSrc;
    while ((c = *pszSrc++) == ' ') {	/* collect blanks		*/
	iSrc++;				/* inc source index		*/
	if (tabpos(iSrc,tabs) == 1) {	/* is next source a tab stop?	*/
	    *pszDst++ = '\011';		/* then place a tab to ge there	*/
	    iDst = iSrc;		/* and even up			*/
	    }
	}

    while (iDst < iSrc)	{		/* flush non tabable blanks	*/
	*pszDst++ = ' ';
	iDst++;
	}

    iSrc++;				/* update for non blanks	*/

    if (c == '\011') {			/* if a tab in the source	*/
	do iSrc++;			/* move on, until next tab stop	*/
	while (tabpos(iSrc,tabs) == 0);
	}

    *pszDst++ = c;			/* and output non-space		*/
    if (c == 0) break;			/* break at end of line		*/
    }
/* end EnTab */}

/*************************************************************************
**
** UnTab
** detabulate a line buffer, replacing tabs with spaces.
**
*************************************************************************/
UnTab(pbf,cb)
register char	*pbf;			/* pointer to the buffer to do	*/
int	cb;				/* tab stop increment		*/
{

char	bfT[MAXLINE];			/* temp buffer			*/
int	col;				/* current column		*/
register char	*pbfT;			/* pointer at temp buffer	*/

strcpy(bfT,pbf);			/* make a copy of the line	*/
col = 1;
pbfT = &bfT[0];				/* start at begining of buffer	*/

while (*pbfT) {				/* while not eol		*/
    if (*pbfT != '\t') {
	*pbf++ = *pbfT++;
	col++;
	}
    else {
	pbfT++;
	do {
	    *pbf++ = ' ';
	    col++;
	    }
	while ((col % cb) != 1);
	}
    }
*pbf = 0;
/* end UnTab */}

/*************************************************************************
**
** settabs
** set up tab stop array
**
*************************************************************************/
settabs(tabs)
int	tabs[MAXLINE];			/* array of tab stop indicators	*/
{

int	i;

for (i=1; i < MAXLINE; i++) {
    if ((i % 8) == 1) tabs[i] = 1;
    else tabs[i] = 0;
    }
/* end settabs */}

/*************************************************************************
**
** tabpos
** detemines if a position is a tab stop, based on the info in the tab table
**
*************************************************************************/
tabpos(col,tabs)
int	col;				/* column to check		*/
int	tabs[MAXLINE];			/* array to check from		*/
{

if (col > MAXLINE-1) return 1;		/* past the end they're all 	*/
return tabs[col];			/* else return this		*/
/* end tabpos */}

/*************************************************************************
**
** help
** print out the program ID, and a help screen.
**
*************************************************************************/
help() {

printf("%s, %s\n",ID,__DATE__);		/* start with ID string		*/
printf(
"\nconvert // comments to /* */ comments.\n");
printf(
"\nusage:\n");
printf("\n    comconv [-d#] [-e] [-h] [filename] ...\n");
printf("\nwhere:\n\n");
printf(
"  -d#:      Detab. Remove tabs, using stops every \"#\" chars. Def = 8.\n");
printf(
"  -e:       Toggle entabulation of output. Def = OFF.\n");
printf(
"  -h:       Help. Print this help text and exit.\n");
printf(
"  filename: filename(s) to be listed. \"-\" is standard input.\n\n");

printf(
"comconv always writes to standard output. If invoked with no arguments,\n");
printf(
"assumes default switch settings, and reads from standard input, as a filter.\n");
/* end help */}
