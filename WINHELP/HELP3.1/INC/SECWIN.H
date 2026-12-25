/*****************************************************************************
*
*  SECWIN.H
*
*  Copyright (C) Microsoft Corporation 1990.
*  All Rights reserved.
*
******************************************************************************
*
*  Module Intent
*
*  Type and constant defininitions for Secondary Window stuff
*
******************************************************************************
*
*  Testing Notes
*
******************************************************************************
*
*  Current Owner:  LeoN
*
******************************************************************************
*
*  Released by Development:
*
******************************************************************************
*
*  Revision History:
* 14-Oct-1990 JohnSc    Created
* 15-Oct-1990 LeoN      Added runtime prototypes
* 19-Oct-1990 LeoN      Added virtual screen sizes & changed SetHelpFocus to
*                       FFocusSzHde
* 23-Oct-1990 LeoN      Logical screen size is 1024 by 1024, Add Destroy2nd
* 15-Nov-1990 LeoN      Added HWSMAG and cWsmagMax
* 03-Dec-1990 LeoN      Added RGWSMAG struct
* 07-Dec-1990 LeoN      Added HwndMemberSz
* 13-Dec-1990 LeoN      Add parameter to FFocusSzHde
* 22-Jan-1991 LeoN      Add InvalidateMember
* 01-Feb-1991 LeoN      FFocusSzHde, HwndMemberSz, InvalidateMember take near
*                       strings.
* 16-Apr-1991 RobertBu  Added prototype for InformWindow() (#1037, #1031)
* 06-Aug-1991 LeoN      HELP31 #1260: Add FIsSecondaryQde
* 08-Aug-1991 LeoN      Move SetHotHwnd & UnSetHotHwnd here.
* 26-Sep-1991 LeoN      HELP31 #1308: Add NszMemberCur
*
*****************************************************************************/

/*****************************************************************************
*
*                               Defines
*
*****************************************************************************/

/*
  These flags are set in wsmag.grf if the corresponding struct
  member is valid.  If the flag is clear, the default value should
  be used.
*/
#define fWindowClass    0x0001
#define fWindowMember   0x0002
#define fWindowCaption  0x0004
#define fWindowX        0x0008
#define fWindowY        0x0010
#define fWindowDX       0x0020
#define fWindowDY       0x0040
#define fWindowMaximize 0x0080
#define fWindowRgbMain  0x0100
#define fWindowRgbNSR   0x0200

/*
  This flag is set in wsmag.grf to indicate that a
   secondary window "stays on top".
*/
#define fWindowOnTop    0x0400

/*
  array sizes
*/
#define cchWindowClassMax   10
#define cchWindowMemberMax  9
#define cchWindowCaptionMax 51
#define cWsmagMax           6           // max total number of wsmags in file

// Virtual screen size for secondary window size and position specifications
//
#define dxVirtScreen        1024
#define dyVirtScreen        1024

/*****************************************************************************
*
*                               Typedefs
*
*****************************************************************************/

/*
  Window smag struct contains info about a secondary window: caption,
  placement, maximization state, and background color of main and
  non-scrolling regions.
*/
typedef struct WINDOWSMAG
  {
  WORD  grf;              // set flag if not using default (value given)
  CHAR  rgchClass  [ cchWindowClassMax   ];
  CHAR  rgchMember [ cchWindowMemberMax  ];
  CHAR  rgchCaption[ cchWindowCaptionMax ];
  INT   x, y, dx, dy;
  WORD  wMax;             // iconized, normal, or maximized (REVIEW values??)
  LONG  rgbMain, rgbNSR;  // main and non-scrolling region rgb values

  } WSMAG, FAR *QWSMAG;

typedef GH      HWSMAG;

typedef struct {
  WORD  cWsmag;           // number of window smags to follow
  WSMAG rgwsmag[cWsmagMax]; // array of window smags
  } RGWSMAG, FAR *QRGWSMAG;

typedef GH      HRGWSMAG;

/*****************************************************************************
*
*                               Prototypes
*
*****************************************************************************/

VOID FAR PASCAL Destroy2nd      (VOID);
BOOL FAR PASCAL FFocusSzHde     (NSZ, HDE, BOOL);
VOID FAR PASCAL SetFocusHwnd    (HWND);
HWND FAR PASCAL HwndMemberNsz   (NSZ);
VOID FAR PASCAL InvalidateMember(NSZ);
VOID FAR PASCAL InformWindow    (WORD wAction, LH lh);
BOOL FAR PASCAL FIsSecondaryQde (QDE);
VOID FAR PASCAL SetHotHwnd      (HWND);
VOID FAR PASCAL UnSetHotHwnd    (HWND);
NSZ  FAR PASCAL NszMemberCur    (VOID);
