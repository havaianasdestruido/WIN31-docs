//---------------------------------------------------------------------------//
// Filename:	write.c               
//									    
//		This file contains all of the routines needed for writing the ASCII 
//		files.
//	   
// Created: 7/20/90 t-davema
// Compiler: Microsoft C5.1
//	
//---------------------------------------------------------------------------//


#include <io.h>
#include "cvt.h"	// Generic File Filter header file.

#define	MAX_STDIFF		15	// Maximum difference in length of elements.



#define OUTPUT_WIDTH	79  // Maximum width of a line in the output file.

#define	MAX_INDENT		15	// Maximum indent of element.

int	vwCurOffset = 0;


//---------------------------------------------------------------------------//
// WriteSt: This function steps through the structure element by element and
//		passes the appropriate data to WriteLine ().
//		Return: The current offset after writing the data to file.
//---------------------------------------------------------------------------//

int WriteSt (fp, pheStruct, wIndent, paiAction, fWrFlag)
FILE		*fp;				// Current text file position.
PHASH		pheStruct;			// Pointer to structre header to write.
int			wIndent;			// Number of spaces to indent text.
PACT_INFO	paiAction;
BYTE		fWrFlag;
{
	ACT_INFO	aiCurStruct;
	char		szStName [MAX_LINE];// Buffer for output line.
	int			wStWidth;			// Longest structure line from MaxStLine ()
	ARRAY_CT	acArray;			// Structure to hold array information.
	PHASH		pheElem;			// Temporary pointer for stepping elements.
	int			wStrLen;			// Length of output line sans array.
	BYTE		fActStruct = 0;		// Is this the first structure.
	BYTE		fTopLevel;			// Is this the first structure.
	BYTE		fType;				// Storage of element type.
	PHASH		pheT;
	int			wT;					// Loop counter.

	fTopLevel = !wIndent;

	if (!vpgfOpts->bitVerbose)
		wIndent = 0;

	if (!pheStruct)
		{
		ErrorMsg ("WriteSt: Warning Invalid Structure Pointer", NON_FATAL);
		return (0);
		}

	// Copy closing line to szStName.
	sprintf (szStName, "} %s", pheStruct->szName);
	wStrLen = strlen (szStName);

	// Setup the array of structures.
	SupportArray (&acArray, pheStruct->szzValue, NULL, ARR_SETUP);

	pheStruct = TrueType (pheStruct);

	wStWidth = MaxStLine (pheStruct);

	if (pheStruct->pheDepends || !paiAction)
		{
		fActStruct = 1;
		paiAction = &aiCurStruct;
		}


	paiAction->pheStruct = pheStruct;

	// Get each structure and the array string for it.
	while (SupportArray (&acArray, &szStName [wStrLen], NULL, ARR_ONE))
		{

		// If this is a top level structure with action depends reset pointers.
		if (fActStruct)
			{
			paiAction->wOffsetStart = vpbdSrc->wOffset;
			paiAction->pheAction = pheStruct->pheDepends;

			if (pheStruct->pheDepends)
				paiAction->wOffsetMatch = vpbdSrc->wOffset +
						(int)paiAction->pheAction->lValue;
			}

		// Align structure type.
		vpbdSrc->wOffset = AlignOffset (vpbdSrc->wOffset);

		// Indent.
		for (wT = 0; wT < wIndent + 6; wT++)
			my_fputc (' ', fp);

		// Write the opening line to the file.
		fprintf (fp, "struct %s {", pheStruct->szName);
		my_fputc ('\n', fp);		// Use my_putc because it counts lines.

		// Get first element.
		pheElem = pheStruct->pvPointer;

		if (!pheElem)
			{
			sprintf (szError, "WriteSt: Empty Or Unassigned Structure \"%s\".",
					pheStruct->szName);
			ErrorMsg (szError, NON_FATAL);
			return (0);
			}

		while (pheElem)
			{
			paiAction->pheStruct = pheStruct;
			paiAction->pheElem = pheElem;

			fType = GetTypeFlag (pheElem->szzString);

			// Check for nested structure or union.
			if (fType == TF_STRUCTURE)
				{
				WriteSt (fp, pheElem, wIndent + 2, paiAction, fWrFlag);
				}
			else if (fType == TF_UNION)
				{
				WriteUn (fp, pheElem, wIndent + 2, paiAction, fWrFlag);
				}
			else
				// Just an ordinary element.
				{
				if (TypeSize (fType) > 1)
					vpbdSrc->wOffset = AlignOffset (vpbdSrc->wOffset);

				// Write the element to the file.
				WriteElem (fp, pheElem, wIndent + 2, wStWidth, paiAction, 
						fWrFlag);
				}
			// Next element.
			pheElem = pheElem->pheNextEntry;
			}

		for (wT = 0; wT < wIndent + 6; wT++)
			my_fputc (' ', fp);

		fputs (szStName, fp);
		my_fputc (';', fp);
		my_fputc ('\n', fp);
		if (fTopLevel)
			my_fputc ('\n', fp);
		}

	return (0);
}





