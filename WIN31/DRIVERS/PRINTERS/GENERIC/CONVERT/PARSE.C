//---------------------------------------------------------------------------//
// Filename:	parse.c               
//									    
//		This file contains routines to parse command line arguments and 
//			environment variables.  Also present are the routines needed to 
//			parse defines, typedefines and structures from header files.
//	   
// Created: 7/2/90 t-davema
// Compiler: Microsoft C5.1
//	
//---------------------------------------------------------------------------//

#include "cvt.h"
#include <ctype.h>

#define LIMIT_SET 		"[])'%&|+-/:;<>=^~"	// Special characters.

#define OP_KLUDGE				'K'

#define ENV_INC_VAR				"INCLUDE"
#define OP_OPTION				'-'
#define OP_CONTROL_FILE			'C'
#define OP_BINARY_FILE			'B'
#define OP_ASCII_FILE			'A'
#define OP_TEXT_TO_BIN			'T'
#define OP_INCLUDE				'I'
#define OP_DECIMAL				'D'
#define OP_FLAGS				'F'
#define OP_VERBOSE				'V'
#define OP_LARGE_MODEL			'L'
#define OP_PACKED_ST			'P'

extern int vwOldFormat;



//---------------------------------------------------------------------------//
// ParseCommand: This function is meant to take the command line arguments
//		and pass them to ParseOption () one at a time.  The arguments are 
//		the same as would be passed to main ().
//---------------------------------------------------------------------------//

void ParseCommand (wArgc, rgszArgv)
int			wArgc;				// Count of arguments.
char 		*rgszArgv [];		// Pointer to an array of arguments.
{
	while (wArgc--)
		ParseOption (*rgszArgv++);
}




//---------------------------------------------------------------------------//
// ParseEnvironment: This function is ment to take the environment variables
//		which are passed to main and search for the INCLUDE variable.  If 
//		this variable is found calls to ParseOption are made for each include
//		path.
//---------------------------------------------------------------------------//

void ParseEnvironment (rgszArge)
char	*rgszArge [];			// arge variable from main ().
{
	char	*strchr ();
	char	szString [MAX_LINE];	// Used to form the correct option string.
	char	*szSav;					// Save a pointer to the next argument.
	char	*szT;
	int		wT;

	// Parse the arge expression to find the environment include paths.
	for (wT = 0; rgszArge [wT]; wT++)
		{
		if (!strncmp (rgszArge [wT], ENV_INC_VAR, 7) &&
				(szT = strchr (rgszArge [wT], '=')))
			{
			do 
				{
				while (isspace (*(++szT)))
					;
				if (szSav = strchr (szT, ';'))
					*szSav = 0;
				sprintf (szString, "%c%c%s", OP_OPTION, OP_INCLUDE, szT);
				ParseOption (szString);

				} while (szT = szSav);
			}
		}
}



//---------------------------------------------------------------------------//
// ParseOption: This function operates on one option at a time.  It parses
//		the option and sets the given option structure appropriately.
//		This function supports more than one option in a row with a single
//		option specifier. (ex. -abc is equiv. to -a -b -c).
//---------------------------------------------------------------------------//

