//---------------------------------------------------------------------------//
// Filename:	action.c               
//									    
//		This file contains all of the support for user defined actions in
//			the #action section of the control file.
//
//
// Created: 9/7/90 t-davema
// Compiler: Microsoft C5.1
//	
//---------------------------------------------------------------------------//

#include "cvt.h"
#include <ctype.h>

int vwOldFormat = 0;

int wOffMarkers [MAX_OCDS_PRESENT];
int iMarkIndex = 0;


extern int vwCurOffset;


//---------------------------------------------------------------------------//
// This is the function which gets called when an action is encounterd during
//		the conversion from binary to text.
//---------------------------------------------------------------------------//

void BinTextAction (fp, szActMessage, pheStruct, pheElement, wOffset, wIndent)
FILE		*fp;
char		*szActMessage;	// Message specified in control file.
PHASH		pheStruct;		// Structure the message was linked to.
PHASH		pheElement;		// Current element being written.
int			wOffset;		// Current offset.
int			wIndent;		// Indentation for formatting. 
{
	int		wCurT;
	int		wOffT;
	int		wT;

	wCurT = vwCurOffset;
	wOffT = vpbdSrc->wOffset;

	// Take no action for header.
	if (!strncmp (szActMessage, "HDR", 3))
		return;

	// An OCD was encountered.
	if (!strcmp (szActMessage, "ACT_OCD_TYPE"))
		{
		// All are heap entries so process the offset.
		if (!(wOffset = GetHeapOffset (wOffset)))
			return;

		// Output a heap marker.
		for (wT = 0; wT < wIndent + 6; wT++)
			fputc (' ', fp);
		fprintf (fp, "--Heap Entry Number = %d;--\n", GetBTHeapCt (wOffset));

		// Output the OCD.
		OutputOCD (fp, wOffset, wIndent);
		}
	// A Null terminated list was encountered.
	else if (!strcmp (szActMessage, "ACT_NULL_TERM_LIST")
			|| !strcmp (szActMessage, "ACT_FONT_PORT")
			|| !strcmp (szActMessage, "ACT_ORG_TEXT_COLOR"))
		{
		// All are heap entries so process the offset.
		if (!(wOffset = GetHeapOffset (wOffset)))
			return;

		// Output the heap marker.
		for (wT = 0; wT < wIndent + 6; wT++)
			fputc (' ', fp);
		fprintf (fp, "--Heap Entry Number = %d;--\n", GetBTHeapCt (wOffset));

		// Output the list.
		OutputNullList (fp, "NULL_LIST", wOffset, wIndent);
		}
	else if (!strcmp (szActMessage, "ACT_ORG_PLANE_COLOR"))
		{
		if (!(wOffset = GetHeapOffset (wOffset)))
			return;

		for (wT = 0; wT < wIndent + 6; wT++)
			fputc (' ', fp);
		fprintf (fp, "--Heap Entry Number = %d;--\n", GetBTHeapCt (wOffset));

if (vwOldFormat)
		OutputCountList (fp, "PLANE_COLOR", wOffset, wIndent, 4);
else
		OutputCountList (fp, "PLANE_COLOR", wOffset, wIndent, 5);

		}


	vwCurOffset = wCurT;
	vpbdSrc->wOffset = wOffT;

}

unsigned char	*pchHeap = NULL;
int				iHeapIndex = 0;

//---------------------------------------------------------------------------//
// This is the function which gets called when an action is encounterd during
//		the conversion from text to binary.
//---------------------------------------------------------------------------//

BOOL TextBinAction (fpSrc, fpDest, szActMessage, pheStruct, wFileOffset,
		szzBuffer, fType)
