//---------------------------------------------------------------------------//
// Filename:	read.c               
//									    
// 		This file contains all of the file read routines.
//	   
// Created: 7/2/90 t-davema
// Compiler: Microsoft C5.1
//	
//---------------------------------------------------------------------------//


#include "cvt.h"	// Generic File Filter header file.
#include <io.h>
#include <ctype.h>

#define OPER_CHAR 		"{}[]().'\"!%&|+-*/:;<>=^~?"	// Special characters.
#define WHITE_SPACE		" \t\r\n"					// Treat as white space.


extern PHASH pheHashTab [];

int		_wLineNum = 0;
char	_szFileName [MAX_FILE_NAM];




//---------------------------------------------------------------------------//
// FGrepString: Serches for patterns in the specified file.
//		Returns 0 on EOF, or a 1, 2 or 3 depending on which match is found.
//---------------------------------------------------------------------------//

int FGrepString (fp, szMatch1, szMatch2, szMatch3, szMatch4)
FILE	*fp;
char	*szMatch1;		// String to search for or NULL if no match string.
char	*szMatch2;
char	*szMatch3;
char	*szMatch4;
{
	BYTE	fComment = 0;
    char	*szSav1;		// Used to save the values of szMatch
    char	*szSav2;
    char	*szSav3;
    char	*szSav4;
    int		wT;				// Value returned from my_fgetc ()

    szSav1 = szMatch1;		// Save the string pointers.
    szSav2 = szMatch2;
    szSav3 = szMatch3;
    szSav4 = szMatch4;

    while ((wT = my_fgetc (fp)) != EOF)        // Get one byte.
		{

		//------------------------------------------------------------------//
		// if ((szMatch1 += ((wT == *szMatch1) || wT == *(szMatch1 = szSav1)))
		//			&& !*szMatch1)
		// is equivilent to:  (with isz being string index)
		//		if (szMatch1 [isz] == wT)		// Does char match.
		//			isz++;						// Inc index to next char.
		//		else if (szMatch1 [0] == wT)	// Does it match first char.
		//			isz = 0;  					// Reset.
		//			isz++;						// Inc index to next char.
		//		if (szMatch1 [isz] == '\0')		// Are we at the end of string?
		//			return (1);
		// But I like it the other way.
		//------------------------------------------------------------------//

        // Only check for a match if the string is non-NULL.
        if (szMatch1)
            if ((szMatch1 += ((wT == *szMatch1) || wT == *(szMatch1 = szSav1)))
					&& !*szMatch1)
                return (1);

		// Check second match.
        if (szMatch2)
            if ((szMatch2 += ((wT == *szMatch2) || wT == *(szMatch2 = szSav2)))
					&& !*szMatch2)
                return (2);

		// Check third match.
        if (szMatch3)
            if ((szMatch3 += ((wT == *szMatch3) || wT == *(szMatch3 = szSav3)))
					&& !*szMatch3)
                return (3);

		// Check fourth match.
        if (szMatch4)
            if ((szMatch4 += ((wT == *szMatch4) || wT == *(szMatch4 = szSav4)))
					&& !*szMatch4)
                return (4);

		if (fComment && ((wT == '/') || (wT == '*')))	// Comment found.
			PastComment (fp, wT);

		fComment = (wT == '/');				// Set flag if forward slash found.
	    }

    return (0); 		// Return - EOF.
}




//---------------------------------------------------------------------------//
// PastComment: This function will advance the file position past a comment.
//		The comment should have already been encountered and the type should
//		be passed in wT.  This function handles comment nesting of slash 
//		stars inside double slashes.
//		Returns: TRUE - a newline was encountered somewhere in the comment 
//			comment search.  FALSE - no newline was encountered.
//---------------------------------------------------------------------------//