void ParseOption (szOption)
char		*szOption;			// One option.
{
	if (isspace (*szOption))		// Do not parse empty option.
		return;

	if (*szOption == OP_OPTION)		// Was option specifier found.
		{
		szOption++;

		while (*szOption++)			// Parse one character at a time.
			{
			switch (toupper (*(szOption - 1)))		// Not case sensitive.
				{
case OP_KLUDGE:
vwOldFormat = 1;
break;
				case OP_CONTROL_FILE:
					if (!*vpgfOpts->szControlFile)
						{
						strcpy (vpgfOpts->szControlFile, szOption);
						}
					else
						{
						// Error if the file name already exists.
						sprintf (szError, "ParseOption: Control Argument "
								"Exists: %s Ignoring Second: %s",
								vpgfOpts->szControlFile, szOption);
						ErrorMsg (szError, NON_FATAL);
						}

					*szOption = '\0';	// Terminate so that it stops parsing.
					break;

				case OP_BINARY_FILE:
					if (!*vpgfOpts->szBinaryFile)
						{
						strcpy (vpgfOpts->szBinaryFile, szOption);
						}
					else
						{
						// Error if the file name already exists.
						sprintf (szError, "ParseOption: Source Argument "
								"Exists: %s Ignoring Second: %s",
								vpgfOpts->szBinaryFile, szOption);
						ErrorMsg (szError, NON_FATAL);
						}

					*szOption = '\0';	// Terminate so that it stops parsing.
					break;

				case OP_ASCII_FILE:
					if (!*vpgfOpts->szAsciiFile)
						{
						strcpy (vpgfOpts->szAsciiFile, szOption);
						}
					else
						{
						// Error if the file name already exists.
						sprintf (szError, "ParseOption: Destination Argument "
								"Exists: %s Ignoring Second: %s",
								vpgfOpts->szAsciiFile, szOption);
						ErrorMsg (szError, NON_FATAL);
						}

					*szOption = '\0';	// Terminate so that it stops parsing.
					break;

				case OP_INCLUDE:

					// Check if we have reached the max number of paths.
					if (vpgfOpts->sIncludeNum >= MAX_INC_PATH)
						{
						sprintf (szError, "ParseOption: Too Many Include "
								"Paths: %s Will Not Be Included.", szOption);
						ErrorMsg (szError, NON_FATAL);
						break;
						}

					vpgfOpts->rgszIncludePaths [vpgfOpts->sIncludeNum++] = 
							szReAlloc (NULL, szOption);
					*szOption = '\0';	// Terminate so that it stops parsing.
					break;

				case OP_TEXT_TO_BIN:
					vpgfOpts->bitTextBin = 1;
					break;

				case OP_DECIMAL:
					vpgfOpts->bitDecimal = 1;
					break;

				case OP_FLAGS:
					vpgfOpts->bitFlags = 1;
					break;

				case OP_VERBOSE:
					vpgfOpts->bitVerbose = 1;
					break;

				case OP_LARGE_MODEL:
					vpgfOpts->bitLarge = 1;
					break;

				case OP_PACKED_ST:
					vpgfOpts->bitPacked = 1;
					break;

				default:
					sprintf (szError, "ParseOption: Unknown Option: -%c", 
							*(szOption - 1));
					ErrorMsg (szError, NON_FATAL);
					Usage (NULL);
					exit (1);
				}
			}
		}
	else
		{
		// Unlabeled arguments will be set to Control, Source, and Dest files.
		if (!*vpgfOpts->szControlFile)
			{
			strcpy (vpgfOpts->szControlFile, szOption);
			}
		else if (!*vpgfOpts->szBinaryFile)
			{
			strcpy (vpgfOpts->szBinaryFile, szOption);
			}
		else if (!*vpgfOpts->szAsciiFile)
			{
			strcpy (vpgfOpts->szAsciiFile, szOption);
			}
		else
			{
			sprintf (szError, "ParseOption: Too Many UnMarked Arguments: \
					%s Ignored", szOption);
			ErrorMsg (szError, NON_FATAL);
			}
		}
}




//---------------------------------------------------------------------------//
// Usage: This function will output the available command line arguments and
//		their proper form.
//---------------------------------------------------------------------------//

void Usage (szProgName)
char	*szProgName;
{
	// If a name was sent then is argv [0] and the actual name of the .EXE
	if (szProgName)
		printf ("Usage: %s ", szProgName);
	else
		printf ("Usage: CVT ");

	printf ("[%c%c", OP_OPTION, OP_TEXT_TO_BIN);
	printf ("%c", OP_DECIMAL);
	printf ("%c", OP_FLAGS);
	printf ("%c", OP_VERBOSE);
	printf ("%c", OP_LARGE_MODEL);
	printf ("%c] ", OP_PACKED_ST);
	printf ("[%c%c]control_file ", OP_OPTION, OP_CONTROL_FILE);
	printf ("[%c%c]binary_file ", OP_OPTION, OP_BINARY_FILE);
	printf ("\n    [%c%c]ascii_file ", OP_OPTION, OP_ASCII_FILE);
	printf ("\n\n");

	printf ("    %c%c                Convert from text to binary.\n",
			OP_OPTION, OP_TEXT_TO_BIN);
	printf ("    %c%c                Write all output values in decimal.\n",
			OP_OPTION, OP_DECIMAL);
	printf ("    %c%c                Output bit flag representation for "
			"element values.\n", OP_OPTION, OP_FLAGS);
	printf ("    %c%c                Output nicely formated text for ASCII "
			"file.\n", OP_OPTION, OP_VERBOSE);
	printf ("    %c%c                Structures are large model. (4 byte "
			"pointers and ints.)\n", OP_OPTION, OP_LARGE_MODEL);
	printf ("    %c%c                Structures are packed. (No holes for "
			"alignment.)\n", OP_OPTION, OP_PACKED_ST);
	printf ("    [%c%c]control_file  Name of the control file to be used.\n",
			OP_OPTION, OP_CONTROL_FILE);
	printf ("    [%c%c]binary_file   Name of the binary file to be used.\n",
			OP_OPTION, OP_BINARY_FILE);
	printf ("    [%c%c]ascii_file    Name of the ASCII file to be used.\n",
			OP_OPTION, OP_ASCII_FILE);
	printf ("\n");

}




