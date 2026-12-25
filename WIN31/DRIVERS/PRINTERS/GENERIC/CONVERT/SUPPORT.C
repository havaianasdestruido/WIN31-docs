//---------------------------------------------------------------------------//
// Filename:	support.c               
//									    
//		This file contains all of the low level support routines for strings
//		and linked lists.
//	   
// Created: 7/20/90 t-davema
// Compiler: Microsoft C5.1
//	
//---------------------------------------------------------------------------//


#include <ctype.h>
#include "cvt.h"	// Generic File Filter header file.

#define OUTPUT_WIDTH	78  // Maximum width of a line in the output file.






//---------------------------------------------------------------------------//
// SupportArray: This function takes care of all array support.  This function
//		is first called with the flag ARR_SETUP and szBuffer pointing to
//		the szzArray string.  The function will set all the necessary values
//		in the structure passed to it.  On subsequent calls it will update 
//		the structure counter and store the current array string in szBuffer.
//		Return: With the ARR_SETUP flag - returns total size of array.
//			Otherwise it returns the current number of entries to write.
//---------------------------------------------------------------------------//

int SupportArray (pacArrayCt, szBuffer, ppheDepends, fFlag)
PARRAY_CT	pacArrayCt;			// Pointer to structure to store array data.
char		*szBuffer;			// Buffer to store output string.
PHASH		*ppheDepends;		// Pointer set to depend value, if any.
BYTE		fFlag;				// ARR_SETUP || ARR_ONE || ARR_DATA.
{
	int				wNumWrite = 1;		// How many to write.
	int				wNumDim;			// Index to last arg.
	int				wCount;				// Loop counter.
	int				wArgs;				// How many args are present.
	PHASH			pheT;
	char			*szT;
	int				wT;	

	// This is the first call, setup the structure with array info.
	if (fFlag == ARR_SETUP)
		{
		pacArrayCt->wNotArray = 0;

		// This is not an array so setup for one value.
		if ((szBuffer == NULL) || (*szBuffer == ':'))
			{
			pacArrayCt->rgpheDepends [0] = NULL;
			pacArrayCt->rgwCount [0] = 0;
			pacArrayCt->rgwTotal [0] = 1;
			pacArrayCt->rgwTotal [1] = 0;
			pacArrayCt->wNotArray = 1;
			return (1);
			}

		// This is not a bracketed array so just find one dimensional value.
		if (*szBuffer != '[')
			{
			pacArrayCt->rgwCount [0] = 0;
			pacArrayCt->rgwTotal [0] = (int)GetValue (szBuffer, 0);
			pacArrayCt->rgwTotal [1] = 0;

			// Check for dependencies.
			if ((pheT = GetHashEntry (szBuffer)) && pheT->pheDepends)
				pacArrayCt->rgpheDepends [0] = pheT->pheDepends;
			else
				pacArrayCt->rgpheDepends [0] = NULL;

			return (pacArrayCt->rgwTotal [0]);
			}

		// This is a normal array, loop through each dimension.
		for (wCount = 0; *szBuffer == '['; wCount++)
			{

			pacArrayCt->rgpheDepends [wCount] = NULL;

			// Find number of args between brackets.
			PastBrace (szBuffer, '[', ']', &wArgs);

			// Store size of dimension in strucure and multiply times total.
			wNumWrite *= (pacArrayCt->rgwTotal [wCount] =
					(int)GetValue (NextArg (szBuffer), wArgs));

			pacArrayCt->rgwCount [wCount] = 0;

			// Get to end of brace and check for dependencies.
			for (wT = 0; wT < wArgs; wT++)
				{
				szBuffer = NextArg (szBuffer);

				if ((pheT = GetHashEntry (szBuffer)) && pheT->pheDepends)
					pacArrayCt->rgpheDepends [wCount] = pheT->pheDepends;
				}

			// Skip last argument and close brace.
			szBuffer = NextArg (szBuffer);
			szBuffer = NextArg (szBuffer);


			// If they have exceded the max dimensions then cat remaining.
			if (wCount == (MAX_ARRAY - 1))
				{
				// Back the count up by one.
				pacArrayCt->rgwTotal [wCount - 1] *=
						pacArrayCt->rgwTotal [wCount];
				pacArrayCt->rgpheDepends [wCount - 1] = NULL;
				wCount--;
				}
			}

		pacArrayCt->rgwTotal [wCount] = 0;
		}
	else
		{
		// Kludge to get handle when element is not an array.
		if (pacArrayCt->wNotArray == 1)
			{
			pacArrayCt->wNotArray = 2;
			return (1);
			}
		if (pacArrayCt->wNotArray == 2)
			return (0);

		// Check if count has expired.
		if (pacArrayCt->rgwCount [0] >= pacArrayCt->rgwTotal [0])
			return (0);


		// Count how many dimensions there are.
		for (wCount = 0; pacArrayCt->rgwTotal [wCount]; wCount++)
			;

		wNumDim = wCount;

		// Search backwards for dependencies.
		if (fFlag != ARR_ONE)
			while (wCount && !pacArrayCt->rgpheDepends [--wCount])
				{
				pacArrayCt->rgwCount [wCount] = pacArrayCt->rgwTotal [wCount];
				wNumWrite *= pacArrayCt->rgwTotal [wCount];
				}

		// Terminate so that string cat works.
		*szBuffer = '\0';

		for (wCount = 0; wCount < wNumDim; wCount++)
			{
			// Get the depend string or value if none.
			szT = GetDependVal ((unsigned long)pacArrayCt->rgwCount [wCount],
					pacArrayCt->rgpheDepends [wCount], SINGLE_VAL);

			// Cat array dimension.
			strcat (szBuffer, " [");
			strcat (szBuffer, szT);
			strcat (szBuffer, "]");

			// Set depend value if entry exists.
			if (pheT = GetHashEntry (szT))
				*ppheDepends = pheT->pheDepends;
			}

		// Increment counters with roll over.  Do not roll over zero element.
		while ((++pacArrayCt->rgwCount [--wCount] >=
				pacArrayCt->rgwTotal [wCount]) && wCount)
			pacArrayCt->rgwCount [wCount] = 0;

		}
	// Return total number to write.
	return (wNumWrite);
}