BOOL PastComment (fp, wT)
FILE	*fp;
int		wT;
{
	BYTE	fComment = 0;
	BOOL	fNewLine = FALSE;

	if (wT == '/') 									// Double slash "//" found.
	    while ((wT = my_fgetc (fp)) != EOF)  		// Get one byte.
			{
			if (wT == '\n')
				return (TRUE);
			if (fComment && (wT == '*')) 			// Slash star found.
				PastComment (fp, '*');				// Kill nest.
			fComment = (wT == '/');				// Set if forward slash found.
			}

	if (wT == '*') 									// Slash star found.
	    while ((wT = my_fgetc (fp)) != EOF)         // Get one byte.
			{
			if (wT == '\n')
				fNewLine = TRUE;
			if (fComment && (wT == '/')) 			// Slash star found.
				return (fNewLine);
			fComment = (wT == '*');				// Set if forward slash found.
			}
	return (fNewLine);
}




//---------------------------------------------------------------------------//
// ReadBinaryFile: This function first opens the binary file, checks its
//		filelength, then allocates a buffer large enough for the file.
//		The data is then read into this space.
//		Return: A pointer to the allocated space.
//---------------------------------------------------------------------------//

void *ReadBinaryFile (szFileName)
char	*szFileName;
{
	long	filelength ();
	FILE	*fopen ();
	void	*calloc ();
	size_t	fread ();
	void	*pvBuffer;				// Pointer to the data read in.
	FILE	*fp;

	if ((fp = fopen (szFileName, "rb")) == NULL)
		{
		sprintf (szError, "ReadBinaryFile: Cannot Open Binary File [%s].",
				szFileName);
		ErrorMsg (szError, FATAL);
		return (NULL);
		}

	// Get the length of the file.
	vpbdSrc->lLength = filelength (fileno (fp));

	vpbdSrc->wOffset = 0;

	// Allocate buffer the size of the file.
	if ((pvBuffer = calloc ((size_t)vpbdSrc->lLength, 1)) == NULL)
		{
		sprintf(szError, "ReadBinaryFile: Cannot Allocate Memory For File: %s",
				szFileName);
		ErrorMsg (szError, FATAL);
		return (NULL);
		}

	vpbdSrc->pvData = pvBuffer;

	fread (pvBuffer, 1, (size_t)vpbdSrc->lLength, fp);

	return (pvBuffer);
}




//---------------------------------------------------------------------------//
// ReadTWord: This function reads in one text word from the specified file.
//---------------------------------------------------------------------------//

BOOL ReadTWord (fp, szzBuffer, wBuffSize)
FILE	*fp;
char	*szzBuffer;		// Pointer to a buffer to store the statement.
int		wBuffSize;		// Size of buffer sent.
{
	char	chLimit;		// Limiting character.

	ReadUnit (fp, szzBuffer, wBuffSize, " \t\r\n#", &chLimit, NULL);

	if ((chLimit == '#') || !chLimit)
		return (FALSE);
	else
		return (TRUE);
}




//---------------------------------------------------------------------------//
// ReadUnit: This routine is the heart of the file parsing routines.
//		It reads a file one character at a time and seperates it into text
//		words.  It takes as its argument a string of terminating characters.
//		If any these characters are found the function will return.
//		The input will be spaced out when an OPER_CHAR is encountered unless
//		the first szLimit character is a space.
//		Return: a pointer to the last text word found, not including special
//			characters.  Also, the value of pcLimit will be set to reflect
//			what character was the actual limiting character.  Also, if a '{'
//			is encountered, the value of plPos will be set to the file 
//			position when the brace was encountered.
//			If EOF was found, pcLimit will be 0.
//---------------------------------------------------------------------------//