//---------------------------------------------------------------------------//
// ReadIncludeFile: This function opens an include file which is located on
//		any one of the include paths.  It reads and parses the file.
//		Return: TRUE - The file was read and parsed  FALSE - Could not find.
//---------------------------------------------------------------------------//

BOOL ReadIncludeFile (szFileName)
char	*szFileName;
{
	char	szPath [MAX_FILE_NAM];		// Full path name of the file.
	FILE	*fp;
	int		iT;

	// Check current path first.
	strcpy (szPath, szFileName);

	// Check all include paths.
	for (iT = 0; access (szPath, 0) && iT < vpgfOpts->sIncludeNum; iT++)
		sprintf(szPath, "%s\\%s", vpgfOpts->rgszIncludePaths [iT], szFileName);

	if ((fp = my_fopen (szPath, "rb")) == NULL)
		{
		sprintf (szError, "ReadIncludeFile: Cannot Open [%s]", szPath);
		ErrorMsg (szError, NON_FATAL);
		return (FALSE);
		}

	while (1)
		{
		switch (FGrepString (fp, "define", "typedef", "struct", "union"))
			{
			case 1:
				ParseDefine (fp);
				break;

			case 2:
				ParseTypeDef (fp, DEFINED_ONLY);
				break;

			case 3:
				ParseStUn (fp, NULL, HF_STRUCTURE, DEFINED_ONLY);
				break;

			case 4:
				ParseStUn (fp, NULL, HF_UNION, DEFINED_ONLY);
				break;

			default:
				fclose (fp);
				return (TRUE);
			}
		}
}




//---------------------------------------------------------------------------//
// ParseDefine: This function is used to parse defines from header files.
//---------------------------------------------------------------------------//

void ParseDefine (fp)
FILE	*fp;
{
	char	szzBuffer [MAX_LINE];		// Buffer to hold unit.
	PHASH	pheDefine;
	char	*szT;						// Temporary string pointer.

	// Get the next line.
	ReadUnit (fp, szzBuffer, MAX_LINE, "\n", NULL, NULL);

	// Get to what the define is being set to.
	szT = NextArg (szzBuffer);

	// If *szT == '\0' then HFF_VALSET will be zero.
	if (*szzBuffer && ValidEntry (szzBuffer))
		{
		pheDefine = GetHashEntry (szzBuffer);
		pheDefine->lValue = GetValue (szT, 0);
		pheDefine->fHFlag |= HFF_EVALUATED | HFF_PARSED;
		}
}




//---------------------------------------------------------------------------//
// ParseTypeDef: This function is used to read typedefines from header files.
//		Since ParseStUn () had to handle typedefs anyway this function just
//		calls ParseStUn () with the PROC_TYPEDEF flag already set.
//---------------------------------------------------------------------------//

void ParseTypeDef (fp, fProcess)
FILE	*fp;
BYTE	fProcess; 			// DEFINED_ONLY or PROCESS_ANY.
{
	ParseStUn (fp, NULL, 0, fProcess | PROC_TYPEDEF);
}




//---------------------------------------------------------------------------//
// ParseStUn: Parse structures and unions.  This function will first determine
//		the name of the structre it has read in and the name of any type 
//		defines for that structre.  If any of these names have been defined
//		in the hash table or the PROCESS_ANY flag has been set then the
//		structure elements will be parsed.
//		Return: Pointer to a temporary hash entry containing the structure 
//			name if the PROC_ELEM flag is set.
//---------------------------------------------------------------------------//

