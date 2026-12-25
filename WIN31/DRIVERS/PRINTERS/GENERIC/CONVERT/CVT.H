//---------------------------------------------------------------------------//
// Filename:	cvt.h
//									    
// This is the header file for the Generic File Filter.  It contains structure
//		definintions and defines.  
//	   
// Created: 7/2/90 t-davema
// Compiler: Microsoft C5.1
//	
//---------------------------------------------------------------------------//

#include <stdio.h>

#define MAX_OCDS_PRESENT	256

#define HASH_TAB_SIZE	256		// This must be a multiple of 2 for hash funct.
#define MAX_FILE_NAM	80		// Maximum length of file names.
#define MAX_INC_PATH	20		// Maximum number of include paths.

#define ERROR_LINE		256		// Various char array sizes.
#define	MAX_LINE		256
#define	MED_LINE		64
#define	SMALL_LINE		20
#define MAX_STRUCT 		10		// Maximum structure nesting allowed.
#define MAX_ARRAY		10  	// Maximum level of array depth.


#define NON_FATAL		0		// Used by ErrorMsg ().
#define FATAL			1		// Used by ErrorMsg ().

// Used by the parsers to determine what type of entry, if any to make.
#define DEFINED_ONLY	0		// Only make an entry if previously defined.
#define PROCESS_ANY		1		// Process if it was defined or not.
#define PROC_TYPEDEF	2		// Process as a typedef. (may also be struct)
#define PROC_ELEM		4		// Process as an element of another structure.

#define FALSE			0		// Boolean values.
#define TRUE			1

#define SINGLE_VAL		1		// Used for GetDependVal ().
#define BIT_FLAGS		2

#define ARR_SETUP		1		// Used for SupportArray ();
#define ARR_ONE			2
#define ARR_DATA		3

#define GEO_RAW			0		// Specify what type of GetElementOffset ();
#define GEO_COOKED		1

#define WRLN_NULL_TERM  1
#define WRLN_KILL_NULL  2
#define WRLN_NO_OFFSET	4
#define WRLN_NO_VALUE	8


//---------------------------------------------------------------------
// Defines for fHFlag.
//---------------------------------------------------------------------

#define HF_NONE			0		// Data Types. Limited to 0 - 7.
#define HF_STRUCTURE	1		// The data is a structure header.
#define HF_ELEMENT		2		// The data is a structure element.
#define HF_MARKER		3		// The data is pointer to binary data.
#define HF_DEFINE		4		// The data is a #define value.
#define HF_TYPEDEF		5		// The data is a typedef statement.
#define HF_COMMAND		6		// The data is a command statement.
#define HF_UNION		7		// The data is a union header.

#define HFF_VARIABLE	8		// Set if should not evaluate.
#define	HFF_EVALUATED	16		// Has been evaluated and value is in lValue.
#define HFF_PARSED		32		// Set if a SetValue () command was used.
#define HFF_REPLACE		64		// Set if a ReplaceStruct () command was used.
#define HFF_ASSIGN		128		// Set if a AssignElem () command was used.


//---------------------------------------------------------------------
// Defines for fType.
//---------------------------------------------------------------------

#define TF_NONE			0		// Variable types.
#define TF_CHAR			1		// Limited to 0 - 7.
#define TF_INT			2
#define TF_FLOAT		3
#define TF_DOUBLE		4
#define TF_UNION		5
#define TF_STRUCTURE	6

#define	TFF_IMPLY_INT	8
#define TFF_SHORT		16		// Explicit 16 bit pointer or int.
#define TFF_LONG		32		// Explicit 32 bit pointer or int.
#define TFF_POINTER		64		// Pointer to that variable type.
#define TFF_UNSIGNED	128		// Value is not signed.


typedef unsigned char BYTE;
typedef unsigned char BOOL;


//-----------------------------------------------------------------------
// Linked hash table entry.
//-----------------------------------------------------------------------

typedef struct HashEntry
	{

	char *szName;		// This is the reference name for the hash table.
	BYTE fHFlag;		// These flags determine the entry type.
	BYTE fType;			// Flags to specify the variable type (char, int ...)
	long lValue;		// The value that szzValue is equilvalent to.
	char *szzValue;		// Array of arguments which evaluate to some value.
	char *szzString;	// Array of strings, usually actual statement line.
	void *pvPointer;	// Catch all pointer for strings and HashEntries.
	struct HashEntry *pheDepends;		// Link to dependencies.
	struct HashEntry *pheNextEntry;		// Link to next entry in list.

	} HASH, *PHASH;


//-----------------------------------------------------------------------
// Options from command line and #args section are stored in this struct.
//-----------------------------------------------------------------------

typedef struct
	{

	char szControlFile [MAX_FILE_NAM];		// Control file name.
	char szBinaryFile [MAX_FILE_NAM];		// Source file name.
	char szAsciiFile [MAX_FILE_NAM];			// Dest file name.
	char *rgszIncludePaths [MAX_INC_PATH];	// Pointers to include paths.
	short sIncludeNum;						// Number of include paths.
	unsigned bitTextBin : 1;		// 0 - Binary to text.  1 - Text to binary.
	unsigned bitLarge : 1;			// 0 - Small memory model  1 - Large model.
	unsigned bitPacked : 1;			// 0 - Holes in structures 1 - Packed.
	unsigned bitDecimal : 1;		// 0 - Output hexadecimal 1 - Out decimal.
	unsigned bitFlags : 1;			// 0 - No flags. 1 - Use flags.
	unsigned bitVerbose : 1;		// 0 - Terse output. 1 - Verbose output.

	} GLBLFLAG, *PGLBLFLAG;
	

//-----------------------------------------------------------------------
// This structure contains information about the binary data which was
//		read in from the data file. 
//-----------------------------------------------------------------------

typedef struct
	{

	void				*pvData;	// Pointer to allocated data.
	unsigned long		lLength;	// Length of the data segment.
	unsigned int		wOffset;	// Current offset in the data.

	} BINDATA, *PBINDATA;
	

typedef struct
	{

	PHASH	rgpheDepends [MAX_ARRAY];
	int		rgwTotal [MAX_ARRAY];
	int		rgwCount [MAX_ARRAY];
	int		wNotArray;

	} ARRAY_CT, *PARRAY_CT;


// This structure is used by assign element and it's support routines to
// 		pass information about the attributes of a structure element.
typedef struct
	{
	ARRAY_CT	acArray;	// Information about array size of element.
	int			wOffset;	// Offset from beginning of immediate structure.
	int			wSize;		// Element size.  Could be struct or union size.
	BOOL		fFixed;		// Are we fixed to one array element or copy all.
	} STRUCT_CT, *PSTRUCT_CT;


typedef struct
	{

	PHASH		pheStruct;
	PHASH		pheElem;
	unsigned int	wOffsetStart;
	PHASH		pheAction;
	unsigned int	wOffsetMatch;

	} ACT_INFO, *PACT_INFO;

extern int vwCurOffset;			// Current offset in ascii file.

extern char szError [];			// Buffer to form error strings in.
extern PHASH pheHashTab [];		// Hash table.

extern PBINDATA vpbdDefault;	// Global pointer to default binary file data.
extern PBINDATA vpbdSrc;		// Global pointer to source binary file data.
extern PBINDATA vpbdDest;		// Global pointer to dest. binary file data.

extern PGLBLFLAG vpgfOpts;		// Global structure to hold options.

#include "proto.h"
