//---------------------------------------------------------------------------//
// Filename:	command.c               
//									    
// This file contains the commands executed in the #command section.
//	   
// Created: 7/13/90 t-davema
// Compiler: Microsoft C5.1
//	
//---------------------------------------------------------------------------//


#include "cvt.h"
#include <ctype.h>






//---------------------------------------------------------------------------//
// MarkPosition: This function is used to mark a section of the binary data
//		with a logical name without actually writing the data to file.
//		This function makes a DATA entry in the hash table with the marker
//		name and the current data offset.  It also increments the current
//		position by the size of the structure being marked.
//		Return: TRUE - worked   FALSE - illegal structure.
//---------------------------------------------------------------------------//
// Control command: MarkPosition (struct_type, mark_name, struct_count);
//---------------------------------------------------------------------------//

BOOL MarkPosition (fpCallCheck, szStructType, szMarker, szzStructCnt)
FILE		*fpCallCheck;			// Current text file position.
char		*szStructType;
char		*szMarker;
char		*szzStructCnt;
{
	PHASH	pheTrueSt;		// Pointer to actual header, not typedef.
	PHASH	pheMarker;		// Pointer to marker structure.
	long	lValue;

	// Get the size of the array of structures.
	if (szzStructCnt == NULL || !(lValue = GetValue (szzStructCnt, 0)))
		szzStructCnt = NULL;

	// Make DATA entry.
	if (pheMarker = MakeHashEntry(szMarker, HF_MARKER, 0, szzStructCnt,
			szStructType, vpbdSrc))
		{
		pheMarker->fHFlag |= HFF_EVALUATED;
		pheMarker->lValue = (long)vpbdSrc->wOffset;
		}
	else
		return (FALSE);

	// If this has a value then the call was from the control file.
	if (fpCallCheck)
		if (szStructType && *szStructType)
			{
			pheTrueSt = TrueType (GetHashEntry (szStructType));

			if (!pheTrueSt)
				{
				sprintf (szError, "MarkPosition: Invalid Structure \"%s\"",
						szStructType);
				ErrorMsg (szError, NON_FATAL);
				return (FALSE);
				}

			// Increment current position by size times number of structures.
			if ((pheTrueSt->fHFlag & 7) == HF_STRUCTURE)
				lValue = (long)StSize (pheTrueSt) * lValue;
			else
				lValue = (long)UnSize (pheTrueSt) * lValue;

			vpbdSrc->wOffset += (int)lValue;
			}

	return (TRUE);
}




//---------------------------------------------------------------------------//
// WriteStruct: This function is the control function for all of the text
//		output.  It determines whether to parse the argument as a structure
//		or a union and calls WriteSt () and WriteUn () respectively.  
//		This function calls MarkPosition () to increment the current position
//		and make a marker entry.
//		Return: FALSE - wValue == 0  else Whatever MarkPosition () returns.
//---------------------------------------------------------------------------//
// Control command: WriteStruct (struct_type, marker_name, struct_count);
//---------------------------------------------------------------------------//

BOOL WriteStruct (fpAscii, szStructType, szMarker, szzStructCnt)
FILE		*fpAscii;			// Current text file position.
char		*szStructType;
char		*szMarker;
char		*szzStructCnt;
{
	BINDATA		bdFakeData;		// Storage for altered data.
	HASH		heStruct;		// Storage for fake hash entry.
	PBINDATA	pbdSav;			// Save pointer to old data

	// Initialize fake hash entry.
	heStruct.fHFlag = HF_COMMAND;
	heStruct.szName = szMarker;
	heStruct.szzValue = szzStructCnt;
	heStruct.szzString = szStructType;
	heStruct.pvPointer = NULL;
	heStruct.pheDepends = NULL;
	heStruct.pheNextEntry = NULL;

	if (!GetValue (szzStructCnt, 0))
		return (FALSE);

	// Make marker entry and increment current position.
	if (szMarker && *szMarker)
		MarkPosition (NULL, szStructType, szMarker, szzStructCnt);

	// Word align the structure.
	vpbdSrc->wOffset = AlignOffset (vpbdSrc->wOffset);

	// Write as structure or union.
	if (GetTypeFlag (szStructType) == TF_STRUCTURE) 
		{
		WriteSt (fpAscii, &heStruct, 0, NULL, 0);
		}
	else
		{
		WriteUn (fpAscii, &heStruct, 0, NULL, 0);
		}

	// Add a blank line after the array of structures.
	my_fputc ('\n', fpAscii);

	return (TRUE);
}