char *ParseStUn (fp, szPrevSt, fStUn, fProcess)
FILE	*fp;
char	*szPrevSt;		// Previous structure name for nesting.
BYTE	fStUn;			// Either HF_STRUCTURE or HF_UNION.
BYTE	fProcess;		// PROCESS_ANY, PROC_TYPEDEF or PROC_ELEM.
{
	char	szStUnName [MAX_LINE];		// Array to hold structure name.
	char	szElemName [MAX_LINE];		// Array to hold element name.
	char	szzBuffer [MAX_LINE];		// Array to hold read in units.
	char	*szzReturn = NULL;			// PHASH to be returned.
	char	chLimit;					// Storage space for limiting char.
	char	*szName;					// The name of the element.
	BOOL	fNeedSt = FALSE;			// Flag to determine if struct needed.
	PHASH	pheDepends;
	PHASH	pheSav = NULL;				// Used for linking structures.
	PHASH	pheT;						// Temporoay hash entry.
	char	*szT;						// Temporary string pointer.
	long	fpos;						// File position storage.
	BYTE	fT;							// Temporary flag.

	// Read first unit, will probably include an open bracket
	ReadUnit (fp, szzBuffer, MAX_LINE, ",;", &chLimit, &fpos);

	// Get the name of the structure.
	fT = GetStUnName (szzBuffer, szPrevSt, szStUnName);
	if (fT)
		fStUn = fT;

	szT = FindName (szzBuffer);

	// If process element then it is an element of another structure.
	// The hash entry must then be returned.
	if (fProcess & PROC_ELEM)
		{

		// Set flag to read in structure.
		fNeedSt = TRUE;

		// Allocate a return buffer for the string found.
		szzReturn = szzReAlloc (NULL, szzBuffer);

		// Error if there is more than one structre name.
		if (chLimit != ';')
			{
			ErrorMsg ("ParseStUn: More Than One Structre Name", NON_FATAL);
			}
		}
	else if (fProcess & PROC_TYPEDEF)
		{

		while (chLimit)
			{

			// If process any or an entry has been made then process.
			if ((fProcess & PROCESS_ANY) || ValidEntry (szT))
				{

				// If need one of the typedefs then process structre.
				fNeedSt = TRUE;

				// Make typedef hash entry.
				pheT = MakeHashEntry (szT, HF_TYPEDEF, 0, NULL, NULL, NULL);
				*szT = '\0';
				pheT->fHFlag |= HFF_PARSED;
				SetHashValues (pheT, NULL, 0, 0, NULL, szzBuffer, NULL);
				}

			// Break when found the last typedef end.
			if (chLimit == ';')
				break;

			// Get next typedef.  The NextArg puts us past the StUnName.
			szT = ReadUnit (fp, NextArg (szzBuffer), MAX_LINE, ",;", &chLimit,
					NULL);
			}
		// Was only a typedef not a struct or union.
		if (!fStUn)
			return (NULL);
		}

	// If we have determined that we need the structure then make an entry.
	if ((fProcess & PROCESS_ANY) || fNeedSt || ValidEntry (szStUnName))
		pheSav = MakeHashEntry (szStUnName, fStUn | HFF_PARSED, fStUn ==
				HF_STRUCTURE ? TF_STRUCTURE : TF_UNION, NULL, NULL, NULL);

	// If curly brackets were found and a structure entry has been made.
	if (fpos && pheSav)
		{
		// Return to character after curly bracket.
		fseek (fp, fpos, SEEK_SET);

		if (chLimit)
			(chLimit = ';');

		while (chLimit)
			{
			// Get the next argument.
			szName = ParseElement (fp, szStUnName, szzBuffer, MAX_LINE,
					&chLimit, szName);

			szT = szName;

			// Check for an array, if so then return pointer to first brace.
			while (*szT)
				if ((*(szT = NextArg (szT)) == '[') || (*szT == ':'))
					break;

			sprintf (szElemName, "%s.%s", szStUnName, szName);
			pheDepends = GetHashEntry (szElemName);

			// Only process if szzBuffer is set.
			if (*szzBuffer)
				{

				pheT = AllocateHash ();

				// If szT points to an array then set HFF_ARRAY.
				if (pheDepends)
					pheT->pheDepends = pheDepends->pheDepends;

				// Set values.  PvPointer points to entire string.
				SetHashValues (pheT, szName, HF_ELEMENT, 0, szT, NULL,
						szzReAlloc (NULL, szzBuffer));

				// Set double zero at name.
				if (szName)
					*szName = '\0';

				SetHashValues (pheT, NULL, 0, 0, NULL, szzBuffer, NULL);

				// If first then link through pvPointer, else pheNextEntry.
				if (strcmp (pheSav->szName, szStUnName))
					pheSav->pheNextEntry = pheT;
				else
					pheSav->pvPointer = pheT;

				pheSav = pheT;
				}
			// End of structure found.
			if (chLimit == '\175')
				{
				// Get to the end of the statement.
				FGrepString (fp, ";", NULL, NULL, NULL);
				break;
				}
			}
		}
	return (szzReturn);
}




