#include "windows.h"

VOID	far InitMerge();
int	far AlertBox();
BOOL	far MergeStrings();


unsigned wMerge;

/* ** Post a message box */
int far AlertBox(hwndParent, szCaption, szText1, szText2, style)
HWND	hwndParent;
char	*szCaption;
char	*szText1;
char	*szText2;
unsigned style;
{
    char    szMessage[256];

    MergeStrings(szText1, szText2, szMessage);

    return (MessageBox(hwndParent, (LPSTR)szMessage, (LPSTR)szCaption, style));
}


/* ** Scan sz1 for merge spec.	If found, insert string sz2 at that point.
      Then append rest of sz1 NOTE! Merge spec guaranteed to be two chars.
      returns TRUE if it does a merge, false otherwise. */
BOOL  far MergeStrings(szSrc, szMerge, szDst)
char	*szSrc;
char	*szMerge;
char	*szDst;
{
    register	char *pchSrc;
    register	char *pchDst;

    pchSrc = szSrc;
    pchDst = szDst;

#ifdef DBCS
    /* Find merge spec if there is one. */
    while (*(unsigned *)pchSrc != wMerge) {
        if( IsDBCSLeadByte( *pchSrc ) )
            *pchDst++ = *pchSrc++;
        *pchDst++ = *pchSrc;

	/* If we reach end of string before merge spec, just return. */
        if(!*pchSrc++)
            return FALSE;
    }
#else
    /* Find merge spec if there is one. */
    while (*(unsigned *)pchSrc != wMerge) {
	*pchDst++ = *pchSrc;

	/* If we reach end of string before merge spec, just return. */
	if (!*pchSrc++)
	    return FALSE;
    }
#endif

    /* If merge spec found, insert sz2 there. (check for null merge string */
    if (szMerge) {
	while (*szMerge)
	    *pchDst++ = *szMerge++;

    }

    /* Jump over merge spec */
    pchSrc++,pchSrc++;


    /* Now append rest of Src String */
    while (*pchDst++ = *pchSrc++);
    return TRUE;

}


VOID MergeInit(sz)
char	*sz;
{
    wMerge = *(unsigned *)sz;
}