//---------------------------------------------------------------------------//
// SupportBitFields: This function checks if the element passed to it is a
//		bit field.  It then sets static variables to trap future bit fields
//		so that values are not written for them.
//		Return: 0 - Not a bit field.  1 - Bit field but do not write data.
//			2 - Bit field and do write the data.
//---------------------------------------------------------------------------//

int SupportBitFields (pheElem)
PHASH	pheElem;
{
	BYTE		fNewType;		// Storage for the new type read from the elem.
	int			wNumber;		// Number of bits in this bit field.
	static int	wCount = 0;		// Static count of how many bits have been set.
	static BYTE	fType = 0;		// Type of last bitfield.

	// Check to see if it is a bit field.
	if (!pheElem || (*pheElem->szzValue != ':'))
		{
		// Not a bit field so reset count.
		fType = 0;
		wCount = 0;
		return (0);
		}

	// Get type of argument to match with last bit field.
	fNewType = GetTypeFlag (pheElem->szzString);

	// Get number of bits in bit field.
	wNumber = (int)GetValue (NextArg (pheElem->szzValue), 0);

	// It is a new field or the bit boundry was overrun.
	if ((fNewType != fType) || !wCount || (wCount + wNumber > 16) ||
			(wCount + wNumber > TypeSize (fType) * 8))
		{

		wCount = wNumber;
		fType = fNewType;

		// Reset if it is the last in the structure.
		if (!pheElem->pheNextEntry)
			{
			fType = 0;
			wCount = 0;
			}

		// Is bit field and write value.
		return (2);
		}

	wCount += wNumber;

	// Is bit field but do not write out value.
	return (1);
}




//---------------------------------------------------------------------------//
// GetElemOffset: Finds the offset of a structure element from the beginning
//		of the structre.  
//		Return: The offset from the structure start.
//---------------------------------------------------------------------------//