//---------------------------------------------------------------------------//
// ParseElement: The routine reads the file and finds the next structre
//		element.  The beginning of the statement is stored in szzBuffer.
//		The element name is stored in szName and if there is an array or
//		bit fields the address is returned.
//		Return: Pointer to szzArray if there is an array or bit fields.
//---------------------------------------------------------------------------//

char *ParseElement (fp, szStUnName, szzBuffer, wSize, pchLimit, szName)
FILE	*fp;
char	*szStUnName;	// Last structure name if this is nested.
int		wSize;			// Size of the buffer remaining for ReadUnit ().
char	*szzBuffer;		// Storage space for unit.
char	*pchLimit;		// Limiting character.
char	*szName;		// Pointer to last name in case a comma was found.
{
	char	*strchr ();
	PHASH	pheT;			// Temporary hash pointer.
	char	*szzSav;		// Used to save value of szzBuffer.
	char	*szzT;			// Temporary szz pointer.
	long	fpos;			// Storage for file position.

	// Save address if szzBuffer.
	szzSav = szzBuffer;

	// If last call terminated in a comma then back up to write over.
	if (*pchLimit == ',')
		szzBuffer = BackToComma (szName);

	// Read one word or stop at close bracket.
	ReadUnit (fp, szzBuffer, wSize, "\t\r\n ,;{}", pchLimit, NULL);

	// A structure or union is nested inside. Use recursion to handle.
	if (!strcmp (szzBuffer, "struct") || !strcmp (szzBuffer, "union"))
		{
		// ParseStUn will return a tempory hash entry with structure name.
		szzT = ParseStUn (fp, szStUnName, strcmp (szzBuffer, "struct") ?
				HF_UNION : HF_STRUCTURE, PROCESS_ANY | PROC_ELEM);
		if (szzT)
			{
			// Get string with structure name.
			SzzCpy (szzBuffer, szzT);
			free (szzT);
			}
		}
	else
		{
		// Read in the next element.  First word is already in.
		if (!strchr (",;}", *pchLimit))
			ReadUnit (fp, szzBuffer + SzzLen (szzBuffer) + 1,
					wSize - (SzzLen (szzBuffer) + 1), ",;}", pchLimit, &fpos);
		}
	szzBuffer = szzSav;

	// Set element name.
	return (FindName (szzBuffer));
}




//---------------------------------------------------------------------------//
// ValidEntry: Checks if the entry exists but the value hasn't been set.
//		Return: TRUE - Exists and has not been set.
//---------------------------------------------------------------------------//

BOOL ValidEntry (szName)
char *szName;
{
	PHASH	pheT;

	if (pheT = GetHashEntry (szName))
		if (!(pheT->fHFlag & HFF_PARSED))
			return (TRUE);

	return (FALSE);
}




//---------------------------------------------------------------------------//
// GetStUnName: This function simply parses the string sent to it with the
//		first unit read from a structure definition and determines the name
//		of the structure.  It then inserts this name in the original string
//		before the rest of the statement arguments.
//		The name is stored in szStUnName and the modified string is stored
//		in szzBuffer.
//---------------------------------------------------------------------------//

