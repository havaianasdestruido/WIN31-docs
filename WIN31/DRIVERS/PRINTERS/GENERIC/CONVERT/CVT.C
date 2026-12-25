//---------------------------------------------------------------------------//
// Filename:	cvt.c               
//									    
//		This file contains main () and the primary control functions for 
//			the conversion from binary to ascii format.  It also contains
//			some temporary test functions to aid development.
//
//
// Created: 7/2/90 t-davema
// Compiler: Microsoft C5.1
//	
//---------------------------------------------------------------------------//

#include "cvt.h"

PBINDATA 	vpbdDefault = NULL;	// Global pointer to current binary file data.
PBINDATA 	vpbdSrc = NULL;	// Global pointer to current binary file data.
PBINDATA 	vpbdDest = NULL;	// Global pointer to secondary binary new data.
PGLBLFLAG 	vpgfOpts = NULL;	// Global structure to hold options.

extern int		_wLineNum;


//---------------------------------------------------------------------------//
// main: This function calls Setup, then it calls parsers for the command
//		line and the environment variables.  Then it determines which 
//		direction the conversion is to be done and calls BinToText () or
//		TextToBin ().
//		It also checks for test flags and calls the test functions.
//---------------------------------------------------------------------------//

main (argc, argv, arge)
int argc;
char *argv [];
char *arge [];
{
	int			fTest = 0;		// Used as holder for test values.

	// Used for testing. Check for some command line flags to output testing
	// information.
	// Test hash entries.
	if (!strcmp (argv [1], "?"))
		{
		fTest |= 1;
		argc--;
		argv++;
		}
	// Test get value.
	if (!strcmp (argv [1], "~"))
		{
		fTest |= 2;
		argc--;
		argv++;
		}
	// Output Test Structures
	if (!strcmp (argv [1], "#"))
		{
		fTest |= 4;
		argc--;
		argv++;
		}

	// If there are no parameters then output the usage.
	if (argc == 1)
		{
		Usage (argv [0]);
		exit (1);
		}

	// Setup the types and commands.  Also clear hash table.
	Setup ();

	// Parse command line options.
	ParseCommand (argc - 1, argv + 1);

	// Parse the environment variables.
	ParseEnvironment (arge);

	// Ckeck direction of conversion.
	if (vpgfOpts->bitTextBin)
		{
		TextToBin (vpgfOpts->szControlFile, vpgfOpts->szAsciiFile,
				vpgfOpts->szBinaryFile);
		}
	else
		{
		BinToText (vpgfOpts->szControlFile, vpgfOpts->szAsciiFile,
				vpgfOpts->szBinaryFile);
		}

	// Check for tests.
	if (fTest & 1)
		Test ();
	if (fTest & 2)
		TestValue ();
	if (fTest & 4)
		OutputTest ();

	exit (1);
}




//---------------------------------------------------------------------------//
// BinToText: This function is the primary control function for handling
//		the conversion from binary to text.
//		Return: TRUE - everything worked fine.  FALSE - a fatal error stopped
//			processing before the conversion was complete.
//---------------------------------------------------------------------------//

BOOL BinToText (szControlFile, szAsciiFile, szBinaryFile)
char	*szControlFile;			// File Names.
char	*szAsciiFile;
char	*szBinaryFile;
{
	FILE		*fpControl;		// Pointer to control FILE info.
	FILE		*fpAscii;		// Pointer to text FILE info.
	PHASH		pheT;

	// Parse all sections of the control file except the #control section.
	if (ReadControlFile (szControlFile) == FALSE)
		return (FALSE);

	// Parse each include file with ReadIncludeFile ().
	if (pheT = GetHashEntry ("_INCLUDE"))
		while (pheT = pheT->pvPointer)
			ReadIncludeFile (pheT->szName);

	// Take care of assigning any action dependencies.
	if (pheT = GetHashEntry ("_ACTION"))
		while (pheT = pheT->pheDepends)
			LinkAction (pheT);


	// Load binary file and set pointer.
	if ((vpbdSrc->pvData = ReadBinaryFile (szBinaryFile)) == NULL)
		return (FALSE);

	// Open text file.
	if ((fpAscii = my_fopen (szAsciiFile, "wb")) == NULL)
		{
		ErrorMsg ("Cannot Open Ascii File", FATAL);
		return (FALSE);
		}

	// Open control file for a second time to get #control section.
	if ((fpControl = my_fopen (vpgfOpts->szControlFile, "rb")) == NULL)
		{
		ErrorMsg ("Cannot Open Control File", FATAL);
		return (FALSE);
		}

	// Get to the start of the #control section.
	if (FGrepString (fpControl, "#control", NULL, NULL, NULL) == 1)
		{
		ExecuteNest (fpControl, fpAscii, 1);
		}

	fclose (fpControl);
	fclose (fpAscii);
	return (TRUE);
}