int GetElemOffset (szzString, ppheRetElem, wLevel, fFlag)
char	*szzString;		// Name of the element in the structure.
PHASH	*ppheRetElem;
int		wLevel;
BYTE	fFlag;			// Either GEO_RAW GEO_COOKED.
{
	BOOL		fLockOffset;			// Lock the offset if a union is found.
	char		*szzValue;				// Holds the szzValue with array.
	int			wArrSize;				// Size of array of elements.
	ARRAY_CT	acArray;				// Holds array information.
	int			wOffset;				// Offset to be returned, start at 0.
	PHASH		pheSav;					// Usually equal to pheElem.
	PHASH		pheElem;				// Pointer to header or element.
	int			wCount;					// Counter for array depth.
	int			wWidth;					// Width of a single element.
	char		*szSav;					// Save the beginning of the array val.
	char		*szT;					// Current position in the szzString.
	int			wT;						// Loop counter.

	pheSav = GetHashEntry (szzString);

	if (!pheSav)
		{
		ErrorMsg ("GetElemOffset: Invalid Structure.", NON_FATAL);
		return (0);
		}

	// If it is a header marker then get the offset.
	if ((pheSav->fHFlag & 7) == HF_MARKER)
		{
		if (!pheSav->szzValue)
			return (-1);

		wOffset = (int)pheSav->lValue;
		}
	else
		{
		wOffset = 0;
		}

	// Get pointer to the actual structure header.
	pheElem = TrueType (pheSav);

	fLockOffset = ((pheElem->fHFlag & 7) == HF_UNION);


	// Count each element and add to offset until match is found.
	// First time through the loop, pheElem and pheSav will not be equal.
	while (pheElem)
		{
		// Get size of a single element.
		wWidth = ElemSize (pheSav);

		// Align offset for type.
		if (wWidth > 1)
			wOffset = AlignOffset (wOffset);

		// Check to see if it is a bit field and support it.
		if (wCount = SupportBitFields (pheElem))
			{
			fLockOffset = wCount - 1 ? FALSE : TRUE;
			}

		// Store array data in acArray and get array size total in wArrSize.
		wArrSize = SupportArray (&acArray, pheSav->szzValue, NULL, ARR_SETUP);

		// Have we found the matching element.
		if (!strcmp (szzString, pheSav->szName))
			{
			// Get next argument and check for arrays and structures.
			szT = NextArg (szzString);

			// While there is an array level.
			for (wCount = 0; *szT == '['; wCount++)
				{
				// Check if we have gone past bottom of defined array level.
				if (!acArray.rgwTotal [wCount])
					{
					strcpy (szError, "GetElemOffset: Extra Levels In Array ");
					SzFromSzzCat (szError, szzString);
					ErrorMsg (szError, NON_FATAL);
					return (0);
					}

				// szSav is now the first argument in the array.
				szSav = NextArg (szT);

				szT = PastBrace (szT, '[', ']', &wT);

				if (fFlag == GEO_RAW)
					continue;

				// Get value of this array count.
				wArrSize = (int)GetValue (szSav, wT);

				// Multiply it by the array levels below it.
				for (wT = wCount + 1; acArray.rgwTotal [wT]; wT++)
					wArrSize *= acArray.rgwTotal [wT];

				wOffset += wArrSize * wWidth;
				}

			// There should be a nested array.
			if (*szT == '.' && wLevel--)
				{
				// Get pointer to structure header entry.
				pheElem = TrueType (pheSav);

				fLockOffset = ((pheElem->fHFlag & 7) == HF_UNION);

				// Get pointer to first element of structure.
				pheSav = pheElem = pheElem->pvPointer;

				szzString = NextArg (szT);
				continue;
				}

			// If the caller wants the element back then set the variable.
			if (ppheRetElem)
				*ppheRetElem = pheSav;

			// If there were no nested structures then return offset.
			return (wOffset);
			}

		// The element did not match, add its size times array count.
		if (fLockOffset == FALSE)
			wOffset += wArrSize * wWidth;

		// Get next element.
		pheSav = pheElem = pheElem->pheNextEntry;
		}

	// If pheElem was NULL then the element was not found.
	strcpy(szError,"GetElemOffset: Element Not Found ");
	SzFromSzzCat (szError, szzString);
	ErrorMsg (szError, NON_FATAL);

	return (0);
}




//---------------------------------------------------------------------------//
// GetDependVal: This function finds a set of flags which correspond to the
//		the passed value.  
//		Return: A string containing the flags or'd together.
//---------------------------------------------------------------------------//