BYTE GetStUnName (szzBuffer, szPrevSt, szStUnName)
char	*szzBuffer;		// First unit read from the structure.
char	*szPrevSt;		// Previous structure name, used in determining name.
char	*szStUnName;	// Used for storage of the determined structure name.
{
	char	*szT;
	BYTE	fRet = 0;		// Flag to return.

	// Take care of structure not already found.
	if (!strcmp (szzBuffer, "struct"))
		{
		fRet = HF_STRUCTURE;
		SzzCpy (szzBuffer, szzBuffer + 7);
		}
	else if (!strcmp (szzBuffer, "union"))
		{
		fRet = HF_UNION;
		SzzCpy (szzBuffer, szzBuffer + 6);
		}

	// Find the statement name.
	szT = FindName (szzBuffer);

	// If this is a nested structure then copy the new name over.
	if (szPrevSt)
		sprintf (szStUnName, "%s.", szPrevSt);
	else 
		*szStUnName = '\0';

	// If the first argument is a bracket then it is an unnamed structure.
	if (*szzBuffer == '\173')
		{
		// Name the structure by "tag" and then its first typedef.
		strcat (szStUnName, "tag");
		strcat (szStUnName, szT);
		}
	else
		{
		// Otherwise the name is correct.
		strcat (szStUnName, szzBuffer);
		}

	// Get past structure name and/or an open bracket.
	szT = NextArg (szzBuffer);
	if (*szT == '\173')
		szT = NextArg (szT);

	// Append the rest of the first unit now that the name was changed.
	// Because this is copied after the first '\0' it will not affect StUnName.
	SzzCpy (&szStUnName [strlen (szStUnName) + 1], szT);

	// Copy everything back over szzBuffer.
	SzzCpy (szzBuffer, szStUnName);

	return (fRet);
}




//---------------------------------------------------------------------------//
// BackToComma: This function backs up in a string when a comma was encountered
//		and only part of the string is needed.
//		Return: Pointer to the new location in the string.
//---------------------------------------------------------------------------//

char *BackToComma (szName)
char	*szName;		// Pointer in szz string returned by FindName ().
{
	// Ckeck to see if the argument is a pointer.
	if (*(szName - 2) == '*')
		{
		szName -= 2;

		// Check to see if the pointer has a modifier on it.
		if (!strcmp (szName - 4, "far"))
			szName -= 4;

		else if (!strcmp (szName - 4, "FAR"))
			szName -= 4;

		else if (!strcmp (szName - 5, "near"))
			szName -= 5;

		else if (!strcmp (szName - 5, "NEAR"))
			szName -= 5;

		else if (!strcmp (szName - 5, "huge"))
			szName -= 5;

		else if (!strcmp (szName - 5, "HUGE"))
			szName -= 5;
		}

	return (szName);
}




//---------------------------------------------------------------------------//
// FindName: This function finds the last text word in a string which does 
//		not start with an operator character.
//		Return: Pointer to the string position of the word.
//---------------------------------------------------------------------------//

char *FindName (szzBuffer)
char 	*szzBuffer;			// Pointer to the buffer to search.
{
	char 	*strchr ();
	char 	*szzSav;		// Pointer to save string position.

	szzSav = szzBuffer;	// Set to beginning of a word.

	while (*szzBuffer || *(szzBuffer + 1))
		if (*szzBuffer++ == '\0')					// Word seperator found.
			if (strchr (LIMIT_SET, *szzBuffer))	// Word starts with operator.
				break;
			else
				szzSav = szzBuffer;			// Set to beginning of a word.

	return (szzSav);
}




BOOL LinkAction (pheAction)
PHASH	pheAction;
{
	PHASH	pheSav;
	PHASH	pheT;
	BYTE	fFirst = 1;

	if (!pheAction)
		return (FALSE);

	pheT = GetHashEntry (pheAction->szzString);

	if (!pheT)
		{
		sprintf (szError, "LinkAction: Cannot Find TypeDef Or Structure [%s]", 
				pheAction->szzString);
		ErrorMsg (szError, NON_FATAL);
		return (FALSE);
		}

	if (pheAction->fType)
		{
		pheT->pvPointer = pheAction;
		pheAction->pvPointer = NULL;
		}
	else
		{
		pheT = TrueType (pheT);

		pheAction->lValue = (long)GetElemOffset (pheAction->szzString, NULL,
				-1, GEO_COOKED);

		if (pheT->pheDepends)
			{
			pheT = pheT->pheDepends;

			while ((pheSav = pheT) && (pheT = pheT->pvPointer) &&
				((int)pheT->lValue <= (int)pheAction->lValue))
				;

			pheT = pheSav->pvPointer;
			pheSav->pvPointer = pheAction;
			pheAction->pvPointer = pheT;
			}
		else
			{
			pheT->pheDepends = pheAction;
			pheAction->pvPointer = NULL;
			}
		}

	return (TRUE);
}





