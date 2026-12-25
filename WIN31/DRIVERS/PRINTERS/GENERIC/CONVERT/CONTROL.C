//---------------------------------------------------------------------------//
// Filename:	control.c               
//									    
//		This file contains routines for reading and parsing the control file.
//	   
// Created: 7/2/90 t-davema
// Compiler: Microsoft C5.1
//	
//---------------------------------------------------------------------------//

#include "cvt.h"
#include <ctype.h>


//---------------------------------------------------------------------------//
// ReadControlFile: This function is the master control for reading the 
//		control file.  It calls seven Check functions in turn.  The current
//		directive is passed in the szzBuffer variable.  Each function checks
//		if the directive matches the one it is expecting, if it is then it
//		operates on the file until it finds the next directive, which is 
//		restored in szzBuffer.  The functions will report a non-fatal error
//		if either the #struct of #control directives are not present.
//		Return: Boolean value TRUE - The file was opened and contained a 
//			# sign.  FALSE - The file could not be opened or contained no
//			directives.
//---------------------------------------------------------------------------//

BOOL ReadControlFile (szFileName)
char 	*szFileName;
{
	char 	szzBuffer [MAX_LINE];		// SZZ: Double zero terminated string.
	char	chLimit = 1;
	FILE 	*fp;


	if ((fp = my_fopen (szFileName, "rb")) == NULL)		// Open control file.
		{
		sprintf (szzBuffer, "ReadControlFile: Cannot Open Control File [%s]",
				szFileName);
		ErrorMsg (szzBuffer, FATAL);			// Fatal error exit.
		return (FALSE);
		}

	if (!FGrepString (fp, "#", NULL, NULL, NULL)) 		// Find first directive.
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
		ReadUnit (fp, szzBuffer, MAX_LINE, "\n", &chLimit, NULL);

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

	ErrorMsg ("ReadControlFile: Did Not Reach EOF As Expected", NON_FATAL);

	fclose (fp);

	return (FALSE);
}




//---------------------------------------------------------------------------//
// CheckArgs: Parse the #args section of the control file.
//---------------------------------------------------------------------------//

void CheckArgs (fp, szzBuffer)
FILE	*fp;
char	*szzBuffer;		// Should hold last read in directive.
{
	// Read arguments one text word at a time and pass it to ParseOption.
	// ReadTWord will return FALSE when it encounters a '#'
	while (ReadTWord (fp, szzBuffer, MAX_LINE))
		ParseOption (szzBuffer);

}




//---------------------------------------------------------------------------//
// CheckVariable: Parse the #variable section of the control file.
//---------------------------------------------------------------------------//

void CheckVariable (fp, szzBuffer)
FILE	*fp;
char	*szzBuffer;		// Should hold last read in directive.
{
	char	chLimit;		// Limiting character.
	char	*szT;

	do
		{
		// Get the next line.
		ReadUnit (fp, szzBuffer, MAX_LINE, "\n#", &chLimit, NULL);

		// Was next directive encountered.
		if (chLimit == '#')
			break;

		// Get to what the define is being set to.
		szT = NextArg (szzBuffer);

		// If *szT == '\0' then HFF_VALSET will be zero.
		if(*szzBuffer)
			MakeHashEntry (szzBuffer, HF_DEFINE | HFF_VARIABLE, 0, szT, NULL,
					NULL);

		} while (chLimit);  	// chLimit is zero on EOF.

}




//---------------------------------------------------------------------------//
// CheckDefine: Parse the #define section of the control file.
//---------------------------------------------------------------------------//

void CheckDefine (fp, szzBuffer)
FILE	*fp;
char	*szzBuffer;		// Should hold last read in directive.
{
	char	chLimit;		// Limiting character.
	PHASH	pheT;
	char	*szT;

	do
		{
		// Get the next line.
		ReadUnit (fp, szzBuffer, MAX_LINE, "\n#", &chLimit, NULL);

		// Was next directive encountered.
		if (chLimit == '#')
			break;

		// Get to what the define is being set to.
		szT = NextArg (szzBuffer);

		if(*szzBuffer)
			{
			pheT = MakeHashEntry (szzBuffer, HF_DEFINE, 0, NULL, NULL, NULL);
			if (*szT && pheT)
				{
				pheT->lValue = GetValue (szT, 0);
				pheT->fHFlag |= HFF_EVALUATED | HFF_PARSED;
				}
			}

		} while (chLimit);  	// chLimit is zero on EOF.

}




//---------------------------------------------------------------------------//
// CheckFlags: Parse the #flags section of the control file.
//---------------------------------------------------------------------------//