//---------------------------------------------------------------------------//
// WriteUn: This function steps through the union element by element and
//		determines the largest element.  It then writes out that many bytes
//		with the heading "Largest Element".  It then lists every element
//		with the same offset but no data after it.
//		Return: The current offset after writing the data to file.
//---------------------------------------------------------------------------//

int	 WriteUn (fp, pheUnion, wIndent, paiAction, fWrFlag)
FILE		*fp;				// Current text file position.
PHASH		pheUnion;			// Pointer to union header to write.
int			wIndent;			// Number of spaces to indent text.
PACT_INFO	paiAction;
BYTE		fWrFlag;
{
	ACT_INFO	aiCurUnion;
	char		szBuffer [MAX_LINE];// Needed for passing to WriteLine ().
	char		szUnName [MAX_LINE];// Output line with union name.
	int			wOldOffset;			// Offset storage to write same offset
	int			wNewOffset;			//		for each element.
	int			wStWidth;			// Length of the longest line in the union.
	ARRAY_CT	acArray;			// Structure to store array information.
	PHASH		pheElem;			// Temporary pointer for stepping elements.
	int			wStrLen;			// Length of the output line sans array.
	BYTE		fFirst;
	BYTE		fType;				// Storage of element type.
	int			wT;					// Loop counter.

	fFirst = !wIndent;

	if (!vpgfOpts->bitVerbose)
		wIndent = 0;

	if (!pheUnion)
		{
		ErrorMsg ("WriteUn: Warning Invalid Union Pointer", NON_FATAL);
		return (0);
		}

	// Copy union name to szUnName.
	sprintf (szUnName, "} %s", pheUnion->szName);
	wStrLen = strlen (szUnName);

	// Setup the array count.
	SupportArray (&acArray, pheUnion->szzValue, NULL, ARR_SETUP);

	pheUnion = TrueType (pheUnion);

	wStWidth = MaxStLine (pheUnion);

	// Write each union.
	while (SupportArray (&acArray, &szUnName [wStrLen], NULL, ARR_ONE))
		{
		vpbdSrc->wOffset = AlignOffset (vpbdSrc->wOffset);
		// Save offset to write each element with.
		wOldOffset = vpbdSrc->wOffset;

		// Indent.
		for (wT = 0; wT < wIndent + 6; wT++)
			my_fputc (' ', fp);

		fprintf (fp, "union %s {", pheUnion->szName);
		my_fputc ('\n', fp);		// Use my_putc because it counts lines.

		wT = UnSize (pheUnion);

		while (wT)
			{
			if (wT == 1)
				{
				// Write all of the data as unsigned chars.
				strcpy (szBuffer, "char UNION_DATA");
				WriteLine (fp, szBuffer, TF_CHAR, 1,
						NULL, wIndent + 2, wStWidth, paiAction, 0);
				wT--;
				}
			else
				{
				// Write all of the data as unsigned chars.
				strcpy (szBuffer, "short UNION_DATA");
				WriteLine (fp, szBuffer, TF_INT | TFF_SHORT, 1,
						NULL, wIndent + 2, wStWidth, paiAction, 0);
				wT -= 2;
				}
			}

		// Save ending offset for restoration.
		wNewOffset = vpbdSrc->wOffset;
		vpbdSrc->wOffset = wOldOffset;

		// Get first element.
		pheElem = pheUnion->pvPointer;

		while (pheElem)
			{
			// Create each element line and output.
			SzFromSzzCpy (szBuffer, pheElem->szzString);
			sprintf (szBuffer, "%s %s ", szBuffer, pheElem->szName);
			SzFromSzzCat (szBuffer, pheElem->szzValue);

			WriteLine (fp, szBuffer, TF_CHAR, 0, NULL, wIndent + 2, wStWidth,
					NULL, 0);

			// Next element.
			pheElem = pheElem->pheNextEntry;
			}

		vpbdSrc->wOffset = wNewOffset;

		for (wT = 0; wT < wIndent + 6; wT++)
			my_fputc (' ', fp);

		fputs (szUnName, fp);
		my_fputc (';', fp);
		my_fputc ('\n', fp);
		if (fFirst)
			my_fputc ('\n', fp);
		}

	return (0);
}