//---------------------------------------------------------------------------//
// ExecuteNest: This is a recursive function which reads the #control section
//		of the control file and executes the commands one by one.  If nested
//		if's or while's are found this function will call itself.
//---------------------------------------------------------------------------//

void ExecuteNest (fpControl, fpAscii, fDoCmd)
FILE	*fpControl;	// Control FILE pointer.
FILE	*fpAscii;	// Ascii FILE pointer.
BYTE	fDoCmd;		// Tells it to execute the commands or get past nest.
{
	char	szzValue [64];	// Used to store while evaluation expression.
	BYTE	fIfDone = 0;	// Flag if the if was done for if else statements.
	PHASH	pheCmd;			// Pointer to fake hash structure from CheckControl
	int		wLine;			// Storage of correct line number before while loop
	long	lPos;			// Storage of correct file position before loop.

	// Loop until CheckCotrol returns a NULL. Indicating closing brace or EOF.
	while (pheCmd = CheckControl (fpControl))
		{
		// Was a while loop encountered.
		if (!strcmp (pheCmd->pvPointer, "while"))
			{
			// Do not do nest but call Execute Nest to bypass it.
			if (!fDoCmd)
				{
				ExecuteNest (fpControl, fpAscii, 0);
				continue;
				}

			// Save conditions before loop occurs.
			lPos = ftell (fpControl);
			wLine = _wLineNum;

			// Save the expression to evaluate on each pass.
			SzzCpy (szzValue, pheCmd->szzValue);

			// If the expression evaluates to TRUE than execute commands.
			while (GetValue (szzValue, 0))
				{
				// Execute all commands in loop.
				ExecuteNest (fpControl, fpAscii, 1);

				// Get back to position before loop.
				fseek (fpControl, lPos, SEEK_SET);
				_wLineNum = wLine;
				}

			// Expression was false, get past the commands in while.
			ExecuteNest (fpControl, fpAscii, 0);
			continue;
			}

		// An if was found.
		if (!strcmp (pheCmd->pvPointer, "if"))
			{

			// if expression evaluated to zero get past commands.
			if (!fDoCmd || !GetValue (pheCmd->szzValue, 0))
				{
				ExecuteNest (fpControl, fpAscii, 0);
				// The if evaluated to false, set to zero for possible else.
				fIfDone = 0;
				}
			else
				{
				// Expression TRUE so execute commands and set IfDone.
				ExecuteNest (fpControl, fpAscii, 1);
				fIfDone = 1;
				}

			continue;
			}

		// else statement found.
		if (!strcmp (pheCmd->pvPointer, "else"))
			{

			// If the if statement has not been evaluated then do it now.
			if (!fDoCmd || fIfDone)
				{
				ExecuteNest (fpControl, fpAscii, 0);
				}
			else
				{
				ExecuteNest (fpControl, fpAscii, 1);
				}

			continue;
			}

		// An else if construct was found.
		if (!strcmp (pheCmd->pvPointer, "elseif"))
			{

			// Only execute if expression is TRUE and if has not been done.
			if (!fDoCmd || fIfDone || !GetValue (pheCmd->szzValue, 0))
				{
				ExecuteNest (fpControl, fpAscii, 0);
				}
			else
				{
				ExecuteNest (fpControl, fpAscii, 1);
				fIfDone = 1;
				}

			continue;
			}

		// Not a special case so just execute the command.
		if (fDoCmd)
			ExecuteCommand (fpAscii, pheCmd);
		}

	return;
}




//---------------------------------------------------------------------------//
// ExecuteCommand: This function executes a command from the #control section
//		of the control file.  It searches for the commands hash entry and
//		then calls it with the function pointer.
//---------------------------------------------------------------------------//

void ExecuteCommand (fpAscii, pheCommand)
FILE		*fpAscii;
PHASH		pheCommand;		// Structure holding command.
{
	PHASH	GetHashEntry ();
	BOOL	(*pfnFunction) () = NULL;	// Function to call.
	PHASH	pheT;

	// Get hash entry of function name.
	if (pheCommand->fHFlag & HFF_EVALUATED)
		{
		pfnFunction = pheCommand->pvPointer;
		}
	else
		{
		if (pheT = GetHashEntry (pheCommand->pvPointer))
			pfnFunction = pheT->pvPointer;
		}

	// Call the function with elements of structure.
	if (pfnFunction)
		(*pfnFunction) (fpAscii, pheCommand->szzString, pheCommand->szName,
				pheCommand->szzValue);
	else
		{
		sprintf (szError, "ExecuteCommand: Command Does Not Exist");
		ErrorMsg (szError, FATAL);
		}
}

