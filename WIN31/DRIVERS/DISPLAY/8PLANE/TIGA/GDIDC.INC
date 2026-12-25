;------------------------------------------------------------------------;
;  MS-Windows Driver      Copyright (c) 1988,1991 Texas Instruments, Inc ;
;------------------------------------------------------------------------;
;  FILE: GDIDC.INC                                                       ;
;                                                                        ;
;------------------------------------------------------------------------;
; 09/26/89                                                               ;
;------------------------------------------------------------------------;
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
DRAWMODE        ends                                                        ;*/ } DRAWMODE;                   /*





LDeviceBlock    struc                                                       ;*/ typedef     struct {                      /*
  OEMBitblt     dd      0               ; Vectors to the Thunks for the     ;*/ short              (FAR *OEMBitblt)();    /*
  OEMColorInf   dd      0               ;    OEM code                       ;*/ short              (FAR *OEMColorInf)();  /*
  OEMControl    dd      0                                                   ;*/ short              (FAR *OEMControl)();   /*
  OEMDisable    dd      0                                                   ;*/ short              (FAR *OEMDisable)();   /*
  OEMEnable     dd      0                                                   ;*/ short              (FAR *OEMEnable)();    /*
  OEMEnumDFonts dd      0                                                   ;*/ short              (FAR *OEMEnumDFonts)();/*
  OEMEnumObj    dd      0                                                   ;*/ short              (FAR *OEMEnumObj)();   /*
  OEMOutput     dd      0                                                   ;*/ short              (FAR *OEMOutput)();    /*
  OEMPixel      dd      0                                                   ;*/ DWORD              (FAR *OEMPixel)();     /*
  OEMRealizeO   dd      0                                                   ;*/ short              (FAR *OEMRealizeO)();  /*
  OEMStrblt     dd      0                                                   ;*/ DWORD              (FAR *OEMStrblt)();    /*
  OEMScanLR     dd      0               ; device specific routines          ;*/ short              (FAR *OEMScanLR)();    /*
  OEMDeviceMode dd      0               ; device specific routines          ;*/ short              (FAR *OEMDeviceMode)();/*

  OEMExtTextOut dd      0               ; new 1.5 routines                  ;*/ DWORD              (FAR *OEMExtTextOut)();/*
  OEMCharWidths dd      0               ;                                   ;*/ short              (FAR *OEMCharWidths)();/*
  OEMDevBitmap  dd      0               ;                                   ;*/ short              (FAR *OEMDevBitmap)(); /*
  FastRectBorder dd     0               ;                                   ;*/ short              (FAR *FastRectBorder)();/*
  OEMSetAttrs   dd      0               ;                                   ;*/ short              (FAR *SetAttrs)();     /*

  DevDCRefCnt   dw      0               ;# outstanding DCs for this device  ;*/ short               DevDCRefCnt;          /*
  hPDevBlock    dw      0               ;Start of physical device chain     ;*/ LOCALHANDLE         hPDevBlock;           /*
  LDevAtom      dw      0               ;Device's name atom                 ;*/ unsigned short      LDevAtom;             /*
  hModule       dw      0               ;Device's module handle             ;*/ unsigned short      hModule;              /*
  hNextLogDev   dw      0               ;Handle to next logical device      ;*/ LOCALHANDLE         hNextLogDev;          /*
LDeviceBlock    ends                                                        ;*/ } LDEVICEBLOCK;                           /*





DisplayContext  struc                                                       ;*/ typedef     struct {           /*

                db      (SIZE ilObjHead) dup (?)                            ;*/ ILOBJHEAD      SayWhatBro;     /*
  DCFlags       db      ?       ;Various flags                              ;*/ Byte           DCFlags;        /*
  DCFlags2      db      ?       ;More various flags                         ;*/ Byte           DCFlags2;       /*
  hMetaFile     dw      ?       ;Handle to metafile if metefile or banding  ;*/ LOCALHANDLE    hMetaFile;      /*
  hClipRgn      dw      ?       ;Handle to user defined clip region         ;*/ LOCALHANDLE    hClipRgn;       /*

  hPDevice      dw      ?       ;Handle to physical device (global)         ;*/ GLOBALHANDLE   hPDevice;       /*
  hLPen         dw      ?       ;Handle to current logical pen              ;*/ LOCALHANDLE    hLPen;          /*
  hLBrush       dw      ?       ;Handle to current logical brush            ;*/ LOCALHANDLE    hLBrush;        /*
  hLFont        dw      ?       ;Handle to current logical font             ;*/ LOCALHANDLE    hLFont;         /*
  hBitMap       dw      ?       ;Handle to bitmap descriptor                ;*/ LOCALHANDLE    hBitMap;        /*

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
  pPDeviceBlock dw      ?       ;Near pointer to Physical device block      ;*/ Byte           *pPDeviceBlock; /*
  pPPen         dw      ?       ;Near pointer to OEM pen data               ;*/ Byte           *pPPen;         /*
  pPBrush       dw      ?       ;Near pointer to OEM Brush data             ;*/ Byte           *pPBrush;       /*
  pPFontTrans   dw      ?       ;Near pointer to text transform             ;*/ Byte           *pPFontTrans;   /*
  lpPFont       dd      ?       ;Far  pointer to physical font              ;*/ Byte FAR       *lpPFont;       /*

  Translate     db      (SIZE  PTTYPE) DUP (?)      ; an accelerator        ;*/ PTTYPE         Translate;      /*
  phDrwMode     db      (SIZE DRAWMODE) dup (?)                             ;*/ DRAWMODE       phDrwMode;      /*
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

  DCSaveLevel   dw      ?       ;Save level of the DC                       ;*/ short          DCSaveLevel;    /*
  DCLockCount   dw      ?       ;Lock reference count                       ;*/ short          DCLockCount;    /*


;       The following fields don't change when a restore DC is performed


  hVisRgn       dw      ?       ;Handle to visible region                   ;*/ LOCALHANDLE    hVisRgn;        /*
  DCOrgX        dw      ?       ;DC's origin                                ;*/ short          DCOrgX;         /*
  DCOrgY        dw      ?                                                   ;*/ short          DCOrgY;         /*
  lpPrintProc   dd      ?                                                   ;*/ FARPROC        lpPrintProc;    /*
  DCLogAtom     dw      ?       ;Logical device atom                        ;*/ short          DCLogAtom;      /*
  DCPhysAtom    dw      ?       ;Physical device atom                       ;*/ short          DCPhysAtom;     /*
  DCFileAtom    dw      ?       ;File name atom                             ;*/ short          DCFileAtom;     /*
  PostScaleX    dw      ?       ;                                           ;*/ short          PostScaleX;     /*
  PostScaleY    dw      ?       ;                                           ;*/ short          PostScaleY;     /*
  hLVBVisRgn    dw      ?       ;Handle to visible region                   ;*/ LOCALHANDLE    hLVBVisRgn;     /*
  LVBRect       db      (SIZE  RECT) DUP (?)                                ;*/ RECT           LVBRect;        /*
  globalDCFlags dw      ?       ;Logical device atom                        ;*/ short          globalDCFlags;  /*

DisplayContext  ends                                                        ;*/ } DCTYPE;                      /*


;       Fields for DCFlags

DCisMem         equ     00000001b       ;DC is to a memory bitmap
DCisLVB         equ     00000010b       ;DC is to a LVB
PartialDC       equ     10000000b       ;DC isn't complete yrt
FontDirty       equ     01000000b       ;Font has been invalidated
PenDirty        equ     00100000b       ;Pen has been invalidated
ClipDirty       equ     00010000b       ;Rao clip needs to be recomputed


;       Fields for DCFlags2

DRAFTFLAG       equ     00000001b
LVBDisabled     equ     00000010b
dfFont          equ     00000100b


;       Fields for globalDCFlags

DCDirty         equ     00000001b       ;VLB has been drawn to



        if      0

*/
#define DCisMem         0x01
#define DCisLVB         0x02
#define PartialDC       0x80
#define FontDirty       0x40
#define PenDirty        0x20
#define ClipDirty       0x10

#define DRAFTFLAG       0x01
#define LVBDisabled     0x02
#define dfFont          0x04

#define DCDirty         0x01

/*
        endif

;*/