char *GetDependVal (ulValue, pheDepends, fSearch)
unsigned long	ulValue;			// Value searching for.
PHASH			pheDepends;		// Pointer to first dependent phe.
BYTE			fSearch;
{
	static char		szFlags [MAX_LINE];		// Holds return, must be static.
	unsigned long	ulShifter = 0x80000000;	// Used to shift through bits.
	PHASH			pheSav;					// Saves the entry start.

	pheSav = pheDepends;

	*szFlags = '\0';		// Set to zero for strcat ().

	// Check for exact match first.
	while (vpgfOpts->bitFlags && pheDepends)
		{
		if ((long)ulValue == GetValue (pheDepends->szName, 1))
			{
			strcpy (szFlags, pheDepends->szName);	// Value found, return it.
			return (szFlags);
			}
		pheDepends = pheDepends->pvPointer;
		}

	// If only a single value was requested then return.
	if (!vpgfOpts->bitFlags || fSearch == SINGLE_VAL || !pheSav)
		{
		sprintf (szFlags, "%ld", (long)ulValue);
		return (szFlags);
		}

	// If the value is zero and there was no match with it return NULL.
	if (!ulValue)
		return ("NULL");

	// Check for bit flags.
	while (ulShifter)
		{
		if (ulValue & ulShifter)		// Is this bit set.
			{
			// Search for the match for that bit and append it to string.
			pheDepends = pheSav;
			while (pheDepends)
				{
				if (ulShifter == (long)GetValue (pheDepends->szName, 1))
					{
					if (*szFlags)
						sprintf (szFlags, "%s | %s", szFlags,
								pheDepends->szName);
					else
						strcpy (szFlags, pheDepends->szName);
					break;
					}
				pheDepends = pheDepends->pvPointer;
				}
			// If match was not found for that bit then or it with the value.
			if (!pheDepends)
				{
				if (*szFlags)
					sprintf (szFlags, "%s | 0x%lx", szFlags, ulShifter);
				else
					sprintf (szFlags, "0x%lx", szFlags, ulShifter);
				}
			}
		ulShifter >>= 1;		// Shift bit right by one.
		}
	return (szFlags);
}




// Warning: do not change order of OPER_CHAR.  The operators are spaced into
//		groups of PRI_SPACING and the position in the string is their priority.
#define OPER_CHAR 		"~:? |^&  =!  <>  -+ %/*"	// Special characters.
#define PRI_SPACING		4

//---------------------------------------------------------------------------//
// GetValue: Return the value represented by a string of constants and
//		variables.
//		Return: The value of the expression.
//---------------------------------------------------------------------------//