//---------------------------------------------------------------------------//
// The following routines are test functions for use in development.
// Sorry so sloppy.
//---------------------------------------------------------------------------//

struct tagTest
{
	char	szTag [10];
	float		flFloat;
	double		flDouble;
	long double	flLDouble;
	char	chOneByte;
	void	(*pfnFunction) ();
} TestStruct;

OutputTest ()
{
	FILE *fp;

	fp = fopen ("test.dat", "wb");

	strcpy (TestStruct.szTag, "I'm  Here");
	TestStruct.flFloat = 3.121;
	TestStruct.flDouble = 8.765;
	TestStruct.flLDouble = 4.321;
	TestStruct.chOneByte = -1;
	TestStruct.pfnFunction = OutputTest;

	fwrite (vpgfOpts, sizeof (GLBLFLAG), 1, fp);
	fwrite (vpbdSrc, sizeof (BINDATA), 1, fp);
	fwrite (&TestStruct, sizeof (struct tagTest), 1, fp);
	fwrite (GetHashEntry ("WriteStruct"), sizeof (HASH), 1, fp);

	fclose (fp);
}


Test ()
{
	DispHashTable (HF_DEFINE);
	DispHashTable (HF_TYPEDEF);
	DispHashTable (HF_STRUCTURE);
	DispHashTable (HF_UNION);
	DispHashTable (HF_MARKER);
	DispHashTable (HF_COMMAND);
	DispHashTable (HF_NONE);
	DispHashTable (HF_ELEMENT);
	DispSpecial ();
}

TestValue ()
{
	long 	GetValue ();
	char	szBuffer [MAX_LINE];
	int		wT;

	printf ("\n----TestValue----\n");
 	while (*(gets (szBuffer)) != '~')
		{
		for (wT = 0; szBuffer [wT]; wT++)
			if (szBuffer [wT] == ' ')
				szBuffer [wT] = '\0';
		szBuffer [wT+1] = '\0';
		printf ("Value Is = %ld\n", GetValue (szBuffer, 0));
		}
}

DispHashDist ()
{
	int x, y, z;
	void DispEntry ();
	PHASH pheT, pheStruct;

	for (x = 0; x < HASH_TAB_SIZE; x++)
		{
		pheT = pheHashTab [x];
		printf ("Hash #%d = ", x);
		while (pheT)
			{
			printf ("-");
			pheT = pheT->pheNextEntry;
			}
		printf ("\n");
		if (!(x % 20))
			{
			printf ("++++++++++++++++++++++++++++++++++++\n");
			getchar ();
			}
		}
}

DispHashTable (fFlag)
BYTE	fFlag;
{
	int x, y, z;
	void DispEntry ();
	PHASH pheT, pheStruct;

	for (x = 0; x < HASH_TAB_SIZE; x++)
		{
		pheT = pheHashTab [x];
		y = 1;
		while (pheT)
			{
			if ((pheT->fHFlag & 7) == fFlag)
				{
				printf ("\nBucket #%d =\n", x);
				printf ("Entry  #%d =\n", y);
				DispEntry (pheT);
				if (((pheT->fHFlag & 7) == HF_STRUCTURE) || ((pheT->fHFlag & 7)
						== HF_UNION))
					{
	//			printf ("\n\nBucket #%d =\n", x);
	//			printf ("Entry  #%d =\n", y);
	//			DispEntry (pheT);
					pheStruct = pheT->pvPointer;
					z = 1;
					while (pheStruct)
						{
						printf ("Struct Entry  #%d =\n", z);
						DispEntry (pheStruct);
						z++;
						pheStruct = pheStruct->pheNextEntry;
						}
					}
				}
			y++;
			pheT = pheT->pheNextEntry;
			}
		}
}

DispSpecial ()
{
	int x, y, z;
	void DispEntry ();
	PHASH pheT, pheStruct;

	pheT = GetHashEntry ("_INCLUDE");
	y = 0;
	while (pheT)
		{
		printf ("Include  #%d =\n", y);
		DispEntry (pheT);
		pheT = pheT->pvPointer;
		y++;
		}

	y = 0;
	printf ("Command  #%d =\n", y);
	pheT = GetHashEntry ("_CONTROL");
	DispEntry (pheT);
	if (pheT)
		pheT = pheT->pvPointer;
	y = 1;
	while (pheT)
		{
		printf ("Command  #%d =\n", y);
		DispEntry (pheT);
		pheT = pheT->pheNextEntry;
		y++;
		}

}