//---------------------------------------------------------------------------//
// ReplaceStruct: This function takes two structres, finds what elements the
//		structures have in common and copies that data over using
//		AssignElement ().
//---------------------------------------------------------------------------//
// Control command: ReplaceStruct (new_struct, NULL, old_struct);
//---------------------------------------------------------------------------//

BOOL ReplaceStruct (fpAscii, szNewStruct, szNotUsed, szOldStruct)
FILE		*fpAscii;			// Current text file position.
char		*szNewStruct;
char		*szNotUsed;
char		*szOldStruct;
{
	char	szzDest [MAX_LINE];
	char	szzSrc [MAX_LINE];
	BYTE	fSrcType;		// Type of the element to be copied.
	BYTE	fDestType;
	PHASH	pheSav;			// Pointer to the element to be copied.
	PHASH	pheSrc;
	PHASH	pheDest;
	int		wSrcLen;		// Length of string holding structure name.
	int		wDestLen;

	// Copy to buffers so that the strings can be operated on.
	SzzCpy (szzSrc, szOldStruct);
	SzzCpy (szzDest, szNewStruct);

	// Check if the count of either structure array is zero.
	if (GetElemOffset (szzSrc, &pheSrc, -1, GEO_RAW) == -1)
		return (FALSE);

	if (GetElemOffset (szzDest, &pheDest, -1, GEO_RAW) == -1)
		return (FALSE);


	// Get the structure header or marker.
	pheSrc = TrueType (pheSrc);
	pheDest = TrueType (pheDest);

	if (!pheSrc)
		{
		sprintf (szError, "ReplaceStruct: Cannot Find Structure \"%s\"",
				szzSrc);
		ErrorMsg (szError, NON_FATAL);
		return (FALSE);
		}

	if (!pheDest)
		{
		sprintf (szError, "ReplaceStruct: Cannot Find Structure \"%s\"",
				szzDest);
		ErrorMsg (szError, NON_FATAL);
		return (FALSE);
		}

	// Form the string with the sturcture name and element name.
	SzzCat (szzSrc, ".");
	SzzCat (szzDest, ".");

	// Store length sans element.
	wSrcLen = SzzLen (szzSrc);
	wDestLen = SzzLen (szzDest);

	pheSav = pheSrc->pvPointer;

	// Loop through each element looking for a match.
	for(pheDest = pheDest->pvPointer; pheDest; pheDest = pheDest->pheNextEntry)
		{

		for (pheSrc = pheSav; pheSrc; pheSrc = pheSrc->pheNextEntry) 
			{
			if (!strcmp (pheDest->szName, pheSrc->szName))
				{
				// A match was found.  Decide if we need Assign or Replace.
				fDestType = GetTypeFlag (pheDest->szzString);
				fSrcType = GetTypeFlag (pheSrc->szzString);

				// Truncate string at element name.
				szzSrc [wSrcLen + 1] = '\0';
				SzzCat (szzSrc, pheSrc->szName);

				szzDest [wDestLen + 1] = '\0';
				SzzCat (szzDest, pheDest->szName);

				if ((fSrcType == TF_STRUCTURE || fSrcType == TF_UNION) &&
						(fDestType == fSrcType)) 
					{
					// Nested structure, replace.
					ReplaceStruct (fpAscii, szzDest, NULL, szzSrc);
					}
				else
					{
					// Assign matching elements.
					AssignElement (fpAscii, szzDest, NULL, szzSrc);
					}
				}
			}
		}

	return (TRUE);
}




//---------------------------------------------------------------------------//
// Control command: AssignElement (new_element, NULL, old_element);
//---------------------------------------------------------------------------//

