
#include <windows.h>
#include <string.h>

#define SN_ALL
#include "setupnet.h"

/* Local Function Prototypes */
extern WORD NEAR cdecl fnRedirFileMods(LPSTR, LPSTR);
extern WORD NEAR cdecl fnServerFileMods(LPSTR, LPSTR);

WORD FAR cdecl fnWinballFileMods(WORD wInstall, LPSTR lpszWin, LPSTR lpszSys)
{
	WORD	wRetCode = 0;
	BYTE	szSysIni[MAXPATHLEN];
	BYTE	szSetupInf[MAXPATHLEN];

	/* setup SYSTEM.INI file Name */
	_fstrcpy(szSysIni, lpszWin);
	_fstrcat(szSysIni, SYS_INI);

	/* Setup SETUP.INF file name */
	_fstrcpy(szSetupInf, lpszSys);
	_fstrcat(szSetupInf, SETUP_INF);

	fnStart386Edit(szSysIni);

	/* Do the Redir related File Mods */
	if ((!wRetCode) && (wInstall & SN_ADD_REDIR))
	{
		fnRedirFileMods(szSetupInf, lpszWin);
	}

	/* Do the Transport related File Mods */
	if ((!wRetCode) && (wInstall & SN_ADD_TRANSPORT))
	{
	}

	/* Do the Server related File Mods */
	if ((!wRetCode) && (wInstall & SN_ADD_SERVER))
	{
		fnServerFileMods(szSetupInf, lpszWin);
	}

	fnEnd386Edit(szSysIni);

	return(wRetCode);
}

WORD NEAR cdecl fnRedirFileMods(LPSTR lpszInfFile, LPSTR lpszWin)
{
	WORD	wRetCode = 0;
	BYTE	szSectionBuffer[READ_BUFFER_SIZE];
	BYTE	szLineBuffer[MAX_INF_LINE_LEN];
	LPSTR	alpTags[MAX_NUM_PROFS];
	LPSTR	alpFields[NUM_REDIR_MOD_FIELDS];
	WORD	wNumTags;
	WORD	wNumFields;
	WORD	i;
	BYTE	szNewLine[MAXPATHLEN];	//BUGBUG Use a better define
	BYTE	szFileName[MAXPATHLEN];

	/* Get Section and Tokenize */
	wNumTags = fnGetSectionAndTok(	REDIR_MOD_SECT, szSectionBuffer, 
									READ_BUFFER_SIZE, alpTags, MAX_NUM_PROFS,
									lpszInfFile);

	/* For each label, make the appropriate mods */
	for (i=0; i <wNumTags; i++)
	{
		wNumFields = fnGetProfileAndTok(REDIR_MOD_SECT, alpTags[i], 
										szLineBuffer, MAX_INF_LINE_LEN, 
										alpFields, NUM_REDIR_MOD_FIELDS,
										lpszInfFile);

		if (wNumFields != NUM_REDIR_MOD_FIELDS)
			return(SNERR_M_TOOFEWREDIRFIELDS);

		/* If the mod line is non-unique, use fnAdd386Edit, else use
		 * WritePrivateProfileString.
		 */
		if ((_fstricmp(alpFields[0], SYS_INI)) ||
			(_fstricmp(alpFields[1], "386Enh"))||
			(_fstricmp(alpFields[2], "device")))
		{
			wsprintf(szFileName, ROOT_FILE_FMT, lpszWin, alpFields[0]);
			WritePrivateProfileString(alpFields[1], alpFields[2], alpFields[3],
										szFileName);
		} else {
			wsprintf(szNewLine, "%s=%s", alpFields[2], alpFields[3]);
			fnAdd386Edit(szNewLine);
		}

		if (wRetCode)
			break;
	}

	return(wRetCode);
}

WORD NEAR cdecl fnServerFileMods(LPSTR lpszInfFile, LPSTR lpszWin)
{
	WORD	wRetCode = 0;
	BYTE	szSectionBuffer[READ_BUFFER_SIZE];
	BYTE	szLineBuffer[MAX_INF_LINE_LEN];
	LPSTR	alpTags[MAX_NUM_PROFS];
	LPSTR	alpFields[NUM_SERVER_MOD_FIELDS];
	WORD	wNumTags;
	WORD	wNumFields;
	WORD	i;
	BYTE	szNewLine[MAXPATHLEN];	//BUGBUG Use a better define
	BYTE	szFileName[MAXPATHLEN];

	/* Get Section and Tokenize */
	wNumTags = fnGetSectionAndTok(	SERVER_MOD_SECT, szSectionBuffer, 
									READ_BUFFER_SIZE, alpTags, MAX_NUM_PROFS,
									lpszInfFile);

	/* For each label, make the appropriate mods */
	for (i=0; i <wNumTags; i++)
	{
		wNumFields = fnGetProfileAndTok(SERVER_MOD_SECT, alpTags[i], 
										szLineBuffer, MAX_INF_LINE_LEN, 
										alpFields, NUM_SERVER_MOD_FIELDS,
										lpszInfFile);

		if (wNumFields != NUM_SERVER_MOD_FIELDS)
			return(SNERR_M_TOOFEWSERVERFIELDS);

		/* If the mod line is non-unique, use fnAdd386Edit, else use
		 * WritePrivateProfileString.
		 */
		if ((_fstricmp(alpFields[0], SYS_INI)) ||
			(_fstricmp(alpFields[1], "386Enh"))||
			(_fstricmp(alpFields[2], "device")))
		{
			wsprintf(szFileName, ROOT_FILE_FMT, lpszWin, alpFields[0]);
			WritePrivateProfileString(alpFields[1], alpFields[2], alpFields[3],
										szFileName);
		} else {
			wsprintf(szNewLine, "%s=%s", alpFields[2], alpFields[3]);
			fnAdd386Edit(szNewLine);
		}

		if (wRetCode)
			break;
	}

	return(wRetCode);
}
