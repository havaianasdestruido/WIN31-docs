/*
 *	buffer.h
 *
 *	Buffer management interface
 */

_subsystem( buffer )

/*
 *  Expandable buffer object containing a variable sized array of bytes.
 *	rgb :	array of bytes to be used as a buffer
 *	cb :	size of the rgb array
 *	cref :	reference count, when goes to zero, free the buffer
 */

_public typedef struct _bf
{
	int cb ;
	int cRef ;
	BYTE rgb[1] ;
} BF ;

/*
 *  Substring object indicating a portion of text within buffer object.
 *	pssNext : pointer to next SS in chain when hung on free list
 *	pbf :	  Buffer this object is referencing
 *	ibMic :	  Starting index of text within buffer's rgb array.    
 *	ibMac :	  One more than the final index of text within rgb array.    
 */

_public typedef struct _ss
{
 	struct _ss *	pssNext ;
	BF * 	pbf ;
	int	ibMic ;
	int	ibMac ;
} SS ;

/*
 *  Sorted list node storing substrings.
 *	pslNext : pointer to next SL
 *	pss :	  pss this object is storing
 */

_public typedef struct _sl
{
 	struct _sl *	pslNext ;
	SS * 	pss ;
} SL ;

/*
 *  Return value of string comparison routine
 */

_public typedef	int	CM ;

_public
#define	cmEq	0
_public
#define	cmLt	-2
_public
#define	cmPre	-1		/* sz is prefix of ss */
_public
#define	cmGt	1

/*
 *	File extension type codes
 */

_public typedef	 int	FT ;

_public
#define	ftC		0
_public
#define	ftCPlus		1
_public
#define ftAsm		2
_public
#define ftTxt		3
_public
#define ftDb		4
_public
#define ftBdb		5
_public
#define ftOther		6

/* Interface routines */

/* In buffer.c */
void InitBuffer( void ) ;
SS * PssBlank( int ) ;
SS * PssBuild( SS *, int, int ) ;
void CopyPss( SS **, SS * ) ;
void FreePss( SS * ) ;
void ExtendPss( SS *, int, int ) ;
BOOL FGetLine( FILE *, SS *, int ) ;
BOOL FGetField( FILE *, SS * ) ;
void SplitComment( SS *, SS **, SS ** ) ;
/* In util.c */
extern int cchTabStop ;
BOOL FEmptyPss( SS * ) ;
void ToLowerPss( SS * ) ;
void ToLowerSz( char * ) ;
CM CmCmpSzPss( char *, SS * ) ;
CM CmCmpPss( SS *, SS * ) ;
CM CmCmpiPss( SS *, SS * ) ;
SS * PssFromSz( char * ) ;
void PrintPss( FILE *, SS * ) ;
void PrintComment( FILE *, SS * ) ;
void InitExpand() ;
int ItecAlloc( FILE *, int ) ;
void PrintPssExpand( int, SS *, int ) ;
void PrintExpand( int, char * ) ;
int CbPutExpand( int, int, int ) ;
char * SzCopy( char * ) ;
char * SzFromPss( SS * ) ;
FT FtFromFile( char * ) ;
/* In sl.c */
void SortedInsertPsl( SS *, SL ** ) ;
SS * PssDeleteFromPsl( SL ** ) ;