long GetValue (szzValue, wArgs)
char	*szzValue;		// Expression string.
int		wArgs;			// Number of arguments to operate on. 0 forces count.
{
	int			wPosition = 0;		// Used for finding operators in expression
	int			wPriority = 6;		// Used for finding operators in expression
	ARRAY_CT	acArray;			// Used when finding size of arrays.
	int			wOffset;			// Used when finding element offsets.
	char		*szSav;
	BYTE		fType;				// Used when finding element offsets.
	long		lVal1;				// Used for breaking operations into parts.
	long		lVal2;				// Used for breaking operations into parts.
	PHASH		pheT;
	PBINDATA	pbdT;
	char		*szT;
	long		lRet;				// Return value scaned from string.
	int			wT2;
	int			wT;

	if (!wArgs)		// A wArgs of zero forces a count.
		wArgs = SzzArgs (szzValue);

	if (szzValue == NULL || !wArgs)
		return (0);

	// Kill any braces on the outside of expression.
	while (*szzValue == '(')
		{
		for (wT = 1, szT = szzValue; wT < wArgs; wT++, szT = NextArg (szT))
			;
		if (*szT == ')')
			{
			szzValue = NextArg (szzValue);
			wArgs -= 2;
			}
		else
			break;
		}

	//-----------------------------------------------------------------------//
	// Handle any bit fields that need evaluating.
	//-----------------------------------------------------------------------//
	if (*szzValue == ':')
		{
		szzValue = NextArg (szzValue);
		wArgs--;
		}

	//-----------------------------------------------------------------------//
	// If one argument then attempt to find its value.
	//-----------------------------------------------------------------------//
	if (wArgs == 1)
		{
		if (!strcmp (szzValue, "NULL"))
			return (0);

		if (!strcmp (szzValue, "_CUROFFSET"))
			return ((long)vwCurOffset);

		if (!strcmp (szzValue, "_OFFSET"))
			return ((long)vpbdSrc->wOffset);

		if (!strcmp (szzValue, "_LENGTH"))
			return (vpbdSrc->lLength);

		// If it can scan a value from the string then it returns it.
		if (sscanf (szzValue, "%ld", &lRet))
			{
			if ((szzValue [0] == '0') && (szzValue [1] == 'x'))
				sscanf (szzValue + 2, "%lx", &lRet);

			return (lRet);
			}

		// Otherwise, see if there is an entry for the value.
		if (!(pheT = GetHashEntry (szzValue)))
			goto error;

		if (pheT->fHFlag & HFF_EVALUATED)
			return (pheT->lValue);

		if ((pheT->fHFlag & 7) == HF_DEFINE)
			{
			pheT->lValue = GetValue (pheT->szzValue, 0);
			pheT->fHFlag |= HFF_EVALUATED;
			return (pheT->lValue);
			}

		// Take care of any typedef's or such.
		pheT = TrueType (pheT);

		// If it is just a structure name then return the length.
		if ((pheT->fHFlag & 7) == HF_STRUCTURE)
			return ((long)StSize (pheT));

		// If it is just a union name then return the length.
		if ((pheT->fHFlag & 7) == HF_UNION)
			return ((long)UnSize (pheT));

		// Otherwise return the value of the define.
		goto error;
		}

	//-----------------------------------------------------------------------//
	// Handle any arrays that need evaluating.
	//-----------------------------------------------------------------------//
	if (*szzValue == '[')
		return ((long)SupportArray (&acArray, szzValue, NULL, ARR_SETUP));


	//-----------------------------------------------------------------------//
	// This section breaks the expression into two parts and then calls
	//		GetValue with each part and evaluates the results.
	//-----------------------------------------------------------------------//

	// Because the deepest level of recursion will get evaluated first we must
	// find the lowest priority operator to evaluate at this level.
	for (szT = szzValue, wT = 0; wT < wArgs; wT++)
		{

		// If a section has parentheses then it is highest priority so skip it.
		if (*szT == '(')
			{
			szT = PastBrace (szT, '(', ')', &wT2);
			wT += wT2 + 1;
			continue;
			}

		// Check each of the arguments to find the lowest priority operator.
		for (wT2 = strlen (OPER_CHAR); wT2--; )
			{
			// Check if it matches with an argument.
			if (*(OPER_CHAR + wT2) == *szT)
				{
				// Get priority of operator.
				wT2 /= PRI_SPACING;

				// See if it is of lower priority or farther to right than last
				if (wPriority >= wT2)
					{
					wPriority = wT2;	// Set current priority.
					wPosition = wT;		// Mark position of operator.
					szSav = szT;		// Save pointer also.
					}

				// Unsupported operators.
				if (!wT2)
					goto error;

				if (strchr (OPER_CHAR, *NextArg (szT)))
					{
					szT = NextArg (szT);
					wT++;
					}

				break;
				}
			}
			szT = NextArg (szT);
		}


	//-----------------------------------------------------------------------//
	// This section actually gets the values of the two sections and performs
	//		the low priority operation found.
	//-----------------------------------------------------------------------//

	// Only get values if a position was found.
	if (wPosition)
		{
		// Evaluate expression to left of operator.
		lVal1 = GetValue (szzValue, wPosition);

		// Get past operator.
		szT = NextArg (szSav);

		// Check for two operators in a row.
		if (strchr (OPER_CHAR, *szT))
			// Evaluate expression to right of operator.
			lVal2 = GetValue (NextArg (szT), wArgs - wPosition - 2);
		else
			lVal2 = GetValue (szT, wArgs - wPosition - 1);

		// Perform operation.
		switch (*szSav)
			{
			case '*':
				return (lVal1 * lVal2);

			case '/':
				return (lVal1 / lVal2);

			case '%':
				return (lVal1 % lVal2);

			case '+':
				return (lVal1 + lVal2);

			case '-':
				return (lVal1 - lVal2);

			case '<':
				if (*szT == '<')
					return (lVal1 << lVal2);
				else if (*szT == '=')
					return (lVal1 <= lVal2);
				else
					return (lVal1 < lVal2);

			case '>':
				if (*szT == '>')
					return (lVal1 >> lVal2);
				else if (*szT == '=')
					return (lVal1 >= lVal2);
				else
					return (lVal1 > lVal2);

			case '=':
				if (*szT == '=')
					return (lVal1 == lVal2);
				else
					{
					ErrorMsg ("GetValue: Cannot Assign Values In Line.",
							NON_FATAL);
					goto error;
					}

			case '!':
				if (*szT == '=')
					return (lVal1 != lVal2);
				else
					{
					ErrorMsg ("GetValue: Cannot Take '!' Of Expression.",
							NON_FATAL);
					goto error;
					}

			case '&':
				if (*szT == '&')
					return (lVal1 && lVal2);
				else
					return (lVal1 & lVal2);

			case '|':
				if (*szT == '|')
					return (lVal1 || lVal2);
				else
					return (lVal1 | lVal2);

			}
		}

	//-----------------------------------------------------------------------//
	// This section assumes that no operators were found but there are
	//		multiple arguments.  Check to see if it is a data argument.
	//-----------------------------------------------------------------------//
	if ((pheT = GetHashEntry (szzValue)) && ((pheT->fHFlag & 7) == HF_MARKER))
		{
		// Get bindata pointer where offset is located.
		pbdT = vpbdSrc;

		// Get the offset from that position and the element pointer.
		wOffset = GetElemOffset (szzValue, &pheT, -1, GEO_COOKED);

		if (wOffset == -1)
			return (0L);

		fType = GetTypeFlag (pheT->szzString);

		// Return value according to the type of the variable.
		if ((fType & 7) == (TF_CHAR))
			return ((long)*((char *)pbdT->pvData + wOffset));

		if ((fType & 7) == TF_INT)
			{
			// LONG INT.
			if (fType & TFF_LONG)
				return (*((long *)((char *)pbdT->pvData + wOffset)));

			// SHORT INT.
			if (fType & TFF_SHORT)
				return ((long)*((short *)((char *)pbdT->pvData + wOffset)));
			}

		ErrorMsg ("Cannot Get Offset Of Non Integer Type.", NON_FATAL);
		}

	error:

		// Some kind of error was encountered. Output string which was supposed
		//		to be evaluated.

		strcpy (szError, "GetValue: Can Not Compute \"");
		SzFromSzzCat (szError, szzValue);
		sprintf (szError, "%s\" Args = %d", szError, wArgs);
		ErrorMsg (szError, NON_FATAL);

	return (0);
}