//---------------------------------------------------------------------------//
// WriteElem: Outputs a line of data to the text file starting at the offset.
//		It automatically wraps to the next line if the line overflows.
//		Return: The current offset with the number of bytes it wrote added
//			to it.
//---------------------------------------------------------------------------//

int	WriteElem (fp, pheElem, wIndent, wStWidth, paiAction, fWrFlag)
FILE		*fp;
PHASH		pheElem;			// Element to write.
int			wIndent;			// Number of spaces to indent.
int			wStWidth;			// Width of longest line for alignment.
PACT_INFO	paiAction;
BYTE		fWrFlag;
{
	PHASH		pheDepends;			// Pointer for dependent flags.
	char		szBuffer [MAX_LINE];// Buffer to pass to WriteLine ().
	ARRAY_CT	acArray;			// Structure for array information.
	int			wStrLen;			// Length of output sans array.
	int			wCount;				// Array count for WriteLine ().

	// Create output line.
	SzFromSzzCpy (szBuffer, pheElem->szzString);
	sprintf (szBuffer, "%s %s", szBuffer, pheElem->szName);

	// Check to see if it is a bit field and support it.
	if (wCount = SupportBitFields (pheElem))
		{
		strcat (szBuffer, " ");
		SzFromSzzCat (szBuffer, pheElem->szzValue);
		WriteLine (fp, szBuffer, GetTypeFlag (pheElem->szzString), wCount - 1,
				NULL, wIndent, wStWidth, wCount == 2 ? paiAction : NULL,
				fWrFlag);
		return (0);
		}

	// Setup array information.
	SupportArray (&acArray, pheElem->szzValue, NULL, ARR_SETUP);

	wStrLen = strlen (szBuffer);

	pheDepends = pheElem->pheDepends;

	// Get count and array string from SupportArray ().
	while (wCount = SupportArray (&acArray, &szBuffer [wStrLen], &pheDepends,
			(paiAction && paiAction->pheAction) ? ARR_ONE : ARR_DATA))
		{
		// Output the line and wCount data.
		WriteLine (fp, szBuffer, GetTypeFlag (pheElem->szzString), wCount,
				pheDepends, wIndent, wStWidth, paiAction, fWrFlag);

		pheDepends = pheElem->pheDepends;
		}

	return (0);
}




//---------------------------------------------------------------------------//
// WriteLine: Outputs a line of data to the text file starting at the offset.
//		It automatically wraps to the next line if the line overflows.
//		Return: The current offset with the number of bytes it wrote added
//			to it.
//---------------------------------------------------------------------------//

int	WriteLine (fp, szBuffer, fType, wCount, pheDepends, wIndent, wStWidth,
		paiAction, fFlags)