FILE		*fpSrc;
FILE		*fpDest;
char		*szActMessage;
PHASH		pheStruct;
int			wFileOffset;
char		*szzBuffer;
BYTE		fType;
{
	char		*strchr ();
	void		*calloc ();
	BYTE		chData [SMALL_LINE];
	char		szzElemName [MED_LINE];
	char		szzOther [MED_LINE];
	char		szzValue [MED_LINE];
	char		chLimit;
	int			wHeapNum;
	int			wOffset;
	short		sValue;
	long		loHeap;
	char		*szT;
	int			iSav;
	int			fReset = 0;
	int			wT;

	if (vwOldFormat && !strncmp (szActMessage, "HDR", 3))
		return (TRUE);

	// This is done befor the #control section is read.
	if (!strcmp (szActMessage, "ACT_FIRST_CALL"))
		{
		// Setup a buffer area for the data header.
		AllocNewBinary (NULL, NULL, "Buffer", "DATAHDR\0");
		SetSourceBuffer (NULL, NULL, "Buffer", NULL);
		SetDestBuffer (NULL, NULL, "Buffer", NULL);
		MarkPosition (NULL, "DATAHDR\0", "Header", "1\0");
		return (TRUE);
		}

	// This section takes care of the header information.
	if (!strncmp (szActMessage, "HDR", 3))
		{
		sprintf (szzElemName, "Header . rghe [ %s ] . sCount", szActMessage+4);
		SzzFromSz (szzElemName);

		wOffset = GetElemOffset (szzElemName, NULL, -1, GEO_COOKED);

		if ((*((int *)((char *)vpbdSrc->pvData + wOffset)))++ == 0)
			{
			sprintf (szzElemName, "Header . rghe [ %s ] . sOffset",
					szActMessage + 4);
			SzzFromSz (szzElemName);

			wOffset = GetElemOffset (szzElemName, NULL, -1, GEO_COOKED);
			*((int *)((char *)vpbdSrc->pvData + wOffset)) = wFileOffset;
			}

		return (TRUE);
		}


	// This happens last.  First the heap is output to the binary file
	//		and then the file is backed up and the header info is written.
	if (!strcmp (szActMessage, "ACT_LAST_CALL"))
		{
		if (!pchHeap)
			return (TRUE);

		if (vwCurOffset % 16)
			{
			wOffset = 16 - (vwCurOffset % 16);
			while (wOffset--)
				{
				fputc (0, fpDest);
				vwCurOffset++;
				}
			}
		fwrite (pchHeap, 1, iHeapIndex, fpDest);

		if (vwOldFormat)
			return (TRUE);

		sprintf (szzOther, "Header . loHeap");
		SzzFromSz (szzOther);
		wOffset = GetElemOffset (szzOther, NULL, -1, GEO_COOKED);

		// Write Heap offset value.
		fseek (fpDest, (long)wOffset, SEEK_SET);
		loHeap = (int)vwCurOffset;
		fwrite (&loHeap, 4, 1, fpDest);

		sValue = (short)GetValue ("MAXHE\0", 1);

		// Write the offset and count for all of the rghe array elems.
		for (wT = 0; wT < sValue; wT++)
			{
			sprintf (szzOther, "Header . rghe [ %d ] . sOffset", wT);
			SzzFromSz (szzOther);
			wOffset = GetElemOffset (szzOther, NULL, -1, GEO_COOKED);

			fseek (fpDest, (long)wOffset, SEEK_SET);
			fwrite ((char *)vpbdSrc->pvData + wOffset, 2, 1, fpDest);

			sprintf (szzOther, "Header . rghe [ %d ] . sCount", wT);
			SzzFromSz (szzOther);
			wOffset = GetElemOffset (szzOther, NULL, -1, GEO_COOKED);

			fseek (fpDest, (long)wOffset, SEEK_SET);
			fwrite ((char *)vpbdSrc->pvData + wOffset, 2, 1, fpDest);
			}

		return (TRUE);
		}


	// Get the value that was input.
	ReadValue (&sValue, szzBuffer, TF_INT | TFF_SHORT);

	if (sValue == -1)
		return (TRUE);

	// Get past the current line.
	my_fgets (szzBuffer, MAX_LINE, fpSrc);

	if (!(szT = strchr (szzBuffer, '=')))
		{
		my_fgets (szzBuffer, MAX_LINE, fpSrc);
		szT = strchr (szzBuffer, '=');
		}

	// Get the heap marker number.
	if (szT++)
		{
		sscanf (szT, "%d", &wHeapNum);
		}
	else
		{
		ErrorMsg ("TextBinAction: Improper Line Format.", NON_FATAL);
		return (TRUE);
		}

	// Find the offset associated with that number.
	sValue = (short)GetTBHeapOff (iHeapIndex, wHeapNum);

	// Write out the offset in the proper format.
	ReadValue (chData, WriteValue (&sValue, TF_INT | TFF_SHORT), fType);
	fWrite (chData, TypeSize (fType), 1, fpDest);

	if ((int)sValue != iHeapIndex)
		{
		fReset = 1;
		iSav = iHeapIndex;
		iHeapIndex = (int)sValue;
		}

	// Is this the first entry then allocate a 1K heap.
	if (!pchHeap)
		{
		if ((pchHeap = calloc (1024, 1)) == NULL)
			{
			ErrorMsg ("TextBinAction: Cannot Allocate Memory For Heap.",
					FATAL);
			return (FALSE);
			}
		}

	if (!strcmp (szActMessage, "ACT_OCD_TYPE"))
		{
		InputOCD (fpSrc, fpDest, szzBuffer);
		}
	else if (!strcmp (szActMessage, "ACT_NULL_TERM_LIST")
			|| !strcmp (szActMessage, "ACT_ORG_TEXT_COLOR")
			|| !strcmp (szActMessage, "ACT_ORG_PLANE_COLOR")
			|| !strcmp (szActMessage, "ACT_FONT_PORT"))
		{
		*(ReadUnit (fpSrc, szzBuffer, MAX_LINE, "=", &chLimit, NULL)) = '\0';

		// Place a one before the null term array.
if (vwOldFormat)
		if (!strcmp (szActMessage, "ACT_FONT_PORT"))
			{
			pchHeap [iHeapIndex++] = 1;
			pchHeap [iHeapIndex++] = 0;
			}

		iHeapIndex += ReadLineData (fpSrc, pchHeap + iHeapIndex, szzBuffer,
				GetTypeFlag (szzBuffer));

		// Add NULL terminator.
if (vwOldFormat)
		if (!strcmp (szActMessage, "ACT_ORG_PLANE_COLOR"))
			{
			pchHeap [iHeapIndex++] = 0;
			pchHeap [iHeapIndex++] = 0;
			}
		}
	if (fReset)
		iHeapIndex = iSav;

	return (FALSE);

}

