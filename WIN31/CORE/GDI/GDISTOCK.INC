;/*     GDISTOCK.INC


;       GDI Stock Logical Object Definitions

StockLObjects   Struc                                                       ;*/ typedef      struct {       /*
  hLWhiteBrush      dw      0           ;Handles to stock logical brushes   ;*/ LOCALHANDLE hLWhiteBrush;   /*
  hLltGreyBrush     dw      0                                               ;*/ LOCALHANDLE hLltGreyBrush;  /*
  hLGreyBrush       dw      0                                               ;*/ LOCALHANDLE hLGreyBrush;    /*
  hLdkGreyBrush     dw      0                                               ;*/ LOCALHANDLE hLdkGrekBrush;  /*
  hLBlackBrush      dw      0                                               ;*/ LOCALHANDLE hLBlackBrush;   /*
  hLHollowBrush     dw      0                                               ;*/ LOCALHANDLE hLHollowBrush;  /*
  hLWhitePen        dw      0           ;Handles to stock logical pens      ;*/ LOCALHANDLE hLWhitePen;     /*
  hLBlackPen        dw      0                                               ;*/ LOCALHANDLE hLBlackPen;     /*
  hLNullPen         dw      0                                               ;*/ LOCALHANDLE hLNullPen;      /*
  hLDotMarker       dw      0                                               ;*/ LOCALHANDLE hLDotMarker;    /*
  hLOEMFixedFont    dw      0           ;Handles to stock logical fonts     ;*/ LOCALHANDLE hLOEMFixedFont; /*
  hLAnsiFixedFont   dw      0                                               ;*/ LOCALHANDLE hLAnsiFixedFont;/*
  hLAnsiVarFont     dw      0                                               ;*/ LOCALHANDLE hLAnsiVarFont;  /*
  hSystemFont       dw      0                                               ;*/ LOCALHANDLE hSystemFont;    /*
  hDevDefaultFont   dw      0           ;Yet another font definition        ;*/ LOCALHANDLE hDevDefaultFont;/*
  hDefaultPalette   dw      0           ;the default color palette	    ;*/ LOCALHANDLE hDefaultPalette;/*
  hSystemFixedFont  dw      0           ;Yet another font definition        ;*/ LOCALHANDLE hSystemFixedFont;/*
StockLObjects   ends                                                        ;*/ } STOCKLOBJECTS;            /*


numStockFonts   equ     4               ;The number of stock fonts

BLACK_BRUSH	equ	4
BLACK_PEN	equ	7

SYSTEM_FONT	equ	13

        if      0
*/

/* Stock Logical Objects */
#define  WHITE_BRUSH         0
#define  LTGRAY_BRUSH        1
#define  GRAY_BRUSH          2
#define  DKGRAY_BRUSH        3
#define  BLACK_BRUSH         4
#define  NULL_BRUSH          5
#define  HOLLOW_BRUSH        NULL_BRUSH
#define  WHITE_PEN           6
#define  BLACK_PEN           7
#define  NULL_PEN            8
#define  OEM_FIXED_FONT     10
#define  ANSI_FIXED_FONT    11
#define  ANSI_VAR_FONT      12
#define  SYSTEM_FONT        13
#define  DEFAULT_FONT	    14
#define  DEFAULT_PALETTE    15
#define  SYSTEM_FIXED_FONT  16

/*
        endif
;*/