FILE		*fp;
char		*szBuffer;			// String to put on first line.
BYTE		fType;				// Type of elements to output.
int			wCount;				// Number of elements to output.
PHASH		pheDepends;			// If the output values have dependent flags.
int			wIndent;			// Number of spaces to indent.
int			wStWidth;			// Width of longest for output alignment.
PACT_INFO	paiAction;
BYTE		fFlags;
{
	char			szTyString [MED_LINE];
	PHASH			pheTyAction;
	int				wTyOffset;
	char			*szOutput;		// Return from WriteValue ();
	char			*szFlags;		// Return from GetDependVal ();
	int				wOffLen;		// Return from WriteOffset ();
	unsigned long	ulValue;		// Value written, for GetDependValue ().
	BYTE			fAction = 0;	// Flag if offset matched for action call.
	int				wWidth;			// Width of each element.
	int				wT;				// Loop counter.

	*szTyString = '\0';
	sscanf (szBuffer, "%s", szTyString);

	if (paiAction && (pheTyAction = GetHashEntry (szTyString)))
		if (pheTyAction = pheTyAction->pvPointer)
			{
			fAction = 1;
			wTyOffset = vpbdSrc->wOffset;
			}

	if (!vpgfOpts->bitVerbose)
		wIndent = 0;

	// Maximum indent.
	if (wIndent > MAX_INDENT)
		wIndent = MAX_INDENT;

	wWidth = TypeSize (fType);

	// Write offset to file and get the length.
	if (fFlags & WRLN_NO_OFFSET)
		{
		fprintf (fp, "      ");
		wOffLen = 6;
		}
	else
		wOffLen = WriteOffset (fp);

	for (wT = 0; wT < wIndent; wT++)
		my_fputc (' ', fp);

	if (wCount)
		strcat (szBuffer, " = ");

	// Append alignment for longest structure line.
	wStWidth = (wStWidth + 3) - strlen (szBuffer);
	if (wCount && vpgfOpts->bitVerbose && wStWidth > 0)
		strncat (szBuffer, "                    ", wStWidth);


	if (fFlags & WRLN_NO_VALUE)
		{
		fputs (szBuffer, fp);
		return (0);
		}

	if (fFlags & WRLN_NULL_TERM)
		wCount = 1;

	// Output wCount array elements.
	while (wCount--)
		{
		// Save next value in a string.
		szOutput = WriteValue ((char *)vpbdSrc->pvData + vpbdSrc->wOffset,
				fType);

		if (fFlags & WRLN_NULL_TERM)
			{
			ReadValue (&wCount , szOutput, TF_INT | TFF_SHORT);
			if (!wCount && (fFlags & WRLN_KILL_NULL))
				continue;
			}

		if (paiAction && paiAction->pheAction)
			if (paiAction->wOffsetMatch == vpbdSrc->wOffset)
				fAction = 2;

		vpbdSrc->wOffset += wWidth;
		vwCurOffset += wWidth;

		// If it has a dependent value then get the flags string.
		if (pheDepends && vpgfOpts->bitFlags)
			{
			if (vpgfOpts->bitDecimal)
				sscanf (szOutput, "%ld", &ulValue);
			else
				sscanf (szOutput, "%lx", &ulValue);

			// szFlags holds the flags string.
			szFlags = GetDependVal (ulValue, pheDepends, BIT_FLAGS);
			sprintf (szBuffer, "%s %s (%s)", szBuffer, szOutput, szFlags);
			}
		else
			{
			sprintf (szBuffer, "%s %s", szBuffer, szOutput);
			}

		// Take care of overflow.
		while ((strlen (szBuffer) + wOffLen + wIndent) > OUTPUT_WIDTH)
			{
			for (wT = OUTPUT_WIDTH - wOffLen - wIndent; szBuffer [wT] != ' '
					&& wT; wT--)
				;

			// The line can only be so short.
			if (wT < 40)
				{
				// Output the whole thing and terminate it at 40.
				fputs (szBuffer, fp);
				wT = 40;
				szBuffer [wT + 1] = '\0';
				}
			else
				{
				// Output the first wT number of characters.
				szBuffer [wT] = '\0';
				fputs (szBuffer, fp);
				}

			// my_putc counts newlines.
			my_fputc ('\n', fp);

			// Copy rest of line to the beginning.
			*szBuffer = '\0';
			strcat (szBuffer, "          ");
			strcat (szBuffer, &szBuffer [wT + 1]);

			for (wT = 0; wT < wIndent; wT++)
				my_fputc (' ', fp);

			wOffLen = 0;
			}
		}
	// Output any remaining line.
	fputs (szBuffer, fp);
	my_fputc (';', fp);
	my_fputc ('\n', fp);

	if (fAction == 2)
		{
		while (vpbdSrc->wOffset > paiAction->wOffsetMatch)
			{
			BinTextAction (fp, paiAction->pheAction->szName,
					paiAction->pheStruct, paiAction->pheElem,
					paiAction->wOffsetMatch, wIndent);

			if (paiAction->pheAction = paiAction->pheAction->pvPointer)
				paiAction->wOffsetMatch = paiAction->wOffsetStart +
						(int)paiAction->pheAction->lValue;
			else
				break;
			}
		}
	else if (fAction == 1)
		{
		BinTextAction (fp, pheTyAction->szName, paiAction->pheStruct,
				paiAction->pheElem, wTyOffset, wIndent);
		}

	return (0);
}