char *ReadUnit (fp, szzBuffer, wBuffSize, szLimit, pcLimit, plPos)
FILE	*fp;
char	*szzBuffer;		// Pointer to a buffer to store the statement.
int		wBuffSize;		// Size of buffer sent.
char	*szLimit;		// String of terminating characters.
char	*pcLimit;		// Pointer to a character, returns the terminating char
long	*plPos;		// Pointer to file position used by fgetpos ().
{
	int		fgetpos ();
	BOOL	fComment = 0;		// Flag: Comment character was encountered.
	BOOL	fSpace = 0;			// Flag: One or more blank spaces were found.
	int		iszz = 0;			// Index in the buffer.
	int		wT;					// Temporary storage of return from my_fgetc ().
char	*szzT;

	if (plPos)
		*plPos = 0L;				// Set returns to zero.
	if (pcLimit)
		*pcLimit = '\0';

	while ((wT = my_fgetc (fp)) != EOF)
		{

		if (fComment && ((wT == '/') || (wT == '*')))	// Comment found.
			{
			iszz -= iszz > 2 ? 2 : iszz;		// Back up over first slash.
			if (PastComment (fp, wT))
				wT = '\n';						// In case '\n' is terminate.
			else 
				continue;
			}

		fComment = (wT == '/');				// Set flag if forward slash found.

		// Is this the terminate char?
		if ((iszz || !isspace (wT)) && strchr (szLimit, wT))
			{
			if (pcLimit)
				*pcLimit = (char)wT;		// Set return.
			if (wT == '{' && *szLimit != '{')
				ungetc (wT, fp);
			break;							// Exit loop.
			}

		if (*szLimit != ' ' && wT == '{') 			// Is it a curly brace?
			{
			if (plPos)
				*plPos = ftell (fp);		// Set return file position.
			FPastBrace (fp, '{', '}');		// Find closing brace.
			}

		if (isspace (wT))     	// Is it a whitespace character?
			{
			fSpace = 1;						// Add space before next word.
			continue;
			}

		if (*szLimit != ' ' && strchr (OPER_CHAR, wT))  // Operator character?
			{
			if (iszz)							// Insert whitespace.
				szzBuffer [iszz++] = '\0';
			szzBuffer [iszz++] = (char)wT;		// Assign character.
			fSpace = (wT != '-');				// Do not space out negative.
			continue;
			}

		if (fSpace && iszz)			// If spaces were found, add before word.
			szzBuffer [iszz++] = '\0'; // But not before first word.

		fSpace = 0;								// Reset space flag.

		szzBuffer [iszz++] = (char)wT;			// Assign character.

		if (iszz > (wBuffSize - 5))  			// Ckeck for overflow.
			{
			ErrorMsg ("ReadUnit: Buffer Overflow, Termination Not Found",
					NON_FATAL);

// For Debugging.
szzBuffer [iszz] = '\0';
szzBuffer [iszz+1] = '\0';
for (szzT = szzBuffer; *szzT || *(szzT + 1); szzT++)
	if (*szzT == '\0')
		*szzT = ' ';
printf ("ReadUnit: ErrorString: [%s]\n", szzBuffer);

			break;
			}
		}

	szzBuffer [iszz] = '\0';						// Terminate string.
	szzBuffer [iszz + 1] = '\0';

	return (FindName (szzBuffer));			// Return pointer to name.
}




//---------------------------------------------------------------------------//
// FPastBrace: This function is used to scan a file for a possibly nested 
//		closing brace.  This function calls itsself.
//---------------------------------------------------------------------------//

void FPastBrace (fp, chOpen, chClose)
FILE 	*fp;
char	chOpen;		// Opening character (ex. '{')
char	chClose;	// Closing character (ex. '}')
{
	int 	fgetc ();
	int		wT;				// Temporary storage of my_fgetc () return.

	while ((wT = fgetc (fp)) != EOF)
		if (wT == chOpen)				// Nested brace - get past.
			FPastBrace (fp, chOpen, chClose);
		else if (wT == chClose)			// Closing brace found.
			break;

	return;
}