//---------------------------------------------------------------------------//
// StSize: This function determines the total size of the elements in a 
//		structure.
//		Return: sizeof (structure).
//---------------------------------------------------------------------------//

int StSize (pheStruct)
PHASH	pheStruct;		// Pointer to structure header.
{
	ARRAY_CT	acArray;
	PHASH		pheElem = NULL;		// Pointer to individual element.
	int			wOffset = 0;		// Total offset from zero.
	int			wArrSize;			// Size of element array.
	int			wWidth;				// Width of element.

	if (pheStruct = TrueType (pheStruct))		// Get first element.
		pheElem = pheStruct->pvPointer;

	while (pheElem)
		{
		wWidth = ElemSize (pheElem);

		// Word align for even types.
		if (wWidth > 1)
			wOffset = AlignOffset (wOffset);

		wArrSize = SupportArray (&acArray, pheElem->szzValue, NULL, ARR_SETUP);

		// Increase by element width and array count.
		wOffset += wArrSize * wWidth;

		pheElem = pheElem->pheNextEntry;
		}
	return (wOffset);
}




//---------------------------------------------------------------------------//
// UnSize: This function determines the size of the largest element of a 
//		union.
//		Return: The size of the element.
//---------------------------------------------------------------------------//

int UnSize (pheUnion)
PHASH	pheUnion;			// Pointer to union header structre.
{
	ARRAY_CT	acArray;
	int			wMaxWidth = 0;		// Largest element width found.
	PHASH		pheElem = NULL;		// Pointer to individual element.
	int			wSize;				// Total element size.

	if (pheUnion)		// Get first element.
		pheElem = pheUnion->pvPointer;

	while (pheElem)
		{
		wSize = ElemSize (pheElem) * SupportArray (&acArray,
				pheUnion->szzValue, NULL, ARR_SETUP);

		// Is it the largest element size.
		wMaxWidth = wSize > wMaxWidth ? wSize : wMaxWidth;

		pheElem = pheElem->pheNextEntry;
		}
	return (wMaxWidth);
}




//---------------------------------------------------------------------------//
// ElemSize: Finds the width of an element.  If a structure or union it 
//		calls StSize () or UnSize ();
//		Return: The width of the element.
//---------------------------------------------------------------------------//

int	 ElemSize (pheElement)
PHASH	pheElement;			// Pointer to an ELEMENT entry.
{
	BYTE	fType;

	if (!pheElement)
		{
		ErrorMsg ("ElemSize: Invalid element", NON_FATAL);
		return (0);
		}

	// Will actually handle a TYPEDEF or COMMAND or DATA entry.
	if (pheElement->fType)
		fType = pheElement->fType;
	else
		fType = GetTypeFlag (pheElement->szzString);

	// Return size of structure or union.
	if (fType == TF_STRUCTURE)
		return (StSize (TrueType (pheElement)));

	if (fType == TF_UNION)
		return (UnSize (TrueType (pheElement)));

	// Otherwise return size of type found.
	return (TypeSize (fType));
}




//---------------------------------------------------------------------------//
// TypeSize: Finds the width of a type (ex INT, CHAR...).
//		Return: The width of the type.
//---------------------------------------------------------------------------//

