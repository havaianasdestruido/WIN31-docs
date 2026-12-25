;/*     GDIDC.INC


DRAWMODE        struc                                                       ;*/ typedef     struct {          /*
  Rop2          dw      0       ;The 16-bit encoded logical op              ;*/ short             Rop2;       /*
  bkMode        dw      0       ;Background Mode (for text only)            ;*/ short             bkMode;     /*
  bkColor       dd      0       ;Physical background Color                  ;*/ DWORD             bkColor;    /*
  TextColor     dd      0       ;Physical text (forground) color            ;*/ DWORD             TextColor;  /*
  TBreakExtra   dw      0       ;Total pixles to stuff into a line          ;*/ short             TBreakExtra;/*
  BreakExtra    dw      0       ;Div(TBreakExtra, BreakCount)               ;*/ short             BreakExtra; /*
  BreakErr      dw      0       ;Running error term                         ;*/ short             BreakErr;   /*
  BreakRem      dw      0       ;Mod(TBreakExtra, BreakCount)               ;*/ short             BreakRem;   /*
  BreakCount    dw      0       ;Count of breaks in the line                ;*/ short             BreakCount; /*
  CharExtra     dw      0       ;Extra pixles to stuff after each char      ;*/ short             CharExtra;  /*
  LbkColor      dd      0       ;Logical background color                   ;*/ DWORD             LbkColor;   /*
  LTextColor    dd      0       ;Logical Text (forground) color             ;*/ DWORD             LTextColor; /*
DRAWMODE        ends                                                        ;*/ } DRAWMODE, FAR *LPDRAWMODE;  /*





LDeviceBlock    struc                                                       ;*/ typedef     struct {                      /*
  OEMBitblt     dd      0               ; Vectors to the Thunks for the     ;*/ short              (FAR *OEMBitblt)();    /*
  OEMColorInf   dd      0               ;    OEM code                       ;*/ short              (FAR *OEMColorInf)();  /*
  OEMControl    dd      0                                                   ;*/ short              (FAR *OEMControl)(LPBYTE,WORD,LPVOID,LPVOID);   /*
  OEMDisable    dd      0                                                   ;*/ short              (FAR *OEMDisable)();   /*
  OEMEnable     dd      0                                                   ;*/ short              (FAR *OEMEnable)();    /*
  OEMEnumDFonts dd      0                                                   ;*/ short              (FAR *OEMEnumDFonts)();/*
  OEMEnumObj    dd      0                                                   ;*/ short              (FAR *OEMEnumObj)(LPVOID,WORD,FARPROC,LPVOID);   /*
  OEMOutput     dd      0                                                   ;*/ short              (FAR *OEMOutput)(LPVOID,WORD,WORD,LPPOINT,LPBYTE,LPBYTE,LPDRAWMODE,LPRECT);  /*
  OEMPixel      dd      0                                                   ;*/ DWORD              (FAR *OEMPixel)();     /*
  OEMRealizeO   dd      0                                                   ;*/ short              (FAR *OEMRealizeO)();  /*
  OEMStrblt     dd      0                                                   ;*/ DWORD (FAR *OEMStrblt)(LPVOID,WORD,WORD,LPRECT,LPSTR,WORD,PHYSFONTTYPE FAR*,LPDRAWMODE,LPBYTE); /*
  OEMScanLR     dd      0               ; device specific routines          ;*/ short              (FAR *OEMScanLR)();    /*
  OEMDeviceMode dd	0		; device specific routines	    ;*/ short		   (FAR *OEMDeviceMode)();/*

  OEMExtTextOut dd	0		; new 1.5 routines		    ;*/ DWORD (FAR *OEMExtTextOut)(LPVOID,WORD,WORD,LPRECT,LPSTR,WORD,PHYSFONTTYPE FAR*,LPDRAWMODE,LPBYTE,WORD FAR*,LPRECT,WORD); /*
  OEMCharWidths dd	0		;				    ;*/ short		   (FAR *OEMCharWidths)(); /*
  OEMDevBitmap	dd	0		;				    ;*/ short		   (FAR *OEMDevBitmap)();  /*
  FastRectBorder dd	0		;				    ;*/ short		   (FAR *FastRectBorder)();/*
  OEMSetAttrs	dd	0		;				    ;*/ short		   (FAR *SetAttrs)();	   /*

  OEMDIBBits	dd	0		; Device Independent Bitmap stuff   ;*/ short		   (FAR *OEMDIBBits)();	   /*
  OEMCreateBit	dd	0		;				    ;*/ short		   (FAR *OEMCreateBit)();  /*
  OEMDIBtoScreen dd	0		;				    ;*/ short		   (FAR *OEMDIBtoScreen)();/*

  OEMSetPalette	dd	0		;				    ;*/ short		   (FAR *OEMSetPalette)(); /*
  OEMGetPalette	dd	0		;				    ;*/ short		   (FAR *OEMGetPalette)(); /*
  OEMSetPalTrans dd	0		;				    ;*/ short		   (FAR *OEMSetPalTrans)();/*
  OEMGetPalTrans dd	0		;				    ;*/ short		   (FAR *OEMGetPalTrans)();/*
  OEMUpdateCol	dd	0		; ordinal #26			    ;*/ short		   (FAR *OEMUpdateCol)();  /*

  OEMStretchBlt	dd	0		; ordinal #27			    ;*/ short		   (FAR *OEMStretchBlt)(); /*
  OEMStretchDIB	dd	0		; ordinal #28			    ;*/ short		   (FAR *OEMStretchDIB)(); /*
  OEMSelBitmap	dd	0		; ordinal #29			    ;*/ short		   (FAR *OEMSelBitmap)();  /*
  OEMBitmapBits	dd	0		; ordinal #30			    ;*/ short		   (FAR *OEMBitmapBits)(); /*

  RealOEMRealizeO dd	0		; If ATM hooked device, real entry  ;*/ short		   (FAR *RealOEMRealizeO)(); /*

  DevDCRefCnt   dw      0               ;# outstanding DCs for this device  ;*/ short               DevDCRefCnt;          /*
  hPDevBlock    dw      0               ;Start of physical device chain     ;*/ LOCALHANDLE         hPDevBlock;           /*
  LDevAtom      dw      0               ;Device's name atom                 ;*/ unsigned short      LDevAtom;             /*
  hModule       dw      0               ;Device's module handle             ;*/ unsigned short      hModule;              /*
  hNextLogDev   dw      0               ;Handle to next logical device      ;*/ LOCALHANDLE         hNextLogDev;          /*

  hPhysPalette	dw      0               ; handle to device physical palette ;*/ GLOBALHANDLE        hPhysPalette;         /*
  RealTime	dw      0               ; ID count of current realization   ;*/ WORD		    RealTime;		  /*
  fPaletteUse	dw      0               ; SYSPAL_STATIC or SYSTEM_NOSYSTEM  ;*/ WORD		    fPaletteUse;	  /*
LDeviceBlock    ends                                                        ;*/ } LDEVICEBLOCK;                           /*





DisplayContext  struc                                                       ;*/ typedef     struct {           /*

  MrDCHead	db      (SIZE ilObjHead) dup (?)                            ;*/ ILOBJHEAD      SayWhatBro;     /*
  DCFlags       db      ?       ;Various flags                              ;*/ Byte           DCFlags;        /*
  DCFlags2      db      ?       ;More various flags                         ;*/ Byte           DCFlags2;       /*
  hMetaFile     dw      ?       ;Handle to metafile if metefile or banding  ;*/ LOCALHANDLE    hMetaFile;      /*
  hClipRgn      dw      ?       ;Handle to user defined clip region         ;*/ LOCALHANDLE    hClipRgn;       /*

  hPDevice      dw      ?       ;Handle to physical device (global)         ;*/ GLOBALHANDLE   hPDevice;       /*
  hLPen         dw      ?       ;Handle to current logical pen              ;*/ LOCALHANDLE    hLPen;          /*
  hLBrush       dw      ?       ;Handle to current logical brush            ;*/ LOCALHANDLE    hLBrush;        /*
  hLFont        dw      ?       ;Handle to current logical font             ;*/ LOCALHANDLE    hLFont;         /*
  hBitMap       dw      ?       ;Handle to bitmap descriptor                ;*/ LOCALHANDLE    hBitMap;        /*
  dchPal        dw      ?       ;Handle to palette descriptor               ;*/ LOCALHANDLE    dchPal;         /*

  hLDevice      dw      ?       ;Handle to logical device block             ;*/ LOCALHANDLE    hLDevice;       /*
  hRaoClip      dw      ?       ;Handle to intersection of above            ;*/ LOCALHANDLE    hRaoClip;       /*
  hPDeviceBlock dw      ?       ;Handle to DC manager physical instance data;*/ LOCALHANDLE    hPDeviceBlock;  /*
                                ;  including the GDIInfo
  hPPen         dw      ?       ;Handle to current physical pen             ;*/ LOCALHANDLE    hPPen;          /*
  hPBrush       dw      ?       ;Handle to current physical brush           ;*/ LOCALHANDLE    hPBrush;        /*
  hPFontTrans   dw      ?       ;Handle to current physical form transform  ;*/ LOCALHANDLE    hPFontTrans;    /*
  hPFont        dw      ?       ;Handle to current physical font            ;*/ LOCALHANDLE    hPFont;         /*

  lpPDevice     dd      ?       ;FAR  pointer to physical device (or bitmap);*/ Byte FAR       *lpPDevice;     /*
  pLDevice      dw      ?       ;Near pointer to logical device block       ;*/ LDEVICEBLOCK   *pLDevice;      /*
  pRaoClip      dw      ?       ;Near pointer to Rao clip region            ;*/ Byte           *pRaoClip;      /*
  pPDeviceBlock dw	?	;Near pointer to Physical device block	    ;*/ PDEVICEBLOCK   *pPDeviceBlock; /*
  pPPen         dw      ?       ;Near pointer to OEM pen data               ;*/ Byte           *pPPen;         /*
  pPBrush       dw      ?       ;Near pointer to OEM Brush data             ;*/ Byte           *pPBrush;       /*
  pPFontTrans   dw      ?       ;Near pointer to text transform             ;*/ Byte           *pPFontTrans;   /*
  lpPFont	dd      ?       ;far pointer to physical font		    ;*/ PHYSFONTTYPE FAR *lpPFont;     /*
  nPFTIndex     dw      ?       ;PFT index for font or DEVICE_FONT          ;*/ WORD           nPFTIndex;      /*

  Translate     db      (SIZE  PTTYPE) DUP (?)      ; an accelerator        ;*/ PTTYPE         Translate;      /*
  phDrwMode     db      (SIZE DrawMode) dup (?)                             ;*/ DRAWMODE       phDrwMode;      /*
  LCurPosX      dw      ?       ;Logical current position                   ;*/ short          LCurPosX;       /*
  LCurPosY      dw      ?                                                   ;*/ short          LCurPosY;       /*
  WindowOrgX    dw      ?       ;Window origin                              ;*/ short          WndOrgX;        /*
  WindowOrgY    dw      ?                                                   ;*/ short          WndOrgY;        /*
  WindowExtX    dw      ?       ;Window extents                             ;*/ short          WndExtX;        /*
  WindowExtY    dw      ?                                                   ;*/ short          WndExtY;        /*
  ViewportOrgX  dw      ?       ;Viewport origin                            ;*/ short          VprtOrgX;       /*
  ViewportOrgY  dw      ?                                                   ;*/ short          VprtOrgY;       /*
  ViewportExtX  dw      ?       ;Viewport extent                            ;*/ short          VprtExtX;       /*
  ViewportExtY  dw      ?                                                   ;*/ short          VprtExtY;       /*
  UserVptOrgX   dw      ?       ;User's veiwport origin                     ;*/ short          UserVptOrgX;    /*
  UserVptOrgY   dw      ?                                                   ;*/ short          UserVptOrgY;    /*
  MapMode       dw      ?       ;Current mapping mode                       ;*/ short          MapMode;        /*
  XformFlags    dw      ?       ;Transform flags                            ;*/ short          XformFlags;     /*
  RelAbsMode    dw      ?       ;Relative/Absolute mode                     ;*/ short          RelAbsmode;     /*
  PolyFillMode  dw      ?       ;Polygon filling mode                       ;*/ short          PolyFillmode;   /*
  StretchBltMode dw     ?       ;Stretch Blt mode                           ;*/ short          StretchBltMode; /*


;       Things not used much should be at the end of the structure
;       since they might have an offset > 127.

  dcPlanes      db      ?       ;# Planes for raster devices or bitmaps     ;*/ Byte           dcPlanes;       /*
  dcBitsPixel   db      ?       ;Bits/pixel for raster devices or bitmaps   ;*/ Byte           dcBitsPixel;    /*
  PenWidthX     dw      ?       ;X width of current physical pen            ;*/ short          PenWidthX;      /*
  PenWidthY     dw      ?       ;Y width of current physical pen            ;*/ short          PenWidthY;      /*
  dcTextAlign   dw      ?       ;Stretch Blt mode                           ;*/ short          dcTextAlign;    /*
  dcMapperFlags dd      ?                                                   ;*/ DWORD          dcMapperFlags;  /*
  BrushOrgX     dw      ?       ;Brush's origin                             ;*/ short          BrushOrgX;      /*
  BrushOrgY     dw      ?                                                   ;*/ short          BrushOrgY;      /*

  FontAspectX   dw      ?                                                   ;*/ short          FontAspectX;    /*
  FontAspectY   dw      ?                                                   ;*/ short          FontAspectY;    /*

  hFontWeights  dw      ?       ;local handle to font mapping weight table  ;*/ HANDLE         hFontWeights;   /*

  DCSaveLevel   dw      ?       ;Save level of the DC                       ;*/ short          DCSaveLevel;    /*
  DCLockCount   dw      ?       ;Lock reference count                       ;*/ short          DCLockCount;    /*


;       The following fields don't change when a restore DC is performed


  hVisRgn       dw      ?       ;Handle to visible region                   ;*/ LOCALHANDLE    hVisRgn;        /*
  DCOrgX        dw      ?       ;DC's origin                                ;*/ short          DCOrgX;         /*
  DCOrgY        dw      ?                                                   ;*/ short          DCOrgY;         /*
  lpPrintProc   dd      ?                                                   ;*/ short          (FAR *lpPrintProc)(HDC hDC, short err);    /*
  DCLogAtom     dw      ?       ;Logical device atom                        ;*/ short          DCLogAtom;      /*
  DCPhysAtom    dw      ?       ;Physical device atom                       ;*/ short          DCPhysAtom;     /*
  DCFileAtom    dw      ?       ;File name atom                             ;*/ short          DCFileAtom;     /*
  PostScaleX    dw      ?       ;                                           ;*/ short          PostScaleX;     /*
  PostScaleY    dw      ?       ;                                           ;*/ short          PostScaleY;     /*
  BoundsRect    db      (SIZE  RECT) DUP (?) ;Accumulated bounds rect       ;*/ RECT           BoundsRect;     /*
  LVBRect       db      (SIZE  RECT) DUP (?)                                ;*/ RECT           LVBRect;        /*
  lpNotifyProc	dd      ?       ;DC notification procedure                  ;*/ FARPROC        lpNotifyProc;   /*
  HookData	dd	?	;extra gunk for use by the application	    ;*/ DWORD          HookData;       /*
  globalDCFlags dw      ?       ;Logical device atom                        ;*/ short          globalDCFlags;  /*

; The last part of the DC is setup for DEBUG-ONLY fields.  A copy of the
; field must be duplicated in the ASM and C portions below.

ifdef DEBUG
  hNextDC       dw      ?       ;handle of next DC in DC chain              
endif

                if      0
*/

#ifdef DEBUG
  LOCALHANDLE    hNextDC;
#endif

/*
                endif

DisplayContext  ends                                                        ;*/ } DCTYPE;                      /*


;       Fields for DCFlags

DCisMem         equ     00000001b       ;DC is to a memory bitmap
BadVisRgn	equ	00000100b	;DC VisRgn is invalid
PartialDC       equ     10000000b       ;DC isn't complete yrt
FontDirty       equ     01000000b       ;Font has been invalidated
PenDirty        equ     00100000b       ;Pen has been invalidated
ClipDirty       equ     00010000b       ;Rao clip needs to be recomputed


;       Fields for DCFlags2

DRAFTFLAG       equ     00000001b
BANDINGFLAG 	equ	00000010b	; app is doing banding
dfFont          equ     00000100b
SimVectFont	equ	00001000b	; simulated vector font selected
deFont		equ	00010000b	;engine font
NORESETDC	equ	00100000b	; 0 - at CreateDC time
					; when set ResetDC is disabled
TT_NO_DX_MOD	equ	01000000b	;Micrografx's metafile recorder

;       Fields for globalDCFlags

DCDirty         equ     00000001b       ;VLB has been drawn to
LVBEnable       equ     00000010b	;LVB bounds accumulation Enabled
DCBoundsDirty	equ	00000100b	;if we have non-null bounds-rect
BoundsEnable	equ	00001000b	;Bounds accumulation Enabled

; flags for __WinFlags

WF_PMODE		EQU	01h	; Windows is running in Protected Mode
WF_CPU286		EQU	02h	; Windows is running on an 80286 cpu
WF_CPU386		EQU	04h	;    "     "	"     "  " 80386 cpu
WF_WIN286		EQU	10h	; Running Windows/286
WF_WIN386		EQU	20h	; Running Windows/386
WF_LARGEFRAME		EQU	0100h	; Running in EMS small frame
WF_SMALLFRAME		EQU	0200h	; Running in EMS large frame

; flags for Interfacing Device Enable routine	    - LinS 9/24/90

InquireInfo	=	00000001b	;Inquire Device GDI Info
EnableDevice	=	00000000b	;Enable Device
InfoContext	=	    8000h	;Inquire/Enable for information context
DC_ResetDevice	=	00000010b	;Reset Device Context

; dc notification codes

DCHR_INVALIDVISRGN =    0001h
DCHR_DELETE        =    0002h

; macro for walking DC chain.  Given r is a DC handle it will
; return the handle to the next DC in the chain in r or 0 if at the
; end.  r must be a register that can be used for addressing and it 
; assumes r != 0.
NextDC  macro   r
        mov     r,[r]
        mov     r,[r].hNextDC
        endm

; macro to catch overflow/underflow with int 1.  This can't be enabled until
; ALL object selection counts are maintained properly - palettes are not.
; [kensy]
CatchUnderOverflow      macro
        local   CUO_OK

ifdef NEVER
        jns     CUO_OK
        int     1
CUO_OK:
endif
        endm

        if      0

*/
#define DCisMem         0x01

