//---------------------------------------------------------------------------//
// Filename:	textbin.c               
//									    
// This file contains the routines to convert from text to binary.
//	   
// Created: 7/19/90 t-davema
// Compiler: Microsoft C5.1
//	
//---------------------------------------------------------------------------//


#include "cvt.h"
#include <ctype.h>

extern int vwCurOffset;


//---------------------------------------------------------------------------//
// TextToBin: This function converts the text files that were created with
//		the File Filter program back to their original binary formats.
//		Return:  TRUE - everything worked   FALSE - could not open the files.
//---------------------------------------------------------------------------//

BOOL TextToBin (szControlFile, szAsciiFile, szBinaryFile)
char	*szControlFile;
char	*szAsciiFile;
char	*szBinaryFile;
{
	FILE	*fopen ();
	char	szzBuffer [MAX_LINE];
	FILE	*fpAscii;
	FILE	*fpBinary;
	PHASH	pheT;

	if (ReadSomeControl (szControlFile) == FALSE)
		return (FALSE);

	// Read linked list of include files.
	if (pheT = GetHashEntry ("_INCLUDE"))
		while (pheT = pheT->pvPointer)
			ReadIncludeFile (pheT->szName);

	// Take care of assigning any action dependencies.
	if (pheT = GetHashEntry ("_ACTION"))
		while (pheT = pheT->pheDepends)
			LinkAction (pheT);

	if ((fpAscii = my_fopen (szAsciiFile, "rb")) == NULL)
		{
		ErrorMsg ("TextToBin: Cannot Open Ascii File", FATAL);
		return (FALSE);
		}

	if ((fpBinary = fopen (szBinaryFile, "wb")) == NULL)
		{
		ErrorMsg ("TextToBin: Cannot Open Binary File", FATAL);
		return (FALSE);
		}

	vwCurOffset = 0;

	TextBinAction (fpAscii, fpBinary, "ACT_FIRST_CALL", NULL, 0, NULL, 0);

	*szzBuffer = '\0';
	ReadText (fpAscii, fpBinary, szzBuffer, NULL);

	TextBinAction (fpAscii, fpBinary, "ACT_LAST_CALL", NULL, 0, NULL, 0);

	fclose (fpAscii);
	fclose (fpBinary);
	return (TRUE);
}




//---------------------------------------------------------------------------//
//---------------------------------------------------------------------------//

BOOL ReadSomeControl (szFileName)
char 	*szFileName;
{
	char 	szzBuffer [MAX_LINE];		// SZZ: Double zero terminated string.
	char	chLimit = 1;
	FILE 	*fp;


	if ((fp = my_fopen (szFileName, "rb")) == NULL)		// Open control file.
		{
		sprintf (szzBuffer, "ReadSomeControl: Cannot Open Control File [%s]",
				szFileName);
		ErrorMsg (szzBuffer, FATAL);			// Fatal error exit.
		return (FALSE);
		}

	if (!FGrepString (fp, "#", NULL, NULL, NULL))	// Find first directive.
		{
		sprintf (szzBuffer, "ReadControlFile: Cannot Find '#' In File [%s]",
				szFileName);
		fclose (fp);
		ErrorMsg (szzBuffer, FATAL);			// Fatal error exit.
		return (FALSE);
		}

	// Get first directive encountered and store it in szzBuffer.
	while (chLimit)
		{
		ReadUnit (fp, szzBuffer, MAX_LINE, " \n\r\t", &chLimit, NULL);

		if (!strcmp (szzBuffer, "args"))
			CheckArgs (fp, szzBuffer);			// Check the #args section.

		else if (!strcmp (szzBuffer, "variable"))
			CheckVariable (fp, szzBuffer);		// Check the #define section.

		else if (!strcmp (szzBuffer, "define"))
			CheckDefine (fp, szzBuffer);		// Check the #define section.

		else if (!strcmp (szzBuffer, "typedef"))
			CheckTypeDef (fp, szzBuffer);		// Check the #typedef section.

		else if (!strcmp (szzBuffer, "struct"))
			CheckStruct (fp, szzBuffer);		// Check the #struct section.

		else if (!strcmp (szzBuffer, "flags"))
			CheckFlags (fp, szzBuffer);			// Check the #flags section.

		else if (!strcmp (szzBuffer, "action"))
			CheckAction (fp, szzBuffer);		// Check the #action section.

		else if (!strcmp (szzBuffer, "include"))
			CheckInclude (fp, szzBuffer);		// Check the #include section.

		else if (!strcmp (szzBuffer, "control"))
			FGrepString (fp, "#", NULL, NULL, NULL);

		else if (!strcmp (szzBuffer, "end"))
			{
			fclose (fp);
			return (TRUE);
			}

		else 
			{
			fclose (fp);
			sprintf (szError, "ReadControlFile: Unknown Directive \"%s\"",
					szzBuffer);
			ErrorMsg (szError, FATAL);
			return (FALSE);
			}
		}

	ErrorMsg ("ReadControlFile: Unexpected EOF Encountered.", NON_FATAL);

	fclose (fp);

	return (FALSE);
}




//---------------------------------------------------------------------------//
// ReadText: Read the text file and parse the data.
//---------------------------------------------------------------------------//