int TypeSize (fType)
BYTE	fType;
{
	if ((fType & TFF_POINTER) && (fType & TFF_LONG))
		return (sizeof (void far *));

	if ((fType & TFF_POINTER) && (fType & TFF_SHORT))
		return (sizeof (void near *));

	if (fType & TFF_POINTER)
		if (vpgfOpts->bitLarge)
			return (sizeof (void far *));
		else
			return (sizeof (void near *));

	if ((fType & 7) == TF_FLOAT)
		return (sizeof (float));

	if (((fType & 7) == TF_DOUBLE) && (fType & TFF_LONG))
		return (sizeof (long double));

	if ((fType & 7) == TF_DOUBLE)
		return (sizeof (double));

	if ((fType & 7) == TF_CHAR)
		return (sizeof (char));

	if (((fType & 7) == TF_INT) && (fType & TFF_LONG))
		return (sizeof (long));

	if (((fType & 7) == TF_INT) && (fType & TFF_SHORT))
		return (sizeof (short));

	if ((fType & 7) == TF_INT)
		if (vpgfOpts->bitLarge)
			return (sizeof (long));
		else
			return (sizeof (short));

	ErrorMsg ("TypeSize: Unknown type", NON_FATAL);
	return (2);
}




//---------------------------------------------------------------------------//
// TrueType: This function returns the structure that a type define refers to.
//		Return: Pointer to the actual structure header.
//---------------------------------------------------------------------------//

PHASH TrueType (pheT)
PHASH	pheT;
{
	BYTE	fHFlag;

	if (!pheT)
		return (NULL);

	fHFlag = pheT->fHFlag & 7;

	if (fHFlag == HF_ELEMENT || fHFlag == HF_COMMAND || fHFlag == HF_MARKER)
		pheT = GetHashEntry (pheT->szzString);

	while (pheT && ((pheT->fHFlag & 7) == HF_TYPEDEF))
		pheT = GetHashEntry (pheT->szzString);

	return (pheT);
}




//---------------------------------------------------------------------------//
// GetTypeFlag: This function finds the equivalent fType flag for a string of
//		types or typedefines (ex. short, int, WORD...).
//		Return: The fType flag.
//---------------------------------------------------------------------------//

BYTE GetTypeFlag (szzTypes)
char	*szzTypes;		// Double zero terminated string of types.
{
	BYTE	fRetFlag = 0;		// Return flag.
	char	*szT;
	PHASH	pheT;
	BYTE	fT;

	// Set to first element.
	szT = szzTypes;

	while (szT && *szT)
		{
		// Get the type's entry
		if (pheT = GetHashEntry (szT))
			{
			// If typedef then recursively call function and | types.
			if ((pheT->fHFlag & 7) == HF_TYPEDEF)
				fT = GetTypeFlag (pheT->szzString);
			else
				fT = pheT->fType;
			// If first three bits are set then change all.
			if (fT & 7)
				{
				if (fRetFlag & 7)
					ErrorMsg ("GetTypeFlag: Type Redefinition", NON_FATAL);
				fRetFlag = (fT | (fRetFlag & 248));
				}
			else
				fRetFlag |= (fT & 248);
			}
		else
			{
			if (strlen (szT) > 1)
				{
				sprintf (szError, "GetTypeFlag: Unknown Type \"%s\"", szT);
				ErrorMsg (szError, NON_FATAL);
				}
			}
		// Get next type.
		szT = NextArg (szT);
		}

	// Check for cases where the int type is ommited.
	if ((fRetFlag & 7) == TF_NONE && (fRetFlag & TFF_IMPLY_INT))
		{
		fRetFlag |= TF_INT;
		fRetFlag &= ~TFF_IMPLY_INT;
		}


	// If the size of the type was not explicitly declared then set it.
	if (((fRetFlag & 7) == TF_INT) || (fRetFlag & TFF_POINTER))
		{
		if (!(fRetFlag & TFF_LONG) && !(fRetFlag & TFF_SHORT))
			if (vpgfOpts->bitLarge)
				fRetFlag |= TFF_LONG;
			else
				fRetFlag |= TFF_SHORT;
		}

	return (fRetFlag);
}




//---------------------------------------------------------------------------//
// AlignOffset: This function aligns the current offset for compatibility
//		with any type.  If the bitPacked flag is set then the offset is not
//		changed.
//		Return: The new offset.
//---------------------------------------------------------------------------//