#define BadVisRgn	0x04	//DC has a bad visrgn
#define PartialDC       0x80
#define FontDirty       0x40
#define PenDirty        0x20
#define ClipDirty       0x10

#define DRAFTFLAG       0x01
#define BANDINGFLAG 	0x02
#define dfFont          0x04
#define SimVectFont	0x08
#define deFont		0x10
#define NORESETDC	0x20	// This bit is not set at CreateDC
				// It is set in the middle of the page and
				// ResetDC is disabled.
#define TT_NO_DX_MOD	0x40	// DC is for Micrografx's metafile recorder

#define DCDirty     	0x01
#define LVBEnable       0x02
#define DCBoundsDirty	0x04
#define BoundsEnable	0x08

#define WF_PMODE	0x01	// Windows is running in Protected Mode
#define WF_CPU286	0x02	// Windows is running on an 80286 cpu
#define	WF_CPU386	0x04	//    "     "	"     "  " 80386 cpu
#define	WF_WIN286	0x10	// Running Windows/286
#define	WF_WIN386	0x20	// Running Windows/386
#define	WF_LARGEFRAME	0x0100	// Running in EMS small frame
#define	WF_SMALLFRAME	0x0200	// Running in EMS large frame

// Flags for interfacing Device Enable routines

#define     DC_INQUIRE	    0x01	/* Inquire Device GDI Info	   */
#define     DC_ENABLEDEVICE 0x00	/* Enable Device		   */
#define     DC_INFOCONTEXT  0x8000	/* Inquire/Enable for info context */
#define     DC_RESETDEVICE  0x02	/* Reset Device Context */

/*
        endif

;*/