//---------------------------------------------------------------------------//
// WriteOffset: This function will output the current offset to the given file.
//		Return: The string length of the offset written.
//---------------------------------------------------------------------------//

int WriteOffset (fp)
FILE		*fp;
{
	int			wOffLength;		// Return length of the output line.

	// Check if they are trying to output past end of binary data.
	if (vpbdSrc->wOffset > (int)vpbdSrc->lLength)
		{
		ErrorMsg ("OffsetOut: Output Has Exceded Length Of Binary Data.",
				FATAL);
		return (0);
		}

	// Current offset.
	if (vpgfOpts->bitDecimal)
		{
		// Output decimal.
		if (vpbdSrc->lLength & 0xffff0000)
			wOffLength = fprintf (fp, "%010d  ", vwCurOffset);
		else
			wOffLength = fprintf (fp, "%05d  ", vwCurOffset);
		}
	else
		{
		// Output hexadecimal.
		if (vpbdSrc->lLength & 0xffff0000)
			wOffLength = fprintf (fp, "%08X  ", vwCurOffset);
		else
			wOffLength = fprintf (fp, "%04X  ", vwCurOffset);
		}

	return (wOffLength);
}




//---------------------------------------------------------------------------//
// WriteValue: This function stores one value in a format determined by the
//		data type and the selected objects.
//		Return: Pointer to a static array holding the value string.
//---------------------------------------------------------------------------//