int AlignOffset (wOffset)
int			wOffset;
{
	if (!vpgfOpts->bitPacked && (wOffset % 2))
		{
		vwCurOffset++;
		return (wOffset + 1);
		}
	else
		return (wOffset);
}




//---------------------------------------------------------------------------//
// PastBrace: This function is used to scan a string for a possibly nested 
//		closing brace.  This function calls itsself.
//		Return: Pointer to argument after closing brace.
//---------------------------------------------------------------------------//

char *PastBrace (szzString, chOpen, chClose, pwCount)
char	*szzString;		// Pointer to string.
char	chOpen;			// Opening character (ex. '(')
char	chClose;		// Closing character (ex. ')')
int		*pwCount;
{
	int		wT;

	// Get past opening brace.
	szzString = NextArg (szzString);

	// Step through arguments looking for closing brace.
	for (*pwCount = 0; (*szzString != chClose) && *szzString; (*pwCount)++)
		{
		if (*szzString == chOpen)				// Nested brace - get past.
			{
			szzString = PastBrace (szzString, chOpen, chClose, &wT);
			*pwCount += wT + 1;
			continue;
			}
		szzString = NextArg (szzString);
		}

	return (NextArg (szzString));
}




//---------------------------------------------------------------------------//
// NextArg: This function advances a pointer to the next zero terminated
//		argument in a double zero terminated string.  If the end has been 
//		reached the function will not advance any further.
//		Return: SZ: pointer to the next zero terminated argument.
//---------------------------------------------------------------------------//

char *NextArg (sz)
char 	*sz;		// Pointer to sz string in an szz string.
{
	if (sz && *sz)
		while (*sz++);

	return (sz);
}




//---------------------------------------------------------------------------//
// SzzCat: Copy double zero terminated string from source to destination.
//---------------------------------------------------------------------------//

void SzzCat (szzD, szS)
char 	*szzD;			// Destination.
char 	*szS;			// Source.
{
	szzD += SzzLen (szzD) + 1;

	while (szS && (*szzD++ = *szS++))
		;

	*szzD = '\0';
}




//---------------------------------------------------------------------------//
// SzzCpy: Copy double zero terminated string from source to destination.
//---------------------------------------------------------------------------//

void SzzCpy (szzD, szzS)
char 	*szzD;			// Destination.
char 	*szzS;			// Source.
{
	while (szzD && szzS && ((*szzD++ = *szzS++) || *szzS))
		;

	*szzD = '\0';
}




//---------------------------------------------------------------------------//
// SzzFromSz: Convert the spaces in an sz string to zeros and add a zero at 
//		the end.
//---------------------------------------------------------------------------//

void SzzFromSz (sz)
char 	*sz;
{
	while (sz && *sz++)
		if (*(sz - 1) == ' ')
			*(sz - 1) = '\0';

	*sz = '\0';
}




//---------------------------------------------------------------------------//
// SzFromSzzCpy: Copy a double zero terminated to a single terminated buffer.
//---------------------------------------------------------------------------//

void SzFromSzzCpy (szD, szzS)
char 	*szD;			// Destination.
char 	*szzS;			// Source.
{
	while (szD && szzS && ((*szD++ = *szzS++) || *szzS))
		if (*(szD - 1) == '\0')
			*(szD - 1) = ' ';
}




//---------------------------------------------------------------------------//
// SzFromSzzCat: Copy a double zero terminated to the end of a single
//		terminated buffer.
//---------------------------------------------------------------------------//

void SzFromSzzCat (szD, szzS)
char 	*szD;			// Destination.
char 	*szzS;			// Source.
{
	while (szD)
		szD++;

	while (szD && szzS && ((*szD++ = *szzS++) || *szzS))
		if (*(szD - 1) == '\0')
			*(szD - 1) = ' ';
}




//---------------------------------------------------------------------------//
// SzzLen: Find the length of a double zero terminated string.
//		Return: Length of szz.
//---------------------------------------------------------------------------//

int SzzLen (szz)
char 	*szz;
{
	int sLen = 0;

	while (szz && (*szz++ || *szz))
		sLen++;

	return (sLen);
}




//---------------------------------------------------------------------------//
// SzzArgs: Find the number zero terminated strings in one double zero
//		terminated string.
//		Return: Number of args.
//---------------------------------------------------------------------------//

int SzzArgs (szz)
char 	*szz;
{
	int sArgs = 0;

	while (szz && (*szz++ || *szz))
		sArgs += !*szz;

	return (sArgs);
}