BOOL AssignElement (fpNotUsed, szNewElem, szNotUsed, szOldElem)
FILE		*fpNotUsed;			// Current text file position.
char		*szNewElem;
char		*szNotUsed;
char		*szOldElem;
{
	STRUCT_CT	rgscDest [MAX_STRUCT];	// Structure holding Elem info.
	STRUCT_CT	rgscSrc [MAX_STRUCT];
	int			wSOffset;				// Offset of Source Element.
	int			wDOffset;
	int			wSDepth;				// Depth of element nesting.
	int			wDDepth;
	BYTE		fSType;					// Type of the element.
	BYTE		fDType;
	int			wCount;
	int 		wT;

	// Setup all of the information about the element.
	fSType = AESetup (rgscSrc, szOldElem, &wSDepth);

	// Setup info and return if the array is zero.
	if (!(fDType = AESetup (rgscDest, szNewElem, &wDDepth)))
		return (TRUE);

	while (1)
		{
		// Get current offset from beginngin of data segment.
		wSOffset = AEGetOffset (rgscSrc, wSDepth);

		// Get current offset from beginngin of data segment.
		wDOffset = AEGetOffset (rgscDest, wDDepth);

		// Check that the range is valid.
		if (wDOffset >= (int)vpbdDest->lLength)
			{

			sprintf (szError, "AssignElement: Destination Offset [%d] Has "
					"Exceeded Length [%d] For Element: ", wDOffset,
					(int)vpbdDest->lLength);
			SzFromSzzCat (szError, szNewElem);
			ErrorMsg (szError, NON_FATAL);
			return (FALSE);

			}
		// Check that the range is valid.
		else if (wSOffset >= (int)vpbdSrc->lLength)
			{

			sprintf (szError, "AssignElement: Source Offset [%d] Has "
					"Exceeded Length [%d] For Element: ", wSOffset,
					(int)vpbdSrc->lLength);
			SzFromSzzCat (szError, szOldElem);
			ErrorMsg (szError, NON_FATAL);
			return (FALSE);

			}
		// Both ranges were valid so do copy.
		else if (fSType == TF_STRUCTURE || fSType == TF_UNION)
			{

			// If they are structures of the same size then copy directly.
			if (rgscSrc [wSDepth].wSize == rgscDest [wDDepth].wSize)
				{
				memmove ((char *)vpbdDest->pvData + wDOffset,
						(char *)vpbdSrc->pvData + wSOffset,
						rgscSrc [wSDepth].wSize);
				}
			else
				{
				ErrorMsg ("AssignElement: Can't Copy Structs Of Different Size"
						, NON_FATAL);
				return (FALSE);
				}
			}
		else
			{
			// Otherwise copy the each element individually.
			CopyValue ((char *)vpbdDest->pvData + wDOffset,
					(char *)vpbdSrc->pvData + wSOffset, fDType, fSType);
			}


		// Increment the destination by one and check for roll over type.
		switch (AEIncCount (rgscDest, wDDepth))
			{
			// No roll over occured. 
			case 0:
				// Increment the source by one and check for roll over.
				if (AEIncCount (rgscSrc, wSDepth))
					// Roll over occured, inc dest until it rolls over.
					while (!(wT = AEIncCount (rgscDest, wDDepth)))
						;
				// If dest roll over type was 2 then return.
				if (wT == 2)
					return (TRUE);
				break;

			// Roll over of the bottom element occured.
			case 1:
				// Increment the source until roll over occurs.
				while (!AEIncCount (rgscSrc, wSDepth))
					;
				break;

			// Roll over of the highest level element occured, copy done.
			case 2:
				return (TRUE);
			}
		}
}




//---------------------------------------------------------------------------//
// SetValue: This function sets the value of a define or a variable to a 
//		constant value.  The old value, if any, is destroyed and the new
//		value is computed on the spot and stored in the structure entry.
//---------------------------------------------------------------------------//
// Control command: SetValue (variable | element, NULL, new_value);
//---------------------------------------------------------------------------//