InputOCD (fpSrc, fpDest, szzBuffer)
FILE *fpSrc;
FILE *fpDest;
char *szzBuffer;
{
	char	chLimit;
	int		wT;
	BYTE	fType;
	short	sCount = 0; 
	char	*szT;

	my_fgets (szzBuffer, MAX_LINE, fpSrc);

	do 
		{
		szT = ReadUnit (fpSrc, szzBuffer, MAX_LINE, "=}", &chLimit, NULL);
		if (chLimit != '=')
			break;

		if (!strcmp (szT, "rgchCmd"))
			{
			my_fgets (szzBuffer, MAX_LINE, fpSrc);
			iHeapIndex += ReadString (pchHeap + iHeapIndex, szzBuffer);
			continue;
			}

		if (!strcmp (szT, "sCount"))
			{
			*szT = '\0';

			fType = GetTypeFlag (szzBuffer);

			wT = ReadLineData (fpSrc, pchHeap + iHeapIndex, szzBuffer, fType);
			ReadValue (&sCount, WriteValue (pchHeap + iHeapIndex, fType),
					TF_INT | TFF_SHORT); 

			iHeapIndex += wT;
			continue;
			}

		*szT = '\0';

		fType = GetTypeFlag (szzBuffer);

		iHeapIndex += ReadLineData (fpSrc, pchHeap + iHeapIndex, szzBuffer,
				fType);

		} while (chLimit == '=');

	while (sCount--)
		{
		InputEXTCD (fpSrc, fpDest, szzBuffer);
		}
}

InputEXTCD (fpSrc, fpDest, szzBuffer)
FILE *fpSrc;
FILE *fpDest;
char *szzBuffer;
{
	char	chLimit;
	char	*szT;

	my_fgets (szzBuffer, MAX_LINE, fpSrc);
	my_fgets (szzBuffer, MAX_LINE, fpSrc);

	do 
		{
		szT = ReadUnit (fpSrc, szzBuffer, MAX_LINE, "=}", &chLimit, NULL);
		if (chLimit != '=')
			break;

		*szT = '\0';

		iHeapIndex += ReadLineData (fpSrc, pchHeap + iHeapIndex, szzBuffer,
				GetTypeFlag (szzBuffer));

		} while (chLimit == '=');
}


