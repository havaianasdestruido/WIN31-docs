/*
    File:       FSCdefs.h

    Contains:   xxx put contents here (or delete the whole line) xxx

    Written by: xxx put name of writer here (or delete the whole line) xxx

    Copyright:  c 1988-1990 by Apple Computer, Inc., all rights reserved.

    Change History (most recent first):

		 <3>	11/27/90	MR		Add #define for PASCAL. [ph]
		 <2>	 11/5/90	MR		Move USHORTMUL from FontMath.h, add Debug definition [rb]
		 <7>	 7/18/90	MR		Add byte swapping macros for INTEL, moved rounding macros from
									fnt.h to here
		 <6>	 7/14/90	MR		changed defines to typedefs for int[8,16,32] and others
		 <5>	 7/13/90	MR		Declared ReleaseSFNTFunc and GetSFNTFunc
		 <4>	  5/3/90	RB		cant remember any changes
		 <3>	 3/20/90	CL		type changes for Microsoft
		 <2>	 2/27/90	CL		getting bbs headers
	   <3.0>	 8/28/89	sjk		Cleanup and one transformation bugfix
	   <2.2>	 8/14/89	sjk		1 point contours now OK
	   <2.1>	  8/8/89	sjk		Improved encryption handling
	   <2.0>	  8/2/89	sjk		Just fixed EASE comment
	   <1.5>	  8/1/89	sjk		Added composites and encryption. Plus some enhancements.
	   <1.4>	 6/13/89	SJK		Comment
	   <1.3>	  6/2/89	CEL		16.16 scaling of metrics, minimum recommended ppem, point size 0
									bug, correct transformed integralized ppem behavior, pretty much
									so
	   <1.2>	 5/26/89	CEL		EASE messed up on "c" comments
	  <ù1.1>	 5/26/89	CEL		Integrated the new Font Scaler 1.0 into Spline Fonts
	   <1.0>	 5/25/89	CEL		Integrated 1.0 Font scaler into Bass code for the first time.

    To Do:
*/

#ifdef PC_OS

#define NOT_ON_THE_MAC
#define INTEL
#define NO_CHECK_TRASHED_MEMORY

#endif

#ifdef NOT_ON_THE_MAC
  #define true 1
  #define false 0
#else
  #include <types.h>
#endif

#define ONEFIX      ( 1L << 16 )
#define ONEHALFFIX  0x8000L
#define ONEVECSHIFT 16
#define HALFVECDIV  (1L << (ONEVECSHIFT-1))

typedef char int8;
typedef unsigned char uint8;
typedef short int16;
typedef unsigned short uint16;
typedef long int32;
typedef unsigned long uint32;

typedef short FUnit;
typedef unsigned short uFUnit;
typedef int  F26Dot6;

typedef struct {
    Fixed       transform[3][3];
} transMatrix;

typedef struct {
    Fixed       x, y;
} vectorType;

/* Private Data Types */
typedef struct {
    int16 xMin;
    int16 yMin;
    int16 xMax;
    int16 yMax;
} BBOX;

typedef struct {
    F26Dot6 xMin;
    F26Dot6 yMin;
    F26Dot6 xMax;
    F26Dot6 yMax;
} BBOX2;

#ifndef boolean
#define boolean int
#endif

#ifdef INTEL

void * _cdecl memcpy (void far *, const void far *, unsigned);
void * _cdecl memset (void far *, int, unsigned);

#define RELEASE_MEM_FRAG

//#define SWAPL(a)      ((((a)&0xff) << 24) | (((a)&0xff00) << 8) | (((a)&0xff0000) >> 8) | ((a) >> 24))
#define SWAPWINC(a)     SWAPW(*(a)); a++

//signed      SWAPW (unsigned a);
signed long SWAPL (unsigned long a);

typedef int LoopCount;
typedef int ArrayIndex;

#ifndef M_I386

#define FAR             far

#define SWAPW(a)        (signed) (((unsigned short) (a) << 8) + ((unsigned short) (a) >> 8))
#define SHORTMUL(a,b)   ((short) (a) * (long) ((short) (b)))/* ShortMul(a,b) */

extern  int32           ShortMul(int16, int16);
extern  int32           FAR ShortMulFar(int16, int16);
extern  int32           ShortDiv(int32, int16);


#else

#define FAR

#define SWAPW(a)        (signed) (((((unsigned char *) &(a)) [1]) << 8) + ((unsigned char *) &(a)) [0])
#define SHORTMUL(a,b)   (int32)((int32)(a) * (int32)(b))

#endif


#else

#define SWAPW(a)        (a)
#define SWAPWINC(a)     (*(a)++)
#define SWAPL(a)        (a)

typedef int16   LoopCount;      /* short gives us a DBF */
typedef int32   ArrayIndex;     /* avoids EXT.L */

#define SHORTMUL(a,b)   (int32)((int16)(a) * (int16)(b))
#define SHORTDIV(a,b)   (int32)((int16)(a) / (int16)(b))

#define FAR

#endif  /* intel */

typedef void (*voidFunc) ();

typedef void FAR * voidPtr;

typedef void (*ReleaseSFNTFunc) (voidPtr);
typedef void FAR * (*GetSFNTFunc) (long, long, long);