BOOL SetValue (fpNotUsed, szVar_Elem, szNotUsed, szzValue)
FILE		*fpNotUsed;			// Current text file position.
char		*szVar_Elem;
char		*szNotUsed;
char		*szzValue;
{
	PHASH		pheVariable;
	STRUCT_CT	rgscElem [MAX_STRUCT];	// Element information.
	PHASH		pheElem;
	int			wOffset;
	int			wDepth;					// Depth of elem nesting.
	char		chSpace [SMALL_LINE];
	char		szVal [SMALL_LINE];
	BYTE		fType;
	BYTE		fT;


	// Special case.  They want to set the value of the offset.
	if (!strcmp (szVar_Elem, "_OFFSET"))
		{
		vpbdSrc->wOffset = (int)GetValue (szzValue, 0);
		return (TRUE);
		}

	// Special case.  They want to set the value of the length.
	if (!strcmp (szVar_Elem, "_LENGTH"))
		{
		vpbdSrc->lLength = GetValue (szzValue, 0);
		return (TRUE);
		}

	pheVariable = GetHashEntry (szVar_Elem);

	if (!pheVariable)
		{
		sprintf (szError, "SetValue: Cannot Find Variable \"%s\"", szVar_Elem);
		ErrorMsg (szError, NON_FATAL);
		return (FALSE);
		}

	switch (pheVariable->fHFlag & 7)
		{

		// This is a simple variable set.
		case HF_DEFINE:

			if (pheVariable->fHFlag & HFF_VARIABLE)
				{
				// Save the value.
				pheVariable->lValue = GetValue (szzValue, 0);
				pheVariable->fHFlag |= HFF_EVALUATED;
				break;
				}
			else
				{
				sprintf (szError, "SetValue: \"%s\" Not A Variable, Cannot Set"
						, szVar_Elem);
				ErrorMsg (szError, NON_FATAL);
				return (FALSE);
				}

		// They are setting a structure element to a constant value.
		case HF_MARKER:

			if (*szzValue == '.')
				{
				sprintf (szVal, "0.%s", NextArg (szzValue));
				}
			else if ((*NextArg (szzValue) == '.') && isdigit (*NextArg (NextArg
					(szzValue))))
				{
				sprintf (szVal, "%s.%s", szzValue,
						NextArg (NextArg (szzValue)));
				}
			else
				{
				sprintf (szVal, "%ld", GetValue (szzValue, 0));
				}

			// Setup and return if there are zero arrays.
			if (!(fType = AESetup (rgscElem, szVar_Elem, &wDepth)))
				return (TRUE);

			// Set to decimal because sprintf uses "%ld".
			fT = vpgfOpts->bitDecimal;
			vpgfOpts->bitDecimal = 1;

			// Setup fake data to copy from.
			ReadValue (chSpace, szVal, fType);

			vpgfOpts->bitDecimal = fT;

			do
				{
				// Get offset of this element.
				wOffset = AEGetOffset (rgscElem, wDepth);

				// Make sure it is in valid range.
				if (wOffset < (int)vpbdDest->lLength)
					CopyValue ((char *)vpbdDest->pvData + wOffset, chSpace,
							fType, fType);
				else
					{
					sprintf (szError, "SetValue: Offset [%d] Has Exceeded "
							"Length [%d].", wOffset, (int)vpbdDest->lLength);
					ErrorMsg (szError, NON_FATAL);
					return (FALSE);
					}

				// Increment the destination by one and check for roll over.
				} while (AEIncCount (rgscElem, wDepth) != 2);


			break;


		default:

			strcpy (szError, "SetValue: Can Only Set The Value Of A ");
			strcat (szError, "Variable Or Marked Element: ");
			SzFromSzzCat (szError, szVar_Elem);
			ErrorMsg (szError, NON_FATAL);
			return (FALSE);

		}

	return (TRUE);
}



//---------------------------------------------------------------------------//
// Control command: LoadDataFile (buffer_name, file_name, NULL);
//---------------------------------------------------------------------------//

