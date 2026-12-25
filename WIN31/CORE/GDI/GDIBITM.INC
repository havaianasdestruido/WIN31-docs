;/*	GDIBITM.INC



Bitmap		struc							    ;*/ typedef struct {		    /*
  bmType	dw	0	; 0 means memory bitmap.		    ;*/ unsigned short int bmType;	    /*
  bmWidth	dw	0	; Width of bitmap in pixels		    ;*/ unsigned short int bmWidth;	    /*
  bmHeight	dw	0	; Height of bitmap in pixels		    ;*/ unsigned short int bmHeight;	    /*
  bmWidthBytes	dw	0	; #bytes per scan line			    ;*/ unsigned short int bmWidthBytes;    /*
  bmPlanes	db	0	; # of planes in bitmap 		    ;*/ Byte		   bmPlanes;	    /*
  bmBitsPixel	db	0	; # of bits per pixel			    ;*/ Byte		   bmBitsPixel;     /*
  bmBits	dd	0	; Far pointer to bits of main memory bitmap ;*/ Byte FAR	   *bmBits;	    /*
Bitmap		ends							    ;*/ } BITMAP;			    /*




;	The bitmap descriptor must be kept in main memory so that
;	the lpDevice field in the DC can be passed off to the OEM
;	code regardless of whether the DC is to a main memory bitmap
;	or the device (want to avoid checking and having to pick
;	up a different pointer based on whether the DC is to a real
;	device or a memory bitmap).

ipBitmap	    struc						    ;*/ typedef struct	{		  /*
  ilBitmapOverhead  db	SIZE BITMAP dup (?)				    ;*/ BITMAP		ilBitmapOverhead; /*
  bmWidthPlanes     dd	0	; Product of bmWidthBytes and bmHeight	    ;*/ DWORD		   bmWidthPlanes; /*
  bmlpPDevice	    dd	0	; Pointer to associated PDevice 	    ;*/ Byte FAR	   *bmlpPDevice;  /*
  bmSegmentIndex    dw	0						    ;*/ unsigned short int bmSegmentIndex; /*
  bmScanSegment     dw	0						    ;*/ unsigned short int bmScanSegment; /*
  bmFillBytes	    dw	0						    ;*/ unsigned short int bmFillBytes;   /*
		    dw	0						    ;*/ unsigned short int futureUse4;	  /*
		    dw	0						    ;*/ unsigned short int futureUse5;	  /*
  ipBits	    db	?	; The bits will start here		    ;*/ Byte		ipBits[1];	  /*
ipBitmap	    ends						    ;*/ } IPBITMAP;			  /*

bmSegPlane1	    equ ipBits	;Segment of first plane goes here


;	The internal logical bitmap consists of the logical object
;	overhead and a global handle to the bitmap


ilBitmap	    struc						    ;*/ typedef struct	{		    /*
		    db	SIZE ilObjHead dup (?)				    ;*/ ILOBJHEAD	   ilBitmapHead;    /*
  bmhBits	    dw	0	; Global handle to real bitmap		    ;*/ GLOBALHANDLE	   bmhBits;	    /*
  bmCount	    dw	0	; various flags 			    ;*/ short		   bmCount;	    /*
  bmhDC 	    dw	0	; DC the bitmap is selected into	    ;*/ LOCALHANDLE	   bmhDC;	    /*
  bmMagicX	    dw	0	; screen graber X			    ;*/ short		   bmMagicX;	    /*
  bmMagicY	    dw	0	; screen graber Y			    ;*/ short		   bmMagicY;	    /*
  bmhPlane	    dw	0	; Handle to the separate plane		    ;*/ GLOBALHANDLE	   bmhPlane;	    /*
  bmhPDevice	    dw	0	; handle to owner PDevice (device bitmap)   ;*/ GLOBALHANDLE	   bmhPDevice;	    /*
  bmpLDevice	    dw	0	; handle to owner LDevice (device bitmap)   ;*/ GLOBALHANDLE	   bmpLDevice;	    /*
  bmFlags	    dw	0	; >64K flag goes here			    ;*/ short		   bmFlags;	    /*

ilBitmap	    ends						    ;*/ } ILBITMAP;			    /*

BITMAP_SELECTED     equ     00000001b
BITMAP_64K	    equ     00000001b
BITMAP_DEVICE	    equ     00000010b	; bitmap specifics managed by device


; structures used for Device Independent Bitmap (DIB) processing.
; all taken out of Presentation Manager's documentation 
;  Tuesday 25-October-1988 15:04   -by-   Ron Gery [rong]

; C definitions are provided below (separately).

; triple used in PM1.1 (BitmapCoreInfo) format color table
RGBTriple	    struc	
  rgbtBlue 	    db	0
  rgbtGreen 	    db	0
  rgbtRed 	    db	0
RGBTriple	    ends

; RGB DWORD used in PM2.0 format color table
RGBQuad		    struc
  rgbBlue 	    db	0
  rgbGreen 	    db	0
  rgbRed 	    db	0
  rgbReserved 	    db	0
RGBQuad		    ends

BitmapCoreHeader    struc
  bcSize 	    dd	0
  bcWidth 	    dw	0
  bcHeight 	    dw	0
  bcPlanes 	    dw	0
  bcBitCount 	    dw	0
BitmapCoreHeader    ends

; new format bitmap structure based on PM2.0 format DCR.
;  Tuesday 23-May-1989 16:05   -by-   Ron Gery [rong]

BitmapInfoHeader    struc
  biSize 	    dd	0
  biWidth 	    dd	0
  biHeight 	    dd	0
  biPlanes 	    dw	0
  biBitCount 	    dw	0

  biCompression	    dd	0
  biSizeImage 	    dd	0
  biXPelsPerMeter   dd	0
  biYPelsPerMeter   dd	0
  biClrUsed	    dd	0
  biClrImportant    dd	0 
BitmapInfoHeader    ends

BitmapInfo	    struc
  bmiHeader	db (SIZE BITMAPINFOHEADER) DUP (?)
  bmiColors	db ?			; array of RGBQUADS
BitmapInfo	    ends

BitmapCoreInfo	    struc
  bmciHeader	db (SIZE BITMAPCOREHEADER) DUP (?)
  bmciColors	db ?			; array of RGBTRIPLES
BitmapCoreInfo	    ends


; constants for DIBs

NO_COLOR_TABLE	equ	9	; bitcount cutoff for having color table

CBM_INIT	equ	04h	; initialize bitmap in CreateDIBitmap

DIBB_SET	equ	0
DIBB_GET	equ	1

; constants for the biCompression field
BI_RGB		equ	0
BI_RLE8		equ	1
BI_RLE4		equ	2

; constants for OEM's BitmapBits
DBB_SET		equ	1
DBB_GET		equ	2
DBB_COPY	equ	4

	if	0
*/