char *WriteValue (pvData, fType)
void		*pvData;		// Pointer to data to output.
BYTE		fType;			// Type of data.
{
	static char		szValue [SMALL_LINE];	// Place the string in static arr.
	int				wNumWrite = 0;			// How many bytes were written.

	*szValue = '\0';

	//-----------------------------------------------------------------------//
	// Determine type of variable and use sprintf to form string.
	//-----------------------------------------------------------------------//

	if ((fType & TFF_POINTER) && (fType & TFF_LONG))
		wNumWrite = sprintf (szValue, "%Fp", *((void far **)pvData));

	else if ((fType & TFF_POINTER) && (fType & TFF_SHORT))
		wNumWrite = sprintf (szValue, "%Np", *((void near **)pvData));

	else if (fType & TFF_POINTER)
		if (vpgfOpts->bitLarge)
			wNumWrite = sprintf (szValue, "%Fp", *((void far **)pvData));
		else
			wNumWrite = sprintf (szValue, "%Np", *((void near **)pvData));

	else if ((fType & 7) == TF_FLOAT)
		wNumWrite = sprintf (szValue, "%f", *((float *)pvData));

	else if (((fType & 7) == TF_DOUBLE) && (fType & TFF_LONG))
		wNumWrite = sprintf (szValue, "%Lf", *((long double *)pvData));

	else if ((fType & 7) == TF_DOUBLE)
		wNumWrite = sprintf (szValue, "%lf", *((double *)pvData));

	else if (((fType & 7) == TF_CHAR) && !vpgfOpts->bitDecimal)
		wNumWrite = sprintf (szValue, "%02hx", *((unsigned char *)pvData));

	else if (((fType & 7) == TF_CHAR) && (fType & TFF_UNSIGNED))
		wNumWrite = sprintf (szValue, "%hu", *((unsigned char *)pvData));

	else if ((fType & 7) == TF_CHAR)
		wNumWrite = sprintf (szValue, "%hd", *((char *)pvData));

	else if (((fType & 7) == TF_INT) && (fType & TFF_LONG) &&
			!vpgfOpts->bitDecimal)
		wNumWrite = sprintf (szValue, "%08lx", *((unsigned long *)pvData));

	else if (((fType & 7) == TF_INT) && (fType & TFF_SHORT) &&
			!vpgfOpts->bitDecimal)
		wNumWrite = sprintf (szValue, "%04hx", *((unsigned short *)pvData));

	else if (((fType & 7) == TF_INT) && !vpgfOpts->bitDecimal)
		if (vpgfOpts->bitLarge)
			wNumWrite = sprintf (szValue, "%08lx", *((unsigned long *)pvData));
		else
			wNumWrite = sprintf (szValue, "%04hx",*((unsigned short *)pvData));

	else if (((fType & 7) == TF_INT) && (fType & TFF_LONG) &&
			(fType & TFF_UNSIGNED))
		wNumWrite = sprintf (szValue, "%lu", *((unsigned long *)pvData));

	else if (((fType & 7) == TF_INT) && (fType & TFF_SHORT) &&
			(fType & TFF_UNSIGNED))
		wNumWrite = sprintf (szValue, "%hu", *((unsigned short *)pvData));

	else if (((fType & 7) == TF_INT) && (fType & TFF_LONG))
		wNumWrite = sprintf (szValue, "%ld", *((long *)pvData));

	else if (((fType & 7) == TF_INT) && (fType & TFF_SHORT))
		wNumWrite = sprintf (szValue, "%hd", *((short *)pvData));

	else if (((fType & 7) == TF_INT) && (fType & TFF_UNSIGNED))
		if (vpgfOpts->bitLarge)
			wNumWrite = sprintf (szValue, "%lu", *((unsigned long *)pvData));
		else
			wNumWrite = sprintf (szValue, "%hu", *((unsigned short *)pvData));

	else if ((fType & 7) == TF_INT)
		if (vpgfOpts->bitLarge)
			wNumWrite = sprintf (szValue, "%ld", *((long *)pvData));
		else
			wNumWrite = sprintf (szValue, "%hd", *((short *)pvData));

	else
		ErrorMsg ("WriteValue: Unknown variable type.", NON_FATAL);

	if (!wNumWrite)
		ErrorMsg ("WriteValue: Value not written.", NON_FATAL);

	// Return string with data in it.
	return (szValue);
}




//---------------------------------------------------------------------------//
// MaxStLine: This function searches through the elements of a structure and
//		calculates the longest text line which will output.
//		Return: the length of the longest line of the structure.
//---------------------------------------------------------------------------//

int MaxStLine (pheStruct)
PHASH	pheStruct;
{
	int		wMaxWidth = 0;
	int		wMinWidth = 100;
	PHASH	pheElem = NULL;
	int		wWidth;
	BYTE	fType;

	if (pheStruct)
		pheElem = pheStruct->pvPointer;

	while (pheElem)
		{
		// Get type of argument.
		fType = GetTypeFlag (pheElem->szzString);

		// Ignore nested structures and unions.
		if (fType != TF_STRUCTURE && fType != TF_UNION)
			{
			// Get length of lines in element entry.
			wWidth = SzzLen(pheElem->szzString) + strlen(pheElem->szName) + 1;

			if (pheElem->szzValue)
				wWidth += SzzLen (pheElem->szzValue) + 1;

			wMaxWidth = wWidth > wMaxWidth ? wWidth : wMaxWidth;
			wMinWidth = wWidth < wMinWidth ? wWidth : wMinWidth;
			}
		pheElem = pheElem->pheNextEntry;
		}

	return (wMaxWidth - wMinWidth > MAX_STDIFF ? wMinWidth + MAX_STDIFF :
			wMaxWidth);
}