//---------------------------------------------------------------------------//
// ReadValue: This function reads one value from the given string and puts
//		the appropriate data in the space pointed to by pvData.
//		Return: 1 - The data was read , 0 - the data was not read.
//---------------------------------------------------------------------------//

int ReadValue (pvData, szValue, fType)
void		*pvData;		// Pointer to area to place data in.
char		*szValue;		// String containing data.
BYTE		fType;			// Type of data.
{
	char	*szIntStr = "%hx";	// Model input string. 
	int		wFieldAss = 0;		// Number of fields assigned by sscanf ().

	// If it is a pointer then read directly.
	if (fType & TFF_POINTER)
		{
		if (fType & TFF_LONG)
			wFieldAss = sscanf (szValue, "%Fp", pvData);
		else if (fType & TFF_SHORT)
			wFieldAss = sscanf (szValue, "%Np", pvData);
		else
			{
			if (vpgfOpts->bitLarge)
				wFieldAss = sscanf (szValue, "%Fp", pvData);
			else
				wFieldAss = sscanf (szValue, "%Np", pvData);
			}
		}
	else
		{
		switch (fType & 7)
			{
			case TF_FLOAT:

				wFieldAss = sscanf (szValue, "%f", pvData);

				break;

			case TF_DOUBLE:

				if (fType & TFF_LONG)
					wFieldAss = sscanf (szValue, "%Lf", pvData);
				else
					wFieldAss = sscanf (szValue, "%lf", pvData);

				break;

			case TF_CHAR:
			case TF_INT:

				// Change characters in szIntStr to form input string.
				if (vpgfOpts->bitDecimal)
					szIntStr [2] = fType & TFF_UNSIGNED ? 'u' : 'd';

				if (fType & TFF_LONG)
					szIntStr [1] = 'l';
				else if (fType & TFF_SHORT)
					szIntStr [1] = 'h';
				else
					{
					if (vpgfOpts->bitLarge)
						szIntStr [1] = 'l';
					else
						szIntStr [1] = 'h';
					}

				wFieldAss = sscanf (szValue, szIntStr, pvData);

				break;

			default:

				ErrorMsg ("OneInput: Unknown variable type.", NON_FATAL);
				break;
			}
		}
	return (wFieldAss);
}




//---------------------------------------------------------------------------//
// my_fgetc: This function does the same thing as fgetc except that it 
//		increments a global counter every time a '\n' is encountered.
//		Return: Same as fgetc ();
//---------------------------------------------------------------------------//

char *my_fgets (sz, wCount, fp)
char	*sz;
int		wCount;
FILE	*fp;
{
	char	*fgets ();

	_wLineNum += 1;

	return (fgets (sz, wCount, fp));
}




//---------------------------------------------------------------------------//
// my_fgetc: This function does the same thing as fgetc except that it 
//		increments a global counter every time a '\n' is encountered.
//		Return: Same as fgetc ();
//---------------------------------------------------------------------------//

int my_fgetc (fp)
FILE	*fp;
{
	int	wT;

	wT = fgetc (fp);

	_wLineNum += (wT == '\n');

	return (wT);
}




//---------------------------------------------------------------------------//
// my_fputc: This function does the same thing as fputc except that it 
//		increments a global counter every time a '\n' is encountered.
//		Return: Same as fputc ();
//---------------------------------------------------------------------------//

int my_fputc (wT, fp)
int		wT;
FILE	*fp;
{
//	_wLineNum += (wT == '\n');

	return (fputc (wT, fp));
}




//---------------------------------------------------------------------------//
// my_fopen: This function does the same thing as fopen () except that it
//		saves the name of the file for future reference.
//		Return: Same as fopen ();
//---------------------------------------------------------------------------//

FILE *my_fopen (szFile, szMode)
char 	*szFile;
char	*szMode;
{
	FILE *fopen ();

	_wLineNum = 0;			// Reset to line zero on file open.

	strcpy (_szFileName, szFile);

	return (fopen (szFile, szMode));
}