void DispEntry (phe)
PHASH 	phe;
{
	long	GetValue ();
	char 	*szT;
	PHASH	pheT;
	char 	*NextArg ();
	BYTE	fT;

	if (phe)
		{
		if (phe->szName)
			printf ("\tName - \"%s\"\n", phe->szName);
		if (phe->fHFlag) 
			{
			printf ("\tfHFlag - (");
			switch (phe->fHFlag & 7)
				{
				case HF_NONE:
					printf ("HF_NONE");
					break;

				case HF_STRUCTURE:
					printf ("HF_STRUCTURE");
					break;

				case HF_ELEMENT:
					printf ("HF_ELEMENT");
					break;

				case HF_MARKER:
					printf ("HF_MARKER");
					break;

				case HF_DEFINE:
					printf ("HF_DEFINE");
					break;

				case HF_TYPEDEF:
					printf ("HF_TYPEDEF");
					break;

				case HF_COMMAND:
					printf ("HF_COMMAND");
					break;

				case HF_UNION:
					printf ("HF_UNION");
					break;
				}

			if (phe->fHFlag & HFF_VARIABLE)
				printf (" | HFF_VARIABLE");

			if (phe->fHFlag & HFF_PARSED)
				printf (" | HFF_PARSED");

			if (phe->fHFlag & HFF_REPLACE)
				printf (" | HFF_REPLACE");

			if (phe->fHFlag & HFF_ASSIGN)
				printf (" | HFF_ASSIGN");

			if (phe->fHFlag & HFF_EVALUATED)
				printf (" | HFF_EVALUATED");

			printf (")\n");
			}

		if (phe->fType) 
			{
			printf ("\tfType - (");
			switch (phe->fType & 7)
				{
				case TF_NONE:
					printf ("TF_NONE");
					break;

				case TF_CHAR:
					printf ("TF_CHAR");
					break;

				case TF_INT:
					printf ("TF_INT");
					break;

				case TF_FLOAT:
					printf ("TF_FLOAT");
					break;

				case TF_DOUBLE:
					printf ("TF_DOUBLE");
					break;

				case TF_UNION:
					printf ("TF_UNION");
					break;

				case TF_STRUCTURE:
					printf ("TF_STRUCTURE");
					break;

				}

			if (phe->fType & TFF_POINTER)
				printf (" | TFF_POINTER");

			if (phe->fType & TFF_SHORT)
				printf (" | TFF_SHORT");

			if (phe->fType & TFF_LONG)
				printf (" | TFF_LONG");

			if (phe->fType & TFF_UNSIGNED)
				printf (" | TFF_UNSIGNED");

			printf (")\n");
			}

		if (phe->szzValue)
			{
			szT = phe->szzValue;
			printf ("\tszzValue - #");
			while (szT && *szT) {
				printf ("%s~", szT);
				szT = NextArg (szT);
				}
			printf ("#\n");
			if (((phe->fHFlag & 7) != HF_TYPEDEF) && ((phe->fHFlag & 7) !=
					HF_ELEMENT))
				printf ("\t\tlValue = %ld\n", GetValue (phe->szzValue, 0));
			}

		if (phe->szzString)
			{
			szT = phe->szzString;
			printf ("\tszzString - \"");
			while (szT && *szT) {
				printf ("%s~", szT);
				szT = NextArg (szT);
				}
			printf ("\"\n");
			}

		if (phe->pvPointer && ((phe->fHFlag & 7) != HF_COMMAND))
			{
			if (((phe->fHFlag & 7) == HF_ELEMENT) || ((phe->fHFlag & 7) ==
					HF_COMMAND))
				{
				szT = phe->pvPointer;
				printf ("\tpvPointer - \"");
				while (szT && *szT) {
					printf ("%s~", szT);
					szT = NextArg (szT);
					}
				printf ("\"\n");
				}
			else
				{
				printf ("\tpvPointer - %d\n", phe->pvPointer);
				}
			}


		if (phe->pheDepends)
			{
			pheT = phe->pheDepends;
			printf ("\tpheDepends - %d To \"%s\"\n", phe->pheDepends,
					pheT->szName);
			}

		if (phe->pheNextEntry)
			{
			pheT = phe->pheNextEntry;
			printf ("\tpheNextEntry - %d To \"%s\"\n", phe->pheNextEntry,
					pheT->szName);
			}
		printf ("\n");
		}
}