BOOL LoadDataFile (fpNotUsed, szBufferName, szFileName, szzNotUsed)
FILE		*fpNotUsed;			// Current text file position.
char		*szBufferName;
char		*szFileName;
char		*szzNotUsed;
{
	void			*calloc ();
	PBINDATA		pbdNewData;
	PBINDATA		pbdSav;

	// Allocate buffer the size of the file.
	if ((pbdNewData = calloc (sizeof (BINDATA), 1)) == NULL)
		{
		ErrorMsg ("LoadDataFile: Cannot Allocate Memory For Header.", FATAL);
		return (FALSE);
		}

	vpbdSrc = pbdNewData;
	ReadBinaryFile (szFileName);

	MakeHashEntry (szBufferName, HF_MARKER, 0, NULL, NULL, pbdNewData);

	return (TRUE);
}



//---------------------------------------------------------------------------//
// Control command: AllocNewBinary (NULL, buffer_name, buffer_size);
//---------------------------------------------------------------------------//

BOOL AllocNewBinary (fpNotUsed, szNotUsed, szBufferName, szzBufSize)
FILE		*fpNotUsed;			// Current text file position.
char		*szNotUsed;
char		*szBufferName;
char		*szzBufSize;
{
	PHASH			MakeHashEntry ();
	long			GetValue ();
	void			*calloc ();
	PBINDATA		pbdNewData;

	// Allocate a header for the new data.
	if ((pbdNewData = calloc (sizeof (BINDATA), 1)) == NULL)
		{
		ErrorMsg ("AllocNewBinary: Cannot Allocate Memory For Header.", FATAL);
		return (FALSE);
		}

	// Get the requested length.
	pbdNewData->lLength = GetValue (szzBufSize, 0);

	pbdNewData->wOffset = 0;

	// Allocate buffer of the requested size.
	if ((pbdNewData->pvData = calloc ((size_t)pbdNewData->lLength + 10, 1)) ==
			NULL)
		{
		ErrorMsg ("AllocNewBinary: Cannot Allocate Memory For Data.", FATAL);
		return (FALSE);
		}

	// Mark that position and store pointer to BINDATA structure.
	MakeHashEntry (szBufferName, HF_MARKER, 0, NULL, NULL, pbdNewData);

	return (TRUE);
}


//---------------------------------------------------------------------------//
// SetSourceBuffer: Sets the global source buffer to the buffer stored
// 		under the requested name.
//---------------------------------------------------------------------------//
// Control command: SetSourceBuffer (NULL, buffer_name, NULL);
//---------------------------------------------------------------------------//

BOOL SetSourceBuffer (fpNotUsed, szNotUsed, szBufferName, szzNotUsed)
FILE		*fpNotUsed;			// Current text file position.
char		*szNotUsed;
char		*szBufferName;
char		*szzNotUsed;
{
	PHASH		pheT;

	if (!szBufferName || !strcmp (szBufferName, "_DEFAULT"))
		{
		vpbdSrc = vpbdDefault;
		return (TRUE);
		}

	if ((pheT = GetHashEntry (szBufferName)) == NULL)
		{
		ErrorMsg ("SetSourceBuffer: Buffer Has Not Been Allocated Yet.",
				NON_FATAL);
		return (FALSE);
		}

	// Set the source buffer.
	vpbdSrc = pheT->pvPointer;

	return (TRUE);
}




//---------------------------------------------------------------------------//
// Control command: SetDestBuffer (NULL, buffer_name, NULL);
//---------------------------------------------------------------------------//

BOOL SetDestBuffer (fpNotUsed, szNotUsed, szBufferName, szzNotUsed)
FILE		*fpNotUsed;			// Current text file position.
char		*szNotUsed;
char		*szBufferName;
char		*szzNotUsed;
{
	PHASH		pheT;

	if (!szBufferName || !strcmp (szBufferName, "_DEFAULT"))
		{
		vpbdDest = vpbdDefault;
		return (TRUE);
		}

	if (!(pheT = GetHashEntry (szBufferName)))
		{
		ErrorMsg ("SetDestBuffer: Buffer Has Not Been Allocated Yet.",
				NON_FATAL);
		return (FALSE);
		}

	vpbdDest = pheT->pvPointer;

	return (TRUE);
}




//---------------------------------------------------------------------------//
// Write the specified byte for the specified count.
//---------------------------------------------------------------------------//
// Control command: WriteData (output_constant, marker_name, output_count);
//---------------------------------------------------------------------------//

