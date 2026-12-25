
//	-	-	-	-	-	-	-	-	-

//	SORT.H

//	-	-	-	-	-	-	-	-	-

//	Some #defines that you should know about:
//
//	TEXT	If this is defined the sorter sets up to sort text-lines.
//
//	HC	If you have this defined, the sorter sets up to sort a file
//		format used in the WinHelp compier (HC).  The records are
//		ordinary ascii, but you also pass it a character translation
//		table which allows you to do things like sort in a case-
//		independent fashion.
//
//	MSL	If this is defined it uses a record definition as generated
//		by the MSL indexing engine.  The records must be of the form:
//
//			<word>\t<number>\t<anything else>
//
//		These records are terminated by a line-feed, or a carriage-
//		return line-feed pair, or something like that.
//
//		If the records are not in this format the program will crash.
//
//	SLOW	If this is defined you have to pass a "compare" function to
//		"PInitSort".  This compare function will be passed along to
//		the sort, so it's the same kind of function you'd use with
//		"qsort".  This is the default.  You can sort anything you
//		want, but it's slow.
//
//	-	-	-	-	-	-	-	-	-
//
//	DEBUG	If this is set the sorter will write a message to stdout if it
//		encounters an error.

#ifndef	HC
#ifndef	MSL
#ifndef	TEXT
#ifndef	SLOW
#define	SLOW
#endif
#endif
#endif
#endif

//	-	-	-	-	-	-	-	-	-

#define	cbMAX_REC_SIZE	400	// Maximum size of a record you can pass to
				//  the sorter.

//	-	-	-	-	-	-	-	-	-

//	Build a sort parameter block.
//
//	Returns NULL on failure, a PSPB if successful.

void *	pascal PInitSort(
#ifdef	HC
	char	*rgbStrTab);
#endif
#ifdef	MSL
	void);
#endif
#ifdef	TEXT
	void);
#endif
#ifdef	SLOW
	int (cdecl * pnSortCmp)(
		const void *,
		const void *));
#endif

//	-	-	-	-	-	-	-	-	-

//	Adds a record to the pool of records that need to be sorted.  The
//	first two bytes of the record must be a signed integer that denotes
//	the length of the record.  This value is an inclusive value, meaning
//	that it must reflect the two bytes necessary to store it.  If you're
//	sorting records that contain 10 bytes of data, you would precede them
//	with a two-byte length field, and would stick a 12 in that field.

short	pascal FSortRec(
	void *	pspb,
	unsigned short	cbRecLen,
	const void * pRec);

//	-	-	-	-	-	-	-	-	-

//	This spits out all the records in sorted order.  The enumeration
//	function you pass it is called once for each record you wanted sorted.

short	pascal FEnumSortedRecs(
	void *	pspb,
	short (pascal *	pFEnum)(
		const void * pRec,
		void *	pUser),		// A pointer to whatever you want.
					//  NULL is legal, if you don't need
					//  a pointer to anything.
	void *	pUser,			// This gets passed along to the
					//  enumeration function.
	short	fLowMemory);		// Should be non-zero if the
					//  enumeration function ever needs to
					//  allocate memory.

//	-	-	-	-	-	-	-	-	-

//	Kills a sort parameter block.  If you get a successful return from
//	"PInitSort" you need to call this after sorting finishes, or else
//	you get stuck with some gunk memory and maybe some temporary files.
//
//	You need to call this even if you get an error from one of the other
//	sorting calls.  For instance, if you get non-NULL from "PInitSort",
//	but something goes wrong with a subsequent "FSortRec", your error
//	handling has to call this routine.

void	pascal VEndSort(
	void *	pspb);

//	-	-	-	-	-	-	-	-	-

#define rcFAILURE		1	// Generic failure.  If I don't know
					//  what to return, I return this.
#define rcEXISTS		2	// errno = EEXIST.
#define rcNO_EXISTS		3	// errno = ENOENT.
#define rcINVALID		4	// errno = EINVAL.
#define rcBAD_HANDLE		5	// errno = EBADF.
#define rcBAD_ARG		6	// Returned if the user's record is of
					//  illegal size.
#define rcOUT_OF_MEMORY		8	// Returned if a "malloc" fails.
#define rcNO_PERMISSION		9	// errno = EACCES.
#define rcDISK_FULL		11	// errno = ENOSPC, or I can determine
					//  this without having to look at
					//  errno.
#define rcINTERNAL		12	// Returned if an internal limit is
					//  exceeded.
#define rcNO_FILE_HANDLES	13	// errno = EMFILE.

short	pascal RcSortError(
	void);

//	-	-	-	-	-	-	-	-	-