int ReadLineData (fpSrc, chData, szzBuffer, fType)
FILE	*fpSrc;
char	*chData;
char	*szzBuffer;
BYTE	fType;
{
	char	chLimit;
	int		wCount = 0;

	do	
	{
		ReadUnit (fpSrc, szzBuffer, MAX_LINE, " \t\n\r(;", &chLimit, NULL);

		if ((chLimit == ';') && !*szzBuffer)
			return (wCount);

		if (chLimit == '(')
			{
			ReadUnit (fpSrc, szzBuffer, MAX_LINE, ");", &chLimit, NULL);
			continue;
			}
		else
			{
			ReadValue (chData + wCount, szzBuffer, fType);
			}

		wCount += TypeSize (fType);

		} while (chLimit && (chLimit != ';'));

	return (wCount);
}



void OutputOCD (fp, wOffset, wIndent)
FILE	*fp;
int		wOffset;
int		wIndent;
{
	PHASH	pheElem;
	int		wHeapCount;
	int		wType = 0;
	int		wLength = 0;
	int		sCount = 0;
	BYTE	fType;

	if ((pheElem = TrueType (GetHashEntry ("CD"))) == NULL)
		{
		ErrorMsg ("OutputOCD: Cannot Find CD Structure.", NON_FATAL);
		return;
		}

	vpbdSrc->wOffset = wOffset;

	pheElem = pheElem->pvPointer;

	for (sCount = 0; sCount < wIndent + 8; sCount++)
		fputc (' ', fp);
	sCount = 0;
	fprintf (fp, "struct tagCD {\n");


	while (pheElem)
		{
		fType = GetTypeFlag (pheElem->szzString);

		if (!strcmp (pheElem->szName, "fType"))
			{
			wType = GetOffValue (vpbdSrc->wOffset, fType);
			}
		else if (!strcmp (pheElem->szName, "sCount"))
			{

if (vwOldFormat)
	{
			WriteElem (fp, pheElem, wIndent+4, 20, NULL, WRLN_NO_OFFSET |
					WRLN_NO_VALUE);
			if (wType)
				{
				fprintf (fp, " 0001;\n");
				sCount = 1;
				}
			else
				{
				fprintf (fp, " 0000;\n");
				sCount = 0;
				}
			pheElem = pheElem->pheNextEntry;
			continue;
	}

			sCount = GetOffValue (vpbdSrc->wOffset, fType);
			}
		else if (!strcmp (pheElem->szName, "wLength"))
			{
			wLength = GetOffValue (vpbdSrc->wOffset, fType);
			}
		else if (!strcmp (pheElem->szName, "rgchCmd"))
			{
			WriteElem (fp, pheElem, wIndent+4, 20, NULL, WRLN_NO_OFFSET |
					WRLN_NO_VALUE);
			WriteString (fp, (char *)vpbdSrc->pvData + vpbdSrc->wOffset,
					wLength);
			vpbdSrc->wOffset += wLength;
			pheElem = pheElem->pheNextEntry;
			continue;
			}

		WriteElem (fp, pheElem, wIndent+4, 20, NULL, WRLN_NO_OFFSET);
		pheElem = pheElem->pheNextEntry;
		}

	for (wLength = 0; wLength < wIndent + 8; wLength++)
		{
		fputc (' ', fp);
		}
	fprintf (fp, "} Command_Desc;\n");

	if ((pheElem = TrueType (GetHashEntry ("EXTCD"))) == NULL)
		{
		ErrorMsg ("OutputOCD: Cannot Find EXTCD Structure.", NON_FATAL);
		return;
		}

	while (sCount--)
		{
		OutputExtCD (fp, pheElem, wIndent + 4);
		}
}


OutputExtCD (fp, pheElem, wIndent)
FILE	*fp;
PHASH	pheElem;
int		wIndent;
{
	int		wT;

	for (wT = 0; wT < wIndent + 6; wT++)
		fputc (' ', fp);
	fprintf (fp, "struct tagEXTCD {\n");


	pheElem = pheElem->pvPointer;

	while (pheElem)
		{
if (vwOldFormat)
		if (!strcmp (pheElem->szName, "sPreAdd"))
			{
			WriteElem (fp, pheElem, wIndent + 2, 20, NULL, WRLN_NO_OFFSET |
					WRLN_NO_VALUE);
			fprintf (fp, " 0000;\n");
			pheElem = pheElem->pheNextEntry;
			continue;
			}

		WriteElem (fp, pheElem, wIndent + 2, 20, NULL, WRLN_NO_OFFSET);
		pheElem = pheElem->pheNextEntry;
		}

	for (wT = 0; wT < wIndent + 6; wT++)
		fputc (' ', fp);
	fprintf (fp, "} Extended_CD;\n");

}