BOOL WriteData (fpAscii, szzOutConst, szMarkerName, szzOutCount)
FILE		*fpAscii;			// Current text file position.
char		*szzOutConst;
char		*szMarkerName;
char		*szzOutCount;
{
	BINDATA		bdFakeData;
	PBINDATA	pbdSav;
	int			wCount;
	char		chValue;
	char		szString [MAX_LINE];
	char		rgchBuffer [MAX_LINE];

	// Make marker entry.
	if (szMarkerName && *szMarkerName)
		MarkPosition (NULL, NULL, szMarkerName, NULL);

	chValue = (char)GetValue (szzOutConst, 0);

	wCount = (int)GetValue (szzOutCount, 0);

	memset (rgchBuffer, chValue, MAX_LINE);

	bdFakeData.wOffset = 0;
	bdFakeData.lLength = wCount + 1;
	bdFakeData.pvData = rgchBuffer;

	pbdSav = vpbdSrc;
	vpbdSrc = &bdFakeData;

	// Output the data.
	if (wCount)
		{
		do
			{
			strcpy (szString, "unsigned char ");

			if (szMarkerName && *szMarkerName)
				strcat (szString, szMarkerName);
			else
				strcat (szString, "DATA");

			WriteLine (fpAscii, szString, TF_CHAR | TFF_UNSIGNED,
				wCount > MAX_LINE ? MAX_LINE : wCount, NULL, 0, 0, NULL, 0);

			} while ((wCount -= MAX_LINE) > 0);

		my_fputc ('\n', fpAscii);
		}


	vpbdSrc = pbdSav;

	return (TRUE);
}




//---------------------------------------------------------------------------//
// FlushData: This function outputs data from the current offset position
//		for either the specified count or until it reaches the end.
//---------------------------------------------------------------------------//
// Control command: FlushData (NULL, data_name, output_length | NULL);
//---------------------------------------------------------------------------//

BOOL FlushData (fpAscii, szzNotUsed, szDataName, szzOptLength)
FILE		*fpAscii;			// Current text file position.
char		*szzNotUsed;
char		*szDataName;
char		*szzOptLength;
{
	char	szString [MAX_LINE];
	int		wLength;

	strcpy (szString, "unsigned char ");

	if (szDataName && *szDataName)
		{
		// Make marker entry.
		MarkPosition (NULL, NULL, szDataName, NULL);
		strcat (szString, szDataName);
		}
	else
		strcat (szString, "FLUSHED_DATA");


	// If they have specified some length then output that much.
	//    else output what is left in the buffer.
	if (szzOptLength && *szzOptLength)
		{
		if (!(wLength = (int)GetValue (szzOptLength, 0)))
			return (TRUE);
		}
	else
		{
		if ((wLength = ((int)vpbdSrc->lLength - vpbdSrc->wOffset)) <= 0)
			return (TRUE);
		}

	WriteLine (fpAscii, szString, TF_CHAR | TFF_UNSIGNED, wLength, NULL, 0, 0,
			NULL, 0);

	my_fputc ('\n', fpAscii);

	return (TRUE);
}




//---------------------------------------------------------------------------//
// WarnUser: This command is used to warn the user of some event which
//		was detected in the control file.
//---------------------------------------------------------------------------//
// Control command: WarnUser (NULL, warning, warning_type);
//---------------------------------------------------------------------------//

BOOL WarnUser (fpAscii, szzNotUsed, szWarning, szzFatal)
FILE		*fpAscii;			// Current text file position.
char		*szzNotUsed;
char		*szWarning;
char		*szzFatal;
{
	int		fErrType = NON_FATAL;

	if (szzFatal)
		fErrType = (BYTE)GetValue (szzFatal, 0);

	sprintf (szError, "ControlFile: %s", szWarning);

	ErrorMsg (szError, fErrType);

	return (TRUE);
}





//---------------------------------------------------------------------------//
// The following functions are used by Assign element and SetValue.
//---------------------------------------------------------------------------//

