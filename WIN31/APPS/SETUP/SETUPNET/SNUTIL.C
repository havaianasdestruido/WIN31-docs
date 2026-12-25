#include <windows.h>
#include <string.h>
#include <errno.h>
#include <io.h>
#include <direct.h>

#define SN_ALL
#include "setupnet.h"

/* local only routines */
LPSTR NEAR cdecl fnNextInfTokSep(LPSTR);

WORD FAR cdecl fnGetProfileAndTok(	LPSTR lpSection, LPSTR lpProfile,
									LPSTR lpBuffer,  WORD  cbBufSize,
									LPSTR FAR * lplpArgv,
									WORD wArgc, LPSTR lpInfFile)
{
	/* Given a section name and profile name, grab the info out of 
	 * the appropriate SETUP.INF, and tokenize it into an ARGV/ARGC
	 * like structure.  Return value is the number of tokens
	 */


	WORD		wRetSize;
	WORD		wTokCount;
	BYTE		cNull = 0;
	LPSTR		lpTemp;
	WORD		i;
	LPSTR FAR *	lplpArgvOrig = lplpArgv;

	if (wArgc == 0)
		return (0);

	wRetSize = GetPrivateProfileString(lpSection, lpProfile, &cNull,
										lpBuffer, cbBufSize, lpInfFile);

	if ((wRetSize == 0) || (wRetSize == (cbBufSize - 2)))
		return (0);

	/* remove any comments from the end of the line */
	lpTemp = _fstrchr(lpBuffer, ';');
	if (lpTemp)
		*lpTemp = 0;
		

	/* set up the first token */
	*lplpArgv++ = lpBuffer;
	lpTemp = lpBuffer;
	wTokCount = 1;

	while ((wTokCount < wArgc) && (*lplpArgv = fnNextInfTokSep(lpTemp)))
	{
		**lplpArgv = 0;			//Terminate the previous string
		*lplpArgv += 1;			//Set the pointer to the current token
								//to the byte after the comma
		wTokCount++;			//Up the token count
		lpTemp = *lplpArgv;		//Set up the new starting search point

		lplpArgv++;				//use the next token pointer
	}

	/* Now make sure the tokens are flush with the first non-space char */
	for (i = 0; i < wTokCount; i++)
	{
		if (*lplpArgvOrig == NULL)
			continue;

		while (**lplpArgvOrig != 0)
		{
			if (**lplpArgvOrig == ' ')
				(*lplpArgvOrig)++;
			else
				break;
		}

		lplpArgvOrig++;
	}

	return (wTokCount);
	
}

LPSTR NEAR cdecl fnNextInfTokSep(LPSTR lpString)
{
	/* returns the address of the next comma in the passed in
	 * string, ignoring those found INSIDE quotes.  It returns
	 * NULL if another one is not found */

	BOOL	bInQuotes = FALSE;

	while (*lpString != 0)
	{

		if (bInQuotes)
		{
			if (*lpString == '"')
				bInQuotes = FALSE;
		} else {
			if (*lpString == '"')
				bInQuotes = TRUE;
			if (*lpString == ',')
				return(lpString);
		}
		
		lpString++;
	}

	return (NULL);
}


WORD FAR cdecl fnDosCopy(LPSTR lpszSource, LPSTR lpszDest)
{
	/* Copy source to dest.  Simple Huh? */

	int			hSource = -1;
	int			hDest = - 1;
	LONG		lSourceSize;
	WORD		wReadSize;
	WORD		wWriteSize;
	HANDLE		hCopyBuf = 0;
	BYTE FAR *	lpCopyBuf = NULL;
	WORD		wCopyBufSize = 0xFFFE;


	/* Get a buffer to use for the copying */
	hCopyBuf = GlobalAlloc(GMEM_MOVEABLE, wCopyBufSize);

	/* If we couldn't get a buffer, try a small one */
	if (!hCopyBuf)
	{
		wCopyBufSize /= 2;
		hCopyBuf = GlobalAlloc(GMEM_MOVEABLE, wCopyBufSize);
	}

	/* Still no Luck, go home ... */
	if (!hCopyBuf)
	{
		return(-1);
	}

	/* Lock the buffer down */
	lpCopyBuf = GlobalLock(hCopyBuf);

	/* Exit if we cannot lock it */
	if (!lpCopyBuf)
	{
		GlobalFree(hCopyBuf);
		return(-2);
	}

	/* open the source file */
	hSource = _lopen(lpszSource, (OF_READ | OF_SHARE_DENY_NONE));
	if (hSource == -1)
	{
		GlobalUnlock(hCopyBuf);
		GlobalFree(hCopyBuf);
		return(errno);
	}

	/* Get the source file length */
	lSourceSize = filelength(hSource);

	/* Open the dest file */
	hDest = _lcreat(lpszDest, 0);
				
	if (hDest == -1) 
	{ 
		GlobalUnlock(hCopyBuf);
		GlobalFree(hCopyBuf);
		_lclose(hSource);
		return(errno);
	}

	while (lSourceSize > 0)
	{
		/* Read from source */
		wReadSize = _lread(hSource, lpCopyBuf, wCopyBufSize);

		if (wReadSize == -1)
		{
			GlobalUnlock(hCopyBuf);
			GlobalFree(hCopyBuf);
			_lclose (hSource);
			_lclose (hDest);
			return (errno);
		}

		/* Write to dest */
		wWriteSize = _lwrite(hDest, lpCopyBuf, wReadSize);

		if (wWriteSize == -1)
		{
			GlobalUnlock(hCopyBuf);
			GlobalFree(hCopyBuf);
			_lclose (hSource);
			_lclose (hDest);
			return(errno);
		}

		lSourceSize -= wReadSize;
	}

	GlobalUnlock(hCopyBuf);
	GlobalFree(hCopyBuf);

	/* Close the files */

	if (_lclose(hSource) == -1)
	{
		_lclose (hDest);
		return(errno);
	}

	if (_lclose(hDest) == -1)
		return(errno);

	return (0);
}

WORD FAR cdecl fnGetSectionAndTok(	LPSTR lpSection, LPSTR lpBuffer,
									WORD  cbBufSize, LPSTR FAR * lplpArgv,
									WORD wArgc, LPSTR lpInfFile)
{
	/* Get all the labels in the section and put their addresses in
	 * lplpArgv.  Return the number of labels */

	WORD	wRetSize;
	WORD	wNumLabels = 0;
	WORD	wTemp;
	BYTE	cNull = 0;

	if (wArgc == 0)
		return(0);

	wRetSize = GetPrivateProfileString(	lpSection, NULL, &cNull,
										lpBuffer,  cbBufSize, lpInfFile);

	if ((wRetSize == 0) || (wRetSize == (cbBufSize - 2)))
		return(0);	// No Tokens !

	while ((wNumLabels < wArgc) && (wRetSize > 0))
	{
		*lplpArgv++ = lpBuffer;

		wTemp = _fstrlen(lpBuffer) + 1;

		wRetSize -= wTemp;
		lpBuffer += wTemp;

		wNumLabels++;
	}

	return (wNumLabels);
}

VOID FAR cdecl fnErrorMsg(HWND hWnd, WORD wErr)
{
#ifdef DEBUG

	BYTE	szMessage[80];

	wsprintf(szMessage, "Error: %X", wErr);

	MessageBox (hWnd, szMessage, "Windows 3.2 Upgrade",
				(MB_APPLMODAL | MB_ICONEXCLAMATION | MB_OK));

#endif
}