void CheckFlags (fp, szzBuffer)
FILE	*fp;
char	*szzBuffer;		// Should hold last read in directive.
{
	PHASH	pheDefine = NULL;	// Pointer to the define entry.
	char	chLimit;			// Limiting character.
	PHASH	pheFirst = NULL;
	PHASH	pheSav = NULL;				// Save the hash entry here.
	char	*szT;
	char	*szSav;


	do
		{
		// Read next line.
		ReadUnit (fp, szzBuffer, MAX_LINE, "\n:#", &chLimit, NULL);

		if (!*szzBuffer)
			continue;

		// It is a variable with dependent flags.
		if (chLimit == ':')
			{
			szT = szzBuffer;

			// Concatenate element name.
			szT = NextArg (szT);
			while (*szT)
				{
				szSav = szT;
				szT = NextArg (szT);
				strcat (szzBuffer, szSav);
				}

			// The entry will only be made if it doesn't exist.
			pheDefine = MakeHashEntry (szzBuffer, 0, 0, NULL, NULL, NULL);

			if (pheFirst)
				pheSav->pheDepends = pheDefine;	// Link with pheDepends.
			else 
				pheFirst = pheDefine;			// Save first entry.
			}
		else
			{
			if (*szzBuffer)
				{
				szT = NextArg (szzBuffer);
				pheDefine = MakeHashEntry (szzBuffer, HF_DEFINE, 0, NULL, NULL,
						NULL);
				if (*szT && pheDefine)
					{
					pheDefine->lValue = GetValue (szT, 0);
					pheDefine->fHFlag |= HFF_EVALUATED | HFF_PARSED;
					}
				}

			// If this is the first dependent then link all headers to it.
			if (pheFirst)
				do
					{
					// Link all headers with first entry.
					pheSav = pheFirst->pheDepends;
					pheFirst->pheDepends = pheDefine;

					} while (pheFirst = pheSav);
			else
				pheSav->pvPointer = pheDefine;
			}

		pheSav = pheDefine;

		} while (chLimit && (chLimit != '#'));
}




//---------------------------------------------------------------------------//
// CheckActions: Parse the #action section of the control file.
//---------------------------------------------------------------------------//

void CheckAction (fp, szzBuffer)
FILE	*fp;
char	*szzBuffer;		// Should hold last read in directive.
{
	PHASH	pheAction;
	char	chLimit;			// Limiting character.
	PHASH	pheSav;

	// Create a marker entry to start linked list from.
	pheSav = MakeHashEntry ("_ACTION", 0, 0, NULL, NULL, NULL);

	do
		{
		// Read next line.
		ReadUnit (fp, szzBuffer, MAX_LINE, "\n:#", &chLimit, NULL);

		if (!*szzBuffer || chLimit == '#')
			continue;

		if (chLimit != ':')
			{
			ErrorMsg ("CheckActions: Each Action Must Have One Marker And"
					" One Flag.", NON_FATAL);
			continue;
			}

		if ((pheAction = AllocateHash ()) == NULL)
			return;

		if (*szzBuffer == '(' && !strcmp (szzBuffer + 2, "type"))
			{
			strcpy (szzBuffer, szzBuffer + 9);
			szzBuffer [strlen (szzBuffer) + 1] = '\0';
			pheAction->fType = 1;
			}

		SetHashValues (pheAction, NULL, 0, 0, NULL, szzBuffer, NULL);

		ReadUnit (fp, szzBuffer, MAX_LINE, " \t\r\n:#", &chLimit, NULL);

		if (chLimit == ':')
			{
			ErrorMsg ("CheckActions: Each Action Can Only Have One Marker.",
					NON_FATAL);
			continue;
			}

		SetHashValues (pheAction, szzBuffer, 0, 0, NULL, NULL, NULL);

		pheSav->pheDepends = pheAction;	// Link with pheDepends.

		pheSav = pheAction;

		} while (chLimit && (chLimit != '#'));
}




//---------------------------------------------------------------------------//
// CheckTypeDef: Parse the #typedef section of the control file.
//---------------------------------------------------------------------------//

void CheckTypeDef (fp, szzBuffer)
FILE	*fp;
char	*szzBuffer;		// Should hold last read in directive.
{
	PHASH	pheTypeDef = NULL;	// Hash pointer to typedef entry.
	char	chLimit;			// Limiting character.
	char	*szT;				// Temporary string pointer.


	do
		{
		// Read next line.  szT should be typedef name.
		szT = ReadUnit (fp, szzBuffer, MAX_LINE, "\n#", &chLimit, NULL);

		// Make entry under typedef name.
		if (*szzBuffer)
			pheTypeDef = MakeHashEntry (szT, HF_TYPEDEF, 0, NULL, NULL,
					NULL);

		*szT = '\0';	// Double terminates typedef definition.

		// If there is a definition then it will set it.
		if (pheTypeDef && *szzBuffer)
			SetHashValues (pheTypeDef, NULL, HF_TYPEDEF | HFF_PARSED, 0, NULL,
					szzBuffer, NULL);

		} while (chLimit && (chLimit != '#'));
}




//---------------------------------------------------------------------------//
// CheckStruct: Parse the #struct section of the control file.
//---------------------------------------------------------------------------//