BOOL ReadText (fpSrc, fpDest, szzBuffer, paiAction)
FILE		*fpSrc;
FILE		*fpDest;
char		*szzBuffer;
PACT_INFO	paiAction;
{
	ACT_INFO	aiCurStruct;
	static BYTE	chFlagData [SMALL_LINE];
	static BYTE	chData [SMALL_LINE];
	static char	szTyString [MED_LINE];
	PHASH		pheStruct = NULL;
	PHASH		pheT = NULL;
	static int	wOffset = 0;
	static int	wSavOff = 0;
	static int	wReadOffset;
	static int	wMargin = 0;
	BYTE		fActStruct = 0;
	char		chLimit;		// Limiting character.
	char		*szT;
	int			wT;
	BYTE		fType;
	int			wWidth;

	if (*szzBuffer)
		{
		pheStruct = GetHashEntry (szzBuffer);

		pheStruct = TrueType (pheStruct);
		}

	if ((pheStruct && pheStruct->pheDepends) || !paiAction)
		{
		fActStruct = 1;
		paiAction = &aiCurStruct;
		}

	paiAction->pheStruct = pheStruct;

	if (fActStruct)
		{
		paiAction->wOffsetStart = vwCurOffset;
		paiAction->pheAction = pheStruct ? pheStruct->pheDepends : NULL;

		if (pheStruct && pheStruct->pheDepends)
			paiAction->wOffsetMatch = vwCurOffset +
					(int)paiAction->pheAction->lValue;
		}

	do
		{
		if (!ReadTWord (fpSrc, szzBuffer, MAX_LINE))
			return (FALSE);

		if (*szzBuffer == '}')
			return (TRUE);

		if (!isxdigit (*szzBuffer))
			{
			if (!strcmp (szzBuffer, "struct") || !strcmp (szzBuffer, "union"))
				{
				if (!ReadTWord (fpSrc, szzBuffer, MAX_LINE))
					return (FALSE);

				GetToNewLine (fpSrc);

				if (!ReadText (fpSrc, fpDest, szzBuffer, paiAction))
					return (FALSE);
				}
			continue;
			}


		if (strlen (szzBuffer) % 4)
			sscanf (szzBuffer, "%d", &wReadOffset);
		else
			sscanf (szzBuffer, "%x", &wReadOffset);

		// Get the next line.
		*ReadUnit (fpSrc, szzBuffer, MAX_LINE, "=;", &chLimit, NULL) = '\0';

		if (chLimit != '=')
			{
			continue;
			}

		fType = GetTypeFlag (szzBuffer);

		strncpy (szTyString, szzBuffer, MED_LINE - 1);

		wWidth = TypeSize (fType);

		if (!vpgfOpts->bitPacked && (wWidth > 1) && (wOffset % 2))
			{
			wOffset++;
			vwCurOffset++;
			fputc (0, fpDest);
			}

		do 
			{
			ReadUnit (fpSrc, szzBuffer, MAX_LINE, " \t\n\r(;", &chLimit, NULL);

			if ((chLimit == ';') && !*szzBuffer)
				break;

			if (wReadOffset != (wOffset + wMargin))
				{
				if (wReadOffset && wSavOff)
					{
					ErrorMsg ("ReadText: Offset Address Does Not Match.",
							NON_FATAL);
					}
				else
					{
					wOffset = wReadOffset;
					wMargin = 0;
					}
				wMargin = wReadOffset - wOffset;
				}

			if (chLimit == '(')
				{
				ReadUnit (fpSrc, szzBuffer, MAX_LINE, ");", &chLimit, NULL);
				if (!vpgfOpts->bitFlags)
					continue;

				if (vpgfOpts->bitDecimal)
					sprintf (szzBuffer, "%ld", GetValue (szzBuffer, 0));
				else
					sprintf (szzBuffer, "%lx", GetValue (szzBuffer, 0));
				ReadValue (chFlagData, szzBuffer, fType);

				if (memcmp (chFlagData, chData, wWidth))
					{
					ErrorMsg ("ReadText: Flag Value Overrides Decimal Value.",
						NON_FATAL);
					wOffset -= wWidth;
					vwCurOffset -= wWidth;
					fseek (fpDest, (long)(wWidth * -1), SEEK_CUR);
					memcpy (chData, chFlagData, wWidth);
					}
				else
					continue;
				}
			else
				{
				ReadValue (chData, szzBuffer, fType);
				}

			if (paiAction->pheAction && (paiAction->wOffsetMatch ==
					vwCurOffset))
				{
				if (TextBinAction (fpSrc, fpDest, paiAction->pheAction->szName,
						paiAction->pheStruct, vwCurOffset, szzBuffer, fType))
					{
					fwrite (chData, wWidth, 1, fpDest);
					}
				if (paiAction->pheAction = paiAction->pheAction->pvPointer)
					paiAction->wOffsetMatch = paiAction->wOffsetStart +
							(int)paiAction->pheAction->lValue;
				}
			else if ((pheT = GetHashEntry (szTyString)) && pheT->pvPointer)
				{
				pheT = pheT->pvPointer;
				if (TextBinAction (fpSrc, fpDest, pheT->szName,
						paiAction->pheStruct, vwCurOffset, szzBuffer, fType))
					{
					fwrite (chData, wWidth, 1, fpDest);
					}
				}
			else
				{
				fwrite (chData, wWidth, 1, fpDest);
				}

			wSavOff = wOffset;
			wOffset += wWidth;
			vwCurOffset += wWidth;
			wReadOffset += wWidth;

			if (chLimit == ';')
				break;

			} while (chLimit);

			if (!chLimit)
				ErrorMsg ("ReadText: Unexpected EOF Enountered.", NON_FATAL);

		} while (chLimit && GetToNewLine (fpSrc));

	return (FALSE);
}


BOOL GetToNewLine (fp)
FILE	*fp;
{
	int wT;

	while ((wT = my_fgetc (fp)) != '\n')
		if (wT == EOF)
			return (FALSE);

	return (TRUE);
}

