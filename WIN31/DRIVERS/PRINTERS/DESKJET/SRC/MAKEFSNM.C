/*
 *      File:   makefsnm.c
 *
 *              Merge the path and file name from the string table at the
 *              end of the fontSummary struct.
 *
 * $Revision:   1.0  $
 *
 *     $Date:   18 Feb 1989 18:15:32  $
 *
 *   $Author:   steved  $
 *
 *  $Logfile:   P:/deskjet/src/vcs/makefsnm.c_v  $
 *
 *      $Log:   P:/deskjet/src/vcs/makefsnm.c_v  $
 * 
 *    Rev 1.0   18 Feb 1989 18:15:32   steved
 * 
 * 	This is the A.01.01 release of the DeskJet driver.  This
 * 	will be the starting point for the DeskJet PLUS driver.
 */


#define DBGmakefn(msg) DBMSG(msg)

static BOOL MakeFontSumFNm (LPFONTSUMMARYHDR, LPFONTSUMMARY, LPSTR, int, BOOL);
static BOOL MakeFontSumFNm (lpFontSummary, lpSummary, lpFileName, sizefn, forPFM)
	LPFONTSUMMARYHDR lpFontSummary;
	LPFONTSUMMARY lpSummary;
	LPSTR lpFileName;
	int sizefn;
	BOOL forPFM;
	{
	LPSTR lpName;
	short indPath, indName;

	if (forPFM)
		{
		DBGmakefn(("MakeFontSumFNm(): forPFM=TRUE\n"));
		indPath = lpSummary->indPFMPath;
		indName = lpSummary->indPFMName;
		}
	else
		{
		DBGmakefn(("MakeFontSumFNm(): forPFM=FALSE\n"));
		indPath = lpSummary->indDLPath;
		indName = lpSummary->indDLName;
		}

	DBGmakefn(("                  indPath=%d, indName=%d\n",
		indPath, indName));

	/*	Locate string table at end of fontSummary struct.
	 */
	lpName = (LPSTR) &lpFontSummary->f[lpFontSummary->len];

	#ifdef LOCAL_DEBUG
	if (indPath > 0) {
		LPSTR abckkk = (LPSTR) &lpName[indPath];
		DBGmakefn(("                  path=%ls\n", abckkk));
	} else {
		DBGmakefn(("                  path *undefined*\n"));
	}
	if (indName > 0) {
		LPSTR abckkk = (LPSTR) &lpName[indName];
		DBGmakefn(("                  name=%ls\n", abckkk));
	} else {
		DBGmakefn(("                  name *undefined*\n"));
	}
	#endif

	/*	Locate file name inside of stringtable.
	 */
	lpFileName[0] = '\0';

	if ((indPath > 0) && (lstrlen(&lpName[indPath]) < sizefn))
		{
		lstrcpy(lpFileName, &lpName[indPath]);
		}

	if ((indName > 0) &&
		(lstrlen(&lpName[indName]) + lstrlen(lpFileName) < sizefn))
		{
		lstrcat(lpFileName, &lpName[indName]);
		}
	else
		lpFileName[0] = '\0';

	return (lstrlen(lpFileName));
	}