/* C definitions for DIBs, as defined in windows.h */

typedef struct {
	DWORD	bcSize;
	WORD	bcWidth;
	WORD	bcHeight;
	WORD	bcPlanes;
	WORD	bcBitCount;
} BITMAPCOREHEADER;
typedef BITMAPCOREHEADER FAR *LPBITMAPCOREHEADER;
typedef BITMAPCOREHEADER *PBITMAPCOREHEADER;

typedef struct {
  	DWORD	   biSize;
  	DWORD	   biWidth;
  	DWORD	   biHeight;
  	WORD	   biPlanes;
  	WORD	   biBitCount;

	DWORD	   biCompression;
	DWORD	   biSizeImage;
	DWORD	   biXPelsPerMeter;
	DWORD	   biYPelsPerMeter;
	DWORD	   biClrUsed;
	DWORD	   biClrImportant;
} BITMAPINFOHEADER;

typedef BITMAPINFOHEADER FAR *LPBITMAPINFOHEADER;
typedef BITMAPINFOHEADER *PBITMAPINFOHEADER;

typedef struct {
	BYTE	rgbtBlue;
	BYTE	rgbtGreen;
	BYTE	rgbtRed;
} RGBTRIPLE;

typedef struct {
	BYTE	rgbBlue;
	BYTE	rgbGreen;
	BYTE	rgbRed;
	BYTE	rgbReserved;
} RGBQUAD;

typedef struct { 
    BITMAPINFOHEADER	bmiHeader;
    RGBQUAD		bmiColors[1];
} BITMAPINFO;
typedef BITMAPINFO FAR *LPBITMAPINFO;
typedef BITMAPINFO *PBITMAPINFO;

typedef struct { 
    BITMAPCOREHEADER	bmciHeader;
    RGBTRIPLE		bmciColors[1];
} BITMAPCOREINFO;
typedef BITMAPCOREINFO FAR *LPBITMAPCOREINFO;
typedef BITMAPCOREINFO *PBITMAPCOREINFO;



/* constants for the biCompression field */
#define BI_RGB      0L
#define BI_RLE8     1L
#define BI_RLE4     2L

#define BITMAP_SELECTED     0x01
#define BITMAP_64K	    0x01
#define	BITMAP_DEVICE	    0x02

/*
	endif
;*/
