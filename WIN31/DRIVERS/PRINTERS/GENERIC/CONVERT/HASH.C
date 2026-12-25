//----------------------------------------------------------------------------//
// Filename:	hash.c               
//									    
//		This file contains support for the hash table used to store any 
//			information which needs to be accessed by its name alone.
//			It also contains some memory allocation support for the hash
//			entry strings.
//	   
// Created: 7/2/90 t-davema
// Compiler: Microsoft C5.1
//	
//----------------------------------------------------------------------------//


#include "cvt.h"


// These pointers must be set to NULL in the setup routine.
PHASH pheHashTab [HASH_TAB_SIZE];		// Array of pointers to hash entries.

long AllHash = 0;	// Test values to check growth of allocations.
long AllAll = 0;
long AllReAll = 0;




//---------------------------------------------------------------------------//
// MakeHashEntry: This function checks for the existance of the specified 
//		hash entry. If it does exist then the values are set with SetHash ().
//		Otherwise, a structure is allocated and linked in the hash table.
//		The values are then set as before.
//		Return: Pointer to the new entry, NULL if cannot allocate space.
//---------------------------------------------------------------------------//

PHASH MakeHashEntry (szName, fHFlag, fType, szzValue, szzString, pvPointer)
char 	*szName;		// String for PHASH->szName.
BYTE 	fHFlag;			// Flag for PHASH->fHFlag.
BYTE 	fType;			// Flag for PHASH->fType.
char 	*szzValue;		// SZZ for PHASH->szzValue.
char 	*szzString;		// SZZ for PHASH->szzString.
void 	*pvPointer;		// pointer for PHASH->pvPointer.
{
	PHASH 	pheT;			// Temporary hash pointer.
	int 	ipheT;			// Temporary hash table index.

	// Check for existance of hash table entry.
	if (!(pheT = GetHashEntry (szName)))
		{

		// Allocate space for a new entry if it does not exist.
		if ((pheT = AllocateHash ()) == NULL)
			return (NULL);

		// Get hash table position.
		ipheT = CalcHash (szName);

		// Link into hash table.
		pheT->pheNextEntry = pheHashTab [ipheT];

		// Insert at the beginning of the list.
		pheHashTab [ipheT] = pheT;
		}

	// Set values.
	SetHashValues (pheT, szName, fHFlag, fType, szzValue, szzString,
			pvPointer);

	return (pheT);
}




//---------------------------------------------------------------------------//
// AllocateHash: This function allocates memory for the hash entry with
//		calloc to assure that the structure is set to zero.
//		it also sets the link if a value was specified.
//		Return: Pointer to the new entry, NULL if cannot allocate space.
//---------------------------------------------------------------------------//

PHASH AllocateHash ()
{
	void 	*calloc ();
	PHASH 	pheReturn;		// Hash entry pointer to return.

	if ((pheReturn = calloc (1, sizeof (HASH))) == NULL)
		ErrorMsg ("AllocateHash: Cannot Allocate Hash Structure", FATAL);

	AllHash += sizeof (HASH);

// printf ("Hash #%d: Total = %ld: Grand Total = %ld\n", (short)AllHash / sizeof (HASH), AllHash, AllAll);


	return (pheReturn);
}




//---------------------------------------------------------------------------//
// SetHashValues: This function is used to set the values of any HASH struct.
//		The values are only set if they are non zero, otherwise they are
//		ignored.  If szName exists, space will be allocated for the string.
//---------------------------------------------------------------------------//

void SetHashValues (pheEntry, szName, fHFlag, fType, szzValue, szzString,
		pvPointer)
PHASH 	pheEntry;		// Previously allocated entry.
char 	*szName;		// String for PHASH->szName.
BYTE 	fHFlag;			// Flag for PHASH->fHFlag.
BYTE 	fType;			// Flag for PHASH->fType.
char 	*szzValue;		// SZZ for PHASH->szzValue.
char 	*szzString;		// SZZ for PHASH->szzString.
void 	*pvPointer;		// pointer for PHASH->pvPointer.
{

	if (pheEntry)
		{
		if (szName)
			{
			if (pheEntry->szName)
				{
				AllReAll += strlen (pheEntry->szName) + 1;
				}
			pheEntry->szName = szReAlloc (pheEntry->szName, szName);
			}

		if (fHFlag)
			pheEntry->fHFlag = fHFlag;

		if (fType)
			pheEntry->fType = fType;

		if (szzValue)
			{
			if (pheEntry->szzValue)
				{
				AllReAll += SzzLen (pheEntry->szzValue) + 2;
				}
			pheEntry->szzValue = szzReAlloc (pheEntry->szzValue, szzValue);
			}

		if (szzString)
			{
			if (pheEntry->szzString)
				{
				AllReAll += SzzLen (pheEntry->szzString) + 2;
				}
			pheEntry->szzString = szzReAlloc (pheEntry->szzString, szzString);
			}

		if (pvPointer)
			pheEntry->pvPointer = pvPointer;

		}
}