void CheckStruct (fp, szzBuffer)
FILE	*fp;
char	*szzBuffer;		// Should hold last read in directive.
{
	BYTE	fT = 0;				// Temporary type flag.

	// Read in one text word at a time until a '#' is reached.
	while (ReadTWord (fp, szzBuffer, MAX_LINE))
		{

		// Allow for typedefs in control file.
		if (!strcmp (szzBuffer, "typedef"))
			{
			fT = PROC_TYPEDEF;
			continue;
			}

		// If the word is not 'struct' or 'union' then make an entry.
		if (strcmp (szzBuffer, "struct") && strcmp (szzBuffer, "union"))
			{
			MakeHashEntry (szzBuffer, HF_STRUCTURE, TF_STRUCTURE, NULL,
					NULL, NULL);
			}
		else
			{
			// Word was struct or union, parse it with ParseStUn ();
			ParseStUn (fp, NULL, strcmp (szzBuffer, "struct") ? HF_UNION :
					HF_STRUCTURE, PROCESS_ANY | fT);
			}
		}
}




//---------------------------------------------------------------------------//
// CheckInclude: Parse the #include section of the control file.
//---------------------------------------------------------------------------//

void CheckInclude (fp, szzBuffer)
FILE	*fp;
char	*szzBuffer;		// Should hold last read in directive.
{
	PHASH	pheInclude;			// Hash pointer for the include entry.
	PHASH	pheSav;				// Hash pointer to link the list.


	// Create a marker entry to start linked list from.
	pheSav = MakeHashEntry ("_INCLUDE", 0, 0, NULL, NULL, NULL);

	// Read text word to get path names and file names.
	while (ReadTWord (fp, szzBuffer, MAX_LINE))
		{
		if (!*szzBuffer)
			continue;

		// Allocate entry for storage of the path name.
		pheInclude = AllocateHash ();

		SetHashValues (pheInclude, szzBuffer, 0, 0, NULL, NULL, NULL);

		// Link the list using pvPointer.
		if (pheSav)
			pheSav->pvPointer = pheInclude;

		pheSav = pheInclude;
		}
}



//---------------------------------------------------------------------------//
// CheckControl: Parse the #control section of the control file.
//---------------------------------------------------------------------------//

PHASH CheckControl (fp)
FILE	*fp;
{
	static char		szzString [MAX_LINE / 2];
	static char		szzValue [MAX_LINE / 2];
	static char		szBuff [MAX_LINE / 4];
	static char		szName [MAX_LINE / 4];
	static HASH 	heControl;
	char			chLimit;			// Limiting character.
	char			*szT;				// Temporary string pointer.

	memset (&heControl, 0, sizeof (HASH));

	// Read up to '(' should be command name.
	ReadUnit (fp, szBuff, MAX_LINE / 4, "{}(=#", &chLimit, NULL);

	if (chLimit == '#' || !chLimit)
		return (NULL);

	if (chLimit == '}')
		return (NULL);

	if (!strcmp (szBuff, "else") && !strcmp (szBuff + 5, "if"))
		strcpy (szBuff, "elseif");

	if (*szBuff)
		{
		// Set szName.
		heControl.pvPointer = szBuff;

		if (!strcmp (szBuff, "if") || !strcmp (szBuff, "while") ||
				!strcmp (szBuff, "else") || !strcmp (szBuff, "_END")
				|| !strcmp (szBuff, "elseif"))
			{
			if (strcmp (szBuff, "_END"))
				{

				// Read evaluation string.
				if (chLimit != '{')
					ReadUnit (fp, szzValue, MAX_LINE / 2, "{#", &chLimit,
							NULL);

				// Kill close parenthesis if present.
				if (*(szT = &szzValue [SzzLen (szzValue) - 1]) == ')')
					*szT = '\0';

				// Set szzValue to the evaluation string.
				heControl.szzValue = szzValue;
				}

			}
		else
			{
			// Read variable name.
			ReadUnit (fp, szzString, MAX_LINE / 2, ",", &chLimit, NULL);

			// Set szzString.
			if (!strcmp (szzString, "NULL"))
				heControl.szzString = NULL;
			else
				heControl.szzString = szzString;

			// Read one word until a quote or space or comma is reached.
			ReadUnit (fp, szName, MAX_LINE / 4, " \",", &chLimit, NULL);

			// If a quote was found then read to the closing quote.
			if (chLimit == '\"')
				{
				szT = szName;
				while ((chLimit = my_fgetc (fp)) != EOF)
					{
					if (chLimit == '\"' || chLimit == ',')
						break;
					*szT++ = chLimit;
					}
				*szT = '\0';
				}

			// Set szName to the read name.
			if (!strcmp (szName, "NULL"))
				heControl.szName = NULL;
			else
				heControl.szName = szName;

			if (chLimit != ',')
				ReadUnit (fp, szzValue, MAX_LINE / 2, ",", &chLimit, NULL);

			// Read value.
			ReadUnit (fp, szzValue, MAX_LINE / 2, ";#", &chLimit, NULL);

			// Kill close parenthesis if present.
			if (*(szT = &szzValue [SzzLen (szzValue) - 1]) == ')')
				*szT = '\0';

			// Set szzValue.
			if (!strcmp (szzValue, "NULL"))
				heControl.szzValue = NULL;
			else
				heControl.szzValue = szzValue;
			}
		return (&heControl);
		}
}
