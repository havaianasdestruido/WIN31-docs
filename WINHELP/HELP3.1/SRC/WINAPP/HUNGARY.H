/*------------------------------------------------------------------------
|                                                                        |
|   hungary.h -- Standard pro-Hungarian faction's definitions            |
|                                                                        |
|   Copyright (c) Microsoft Corporation, 1986, 1987                      |
|                                                                        |
------------------------------------------------------------------------*/



/*------------------------------------------------------------------------
|                                                                        |
|   This module consists mostly of shorter definitions for verbose       |
|   Windows type names.  We also include some standard Hungarian         |
|   definitions such as fTrue/fFalse.  Finally, there are some Windows   |
|   CBT software-wide definitions for things such as tag types.          |
|                                                                        |
------------------------------------------------------------------------*/



/*------------------------------------------------------------------------
|   Modification History                                                 |
|   850314  cbl Created.                                                 |
|   861001  far Modified for Help          |
------------------------------------------------------------------------*/

#undef  FAR

#define QWORD   WORD far *
#define PCH     PSTR
#define QCH     LPSTR
#define QINT    LPINT
typedef long far *QLNG;
#define HND     HANDLE
#define HMEM    HANDLE          /* memory                               */
#define HINS    HANDLE          /* instance                             */
#define HACCEL  HANDLE    /* accelarator table handle     */
#define HICO    HICON
#define HMNU    HMENU
#define HFNT    HFONT
#define HBRS    HBRUSH
#define HBIT    HBM
#define HCUR    HCURSOR
#define PHND    SPHANDLE
#define QHND    LPHANDLE
#define QPRC    FARPROC
#define PPRC    NEARPROC
#define BIT     BITMAP
#define PBIT    PBITMAP
#define QBIT    LPBITMAP
#define PT      POINT
#define PPT     PPOINT
#define QPT     LPPOINT
#define RCT     RECT
#define PRCT    PRECT
#define QRCT    LPRECT
#define CLS     WNDCLASS
#define PCLS    PWNDCLASS
#define QCLS    LPWNDCLASS
#define QMSG    LPMSG
#define WST     WNDSTRUCT
#define QWST    LPWNDSTRUCT
#define PST     PAINTSTRUCT
#define PPST    PPAINTSTRUCT
#define QPST    LPPAINTSTRUCT
#define CST     CREATESTRUCT
#define QCST    LPCREATESTRUCT
#define BRS     LOGBRUSH
#define PBRS    PLOGBRUSH
#define QBRS    LPLOGBRUSH
#define PAT     PATTERN
#define PPAT    PPATTERN
#define QPAT    LPPATTERN
#define PEN     LOGPEN
#define PPEN    PLOGPEN
#define QPEN    LPLOGPEN
#define LF      LOGFONT
#define PLF     PLOGFONT
#define QLF     LPLOGFONT

#define fFalse  FALSE
#define fTrue   TRUE

/* definition of the arguments that go into a dialog box routine - no parens! */
#define DIALOGDEF       HWND, unsigned, int, long

typedef int     MNU;            /* menu type                            */
typedef int     DLG;            /* dialog type                          */
typedef unsigned char UCHAR;
typedef HDC HGS;
typedef WORD  USHORT;


#ifndef DEBUG
#define AssertF(f)
#else   /* DEBUG */

extern void far FatalPchW(PCH, int);
#define AssertF(f)                                                      \
                {                                                       \
                if (!(f))                                               \
                    FatalPchW(__FILE__, __LINE__);                      \
                }
#endif  /* DEBUG */