//---------------------------------------------------------------------------//
// GetHashEntry: This function finds the hash table entry specified by the
//		identifier name.
//		Return: Pointer to the structure - NULL if not found.
//---------------------------------------------------------------------------//

PHASH GetHashEntry (szName)
char 	*szName;		// Name to search for.
{
	PHASH 	pheT = NULL;

	if (szName)
		{
		pheT = pheHashTab [CalcHash (szName)];

		while (pheT && strcmp (pheT->szName, szName))
			pheT = pheT->pheNextEntry;
		}

	return (pheT);
}




//---------------------------------------------------------------------------//
// CalcHash: Executes a supposedly random hash function based on the szName.
//		Return: Short index to the hash table in the range HASH_TAB_SIZE.
//---------------------------------------------------------------------------//

int CalcHash (szName)
char 	*szName;		// String to calclulate hash position for.
{
	int	 			ich;
	unsigned int 	wValue = 0;

	if (szName)
		{

		ich = strlen (szName);

		// Hash function - Contents and order are important.
		while (ich--)
			wValue += (*szName++ * ich);
		}

	// Limit answer to HASH_TAB_SIZE
	return (wValue % HASH_TAB_SIZE);
}



//---------------------------------------------------------------------------//
// szReAlloc: Allocates space for the given string and copies it over.
//		Return: The pointer to the newly allocated string.
//---------------------------------------------------------------------------//

char *szReAlloc (vp, sz)
void 	*vp;		// Old pointer, if any.
char 	*sz;		// String to be allocated.
{
	void 	*realloc ();
	char 	*szT = NULL;

	// Do not allocate zero length string or if it is keyword "NULL".
	if (sz && *sz && strcmp (sz, "NULL"))
		{
		if (*sz == '~')
			strcpy (sz, sz + 1);

//printf ("                                      %s\n", sz);
		if ((szT = realloc (vp, strlen (sz) + 1)) == NULL)
			{
			ErrorMsg ("szReAlloc: Cannot Alloc String", FATAL);
			return (NULL);
			}
		strcpy (szT, sz);	// Copy string to new location.
		}

AllAll += strlen (sz) + 1;

	return (szT);
}




//---------------------------------------------------------------------------//
// szRzeAlloc: Same as above except for zero zero terminated strings.
//		Return: The pointer to the newly allocated string.
//---------------------------------------------------------------------------//

char *szzReAlloc (vp, szz)
void 	*vp;
char 	*szz;
{
	void 	*realloc ();
	char 	*szzT = NULL;
	char 	sLen;

	// Do not allocate if zero length or if it is keyword "NULL".
	if (szz && *szz && strcmp (szz, "NULL"))
		{
		if (*szz == '~')
			SzzCpy (szz, szz + 1);

//printf ("                                      %s\n", szz);
		if ((szzT = realloc (vp, SzzLen (szz) + 2)) == NULL)
			{
			ErrorMsg ("szzReAlloc: Cannot Alloc String", FATAL);
			return (NULL);
			}
		SzzCpy (szzT, szz);
		}
// For Debugging.
AllAll += SzzLen (szz) + 2;

	return (szzT);
}



// NOT USED!!!!
void *MemoryManager (wSize)
int	wSize;
{
	void		*calloc ();
	static char	*rgvTable [100];
	static int	iTab = 0;
	static int	wOffset = 0;
	static long	wTotal = 0;
	void		*pvPointer;

	wTotal += wSize;

	wOffset += wOffset % 2;

	if ((wOffset + wSize) > 1023)
		wOffset = 0;

	if (wOffset == 0)
		{
		iTab++;

printf ("Allocating Page %d Total Bytes = %lu\n", iTab, wTotal);

		if ((rgvTable [iTab] = calloc (1024, 1)) == NULL)
			{
			ErrorMsg ("MemoryManager: Cannot Allocate Memory Page.", FATAL);
			return (NULL);
			}
		}

	pvPointer = rgvTable [iTab] + wOffset;

	wOffset += wSize;

	return (pvPointer);
}