void OutputNullList (fp, szName, wOffset, wIndent)
FILE	*fp;
char	*szName;
int		wOffset;
int		wIndent;
{
	char	szBuffer [MAX_LINE];

	vpbdSrc->wOffset = wOffset;

	sprintf (szBuffer, "short %s", szName);

	WriteLine (fp, szBuffer, TF_INT | TFF_SHORT, 1, NULL, wIndent + 4, 0, NULL,
			WRLN_NO_OFFSET | WRLN_NULL_TERM);
}

void OutputCountList (fp, szName, wOffset, wIndent, wCount)
FILE	*fp;
char	*szName;
int		wOffset;
int		wIndent;
{
	char	szBuffer [MAX_LINE];

	vpbdSrc->wOffset = wOffset;

	sprintf (szBuffer, "short %s", szName);

	WriteLine (fp, szBuffer, TF_INT | TFF_SHORT, wCount, NULL, wIndent + 4, 0,
			NULL, WRLN_NO_OFFSET);
}


// These are the string input and output routines.  If changing one, be sure
// 		to change both.

WriteString (fp, pchString, wLength)
FILE	*fp;
char	*pchString;
int		wLength;
{
	fprintf (fp, "\"");
	while (wLength--)
		{
		if (isprint (*pchString))
			{
			if (*pchString == '\\' || *pchString == '\"')
				fputc ('\\', fp);
			fputc (*pchString, fp);
			}
		else
			{
			fprintf (fp, "\\%03u", *pchString);
			}
		pchString++;
		}
	fprintf (fp, "\"\n");
}


int ReadString (pchData, szString)
char	*pchData;
char	*szString;
{
	int	wT;
	int	wCount = 0;

	while (*szString++ != '\"')
		;

	while (1)
		{
		if (*szString != '\\')
			{
			if (*szString == '\"')
				break;
			*pchData++ = *szString++;
			wCount++;
			continue;
			}
		szString++;
		if ((*szString == '\\') || (*szString == '\"'))
			{
			*pchData++ = *szString++;
			wCount++;
			continue;
			}
		sscanf (szString, "%3u", &wT);
		*pchData++ = (char)wT;
		wCount++;
		szString += 3;
		}

	return (wCount);
}


int GetHeapOffset (wOffset)
int		 wOffset;
{
	static int	wHeapOffset = 0;
	static BYTE	fType;

	if (!wHeapOffset)
		wHeapOffset = GetValue ("Header\0.\0loHeap\0", 0);

	if (!fType)
		fType = GetTypeFlag ("OCD\0");

	wOffset = GetOffValue (wOffset, fType);
	if (wOffset == -1)
		return (0);
	return (wHeapOffset + wOffset);
}


int GetOffValue (wOffset, fType)
int		wOffset;
BYTE	fType;
{
	// Return value according to the type of the variable.
	if ((fType & 7) == (TF_CHAR))
		return ((int)*((char *)vpbdSrc->pvData + wOffset));

	if ((fType & 7) == TF_INT)
		{
		// LONG INT.
		if (fType & TFF_LONG)
			return ((int)*((long *)((char *)vpbdSrc->pvData + wOffset)));

		// SHORT INT.
		if (fType & TFF_SHORT)
			return ((int)*((short *)((char *)vpbdSrc->pvData + wOffset)));
		}

	ErrorMsg ("GetOffValue: OCD Not Of Integer Type.", NON_FATAL);

	return (0);
}


int GetBTHeapCt (wOffset)
int	wOffset;
{
	int wT;

	for (wT = 0; wT < iMarkIndex; wT++)
		{
		if (wOffMarkers [wT] == wOffset)
			return (wT + 1);
		}

	wOffMarkers [iMarkIndex++] = wOffset;

	return (iMarkIndex);
}


int GetTBHeapOff (wOffset, wCount)
int	wOffset;
int	wCount;
{
	int wT;

	if (!iMarkIndex)
		{
		for (wT = 0; wT < MAX_OCDS_PRESENT; wT++)
			wOffMarkers [wT] = -1;
		iMarkIndex = 1;
		}

	if (wOffMarkers [wCount] == -1)
		wOffMarkers [wCount] = wOffset;

	return (wOffMarkers [wCount]);
}