BYTE AESetup (prgsc, szzElmStr, pwDepth)
PSTRUCT_CT	prgsc;
char		*szzElmStr;
int			*pwDepth;
{
	PHASH		pheElem;
	int			wCount;
	char		*szT;
	char		*szT2;
	ARRAY_CT	acT;
	int 		wT;

	pheElem = GetHashEntry (szzElmStr);

	if (!pheElem)
		{
		sprintf (szError, "AESetup: Cannot Find Structure \"%s\"",
				szzElmStr);
		ErrorMsg (szError, NON_FATAL);
		return (FALSE);
		}

	szT = szzElmStr;

	for (wCount = 0; *szzElmStr; wCount++)
		{
		if ((prgsc [wCount].wOffset = GetElemOffset (szT, &pheElem, wCount,
				GEO_RAW)) == -1)
			return (0);


		SupportArray (&prgsc [wCount].acArray, pheElem->szzValue, NULL,
				ARR_SETUP);

		szzElmStr = NextArg (szzElmStr);

		if (prgsc [wCount].fFixed = (*szzElmStr == '['))
			{
			SupportArray (&acT, szzElmStr, NULL, ARR_SETUP);

			for (wT = 0; prgsc [wCount].acArray.rgwTotal [wT]; wT++)
				{
				prgsc [wCount].acArray.rgwCount [wT] = acT.rgwTotal [wT];
				}
			if (!wT)
				return (0);
			}

		prgsc [wCount].wSize = ElemSize (pheElem);

		while (*(szzElmStr = NextArg (szT2 = szzElmStr)) && (*szT2 != '.'))
			;
		}

	if (pwDepth)
		*pwDepth = wCount - 1;

	while (--wCount)
		{
		prgsc [wCount].wOffset -= prgsc [wCount - 1].wOffset;
		}

	return (GetTypeFlag (pheElem->szzString));
}

int AEGetOffset (prgsc, wDepth)
PSTRUCT_CT	prgsc;
int			wDepth;
{
	int wOffset = 0;
	int	wArray;
	int	wCount;
	int	wArTot;
	int	wT;

	do
		{
		wOffset += prgsc [wDepth].wOffset;

		for (wArray = 0; prgsc [wDepth].acArray.rgwTotal [wArray]; wArray++)
			{
			wArTot = prgsc [wDepth].acArray.rgwCount [wArray];

			for (wT = wArray + 1; prgsc [wDepth].acArray.rgwTotal [wT]; wT++)
				{
				wArTot *= prgsc [wDepth].acArray.rgwTotal [wT];
				}

			wOffset += wArTot * prgsc [wDepth].wSize;
			}

		} while (wDepth--);

	return (wOffset);
}



BYTE AEIncCount (prgsc, wDepth)
PSTRUCT_CT	prgsc;
int			wDepth;
{
	int		wMaxDim;
	BYTE	fOverFlow = 0;

	do
		{
		if (!prgsc [wDepth].fFixed)
			{
			for (wMaxDim = 0; prgsc [wDepth].acArray.rgwTotal [++wMaxDim];)
				;
			while (wMaxDim--)
				{
				if (++prgsc [wDepth].acArray.rgwCount [wMaxDim] >=
						prgsc [wDepth].acArray.rgwTotal [wMaxDim])
					{
					prgsc [wDepth].acArray.rgwCount [wMaxDim] = 0;
					if (!wMaxDim)
						fOverFlow = 1;
					}
				else
					{
					fOverFlow = 0;
					break;
					}
				}
			}
		else
			{
			fOverFlow = 1;
			}

		if (!fOverFlow)
			break;

		if (!wDepth)
			fOverFlow = 2;

		} while (wDepth--);

	return (fOverFlow);
}


void CopyValue (pvDest, pvSrc, fDestType, fSrcType)
void	*pvDest;
void	*pvSrc;
BYTE	fDestType;
BYTE	fSrcType;
{
	char	*szVal;

	if (fDestType == fSrcType)
		{
		memmove (pvDest, pvSrc, TypeSize (fSrcType));
		}
	else
		{
		szVal = WriteValue (pvSrc, fSrcType);

		ReadValue (pvDest, szVal, fDestType);
		}
}
