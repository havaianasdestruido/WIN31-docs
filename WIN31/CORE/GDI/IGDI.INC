; /*
; ATM HACK ALERT:
;
; The following routines are hooked by ATM and must therefore be called
; directly by GDI.  So, the entries have been commented out:
;
;	    CreateDC
;	    DeleteDC
;	    PlayMetaFile
;	    Escape
;	    EnumFonts
;	    GetCharWidth
;	    GetTextExtent
;	    SelectObject
;	    ExtTextOut
;

;----------------------------------------------------------------------------;
; This file is included only in the RETAIL version and it maps the GDI APIs  ;
; to the internal API (ie, the name starting with I) so that the calls to    ;
; these APIs from GDI itself does not go through the parameter validation    ;
; routines. In DEBUG, we will still call the actual APIs. This file is 	     ;
; included in GDIMACRO.INC so that most GDI files eventually include this    ;
; and also explicitly included in the following files:			     ;
;									     ;
; Some of the lines have been commented out as we do not validate the        ;
; corresponding functions in retail mode.			             ;
;									     ;
;   bloat.asm,layer.asm,line2gon.asm,mmstuff.asm,mrgscan.asm,muldiv.asm	     ;
;   rgnwalk.asm,testlc.asm,trig.asm,matchcol.c,qspline.c,qspline.c	     ;
;   spool.c,spool2.c,spool3.c,vttable.c					     ;
;									     ;
;  -by- Amit Chatterjee [amitc]	7/11/91					     ;
;----------------------------------------------------------------------------;

ifndef DEBUG

GetBitmapDimensionEx	   equ	<IGetBitmapDimensionEx>		;in WIN32.C
; GetBrushOrgEx		   equ	<IGetBrushOrgEx>     		;in WIN32.C
; GetCurrentPositionEx	   equ	<IGetCurrentPositionEx>		;in WIN32.C
GetTextExtentPoint	   equ	<IGetTextExtentPoint>		;in WIN32.C
; GetViewportExtEx	   equ	<IGetViewportExtEx>		;in WIN32.C
; GetViewportOrgEx	   equ	<IGetViewportOrgEx>		;in WIN32.C
;GetWindowExtEx		   equ	<IGetWindowExtEx>		;in WIN32.C
; GetWindowOrgEx	   equ	<IGetWindowOrgEx>		;in WIN32.C
OffsetViewportOrgEx	   equ	<IOffsetViewportOrgEx>		;in WIN32.C
OffsetWindowOrgEx	   equ	<IOffsetWindowOrgEx>		;in WIN32.C
SetBitmapDimensionEx	   equ	<ISetBitmapDimensionEx>		;in WIN32.C
SetViewportExtEx	   equ	<ISetViewportExtEx>		;in WIN32.C
SetViewportOrgEx	   equ	<ISetViewportOrgEx>		;in WIN32.C
SetWindowExtEx		   equ	<ISetWindowExtEx>		;in WIN32.C
SetWindowOrgEx		   equ	<ISetWindowOrgEx>		;in WIN32.C
MoveToEx		   equ	<IMoveToEx>			;in WIN32.C
ScaleViewportExtEx	   equ	<IScaleViewportExtEx>		;in WIN32.C
ScaleWindowExtEx	   equ	<IScaleWindowExtEx>		;in WIN32.C
GetAspectRatioFilterEx	   equ	<IGetAspectRatioFilterEx>	;in WIN32.C
				
AnimatePalette		   equ <IAnimatePalette>       		;in PALETTE.ASM
CreatePalette		   equ <ICreatePalette>			;in PALETTE.ASM
GetPaletteEntries	   equ <IGetPaletteEntries>		;in PALETTE.ASM
GetNearestPaletteIndex	   equ <IGetNearestPaletteIndex>	;in PALETTE.ASM
GetSystemPaletteEntries	   equ <IGetSystemPaletteEntries>	;in PALETTE.ASM
GetSystemPaletteUse	   equ <IGetSystemPaletteUse>		;in PALETTE.ASM
ResizePalette		   equ <IResizePalette>			;in PALETTE.ASM
SetPaletteEntries	   equ <ISetPaletteEntries>		;in PALETTE.ASM
SetSystemPaletteUse	   equ <ISetSystemPaletteUse>		;in PALETTE.ASM
UpdateColors		   equ <IUpdateColors>			;in PALETTE.ASM
AbortDoc		   equ <IAbortDoc>			;in PRNTCTL.C (new for Win 3.1)
EndPage			   equ <IEndPage>			;in PRNTCTL.C	(New for Win 3.1)
EndDoc			   equ <IEndDoc>			;in PRNTCTL.C	(New for Win 3.1)
StartDoc		   equ <IStartDoc>			;in PRNTCTL.C (new for 3.1)
StartPage		   equ <IStartPage>			;in PRNTCTL.C (new for 3.1)
SetAbortProc		   equ <ISetAbortProc>			;in PRNTCTL.C	(new for 3.1)
;CreateDC		   equ <ICreateDC>     	 		;in DCMAN1.ASM
CreateIC		   equ <ICreateIC>			;in DCMAN1.ASM
CreateCompatibleDC	   equ <ICreateCompatibleDC>		;in DCMAN1.ASM
;DeleteDC		   equ <IDeleteDC>			;in DCMAN2.ASM
RestoreDC		   equ <IRestoreDC>			;in DCMAN2.ASM
SaveDC			   equ <ISaveDC>			;in DCMAN2.ASM
DeleteObject		   equ <IDeleteObject>			;in OBJDEL.ASM
CreatePen		   equ <ICreatePen>			;in OBJMAN.ASM
CreatePenIndirect	   equ <ICreatePenIndirect>		;in OBJMAN.ASM
CreateHatchBrush	   equ <ICreateHatchBrush>		;in OBJMAN.ASM
CreatePatternBrush	   equ <ICreatePatternBrush>		;in OBJMAN.ASM
CreateBrushIndirect	   equ <ICreateBrushIndirect>		;in OBJMAN.ASM
CreateBitmap		   equ <ICreateBitmap>			;in OBJMAN.ASM
CreateBitmapIndirect	   equ <ICreateBitmapIndirect>		;in OBJMAN.ASM
CreateCompatibleBitmap	   equ <ICreateCompatibleBitmap>	;in OBJMAN.ASM
CreateDiscardableBitmap	   equ <ICreateDiscardableBitmap>	;in OBJMAN.ASM
CreateFont		   equ <ICreateFont>			;in OBJMAN.ASM
CreateFontIndirect	   equ <ICreateFontIndirect>		;in OBJMAN.ASM
CreateDIBPatternBrush	   equ <ICreateDIBPatternBrush>		;in OBJMAN.ASM
SetBitmapDimension	   equ <ISetBitmapDimension>		;in OBJMAN.ASM
GetBitmapDimension	   equ <IGetBitmapDimension>		;in OBJMAN.ASM
SetTextJustification	   equ <ISetTextJustification>		;in OBJMAN.ASM
SetTextCharacterExtra	   equ <ISetTextCharacterExtra>		;in OBJMAN.ASM
CopyMetaFile		   equ <ICopyMetaFile>			;in METAREC.C
CreateMetaFile		   equ <ICreateMetaFile>		;in METAREC.C
CloseMetaFile		   equ <ICloseMetaFile>			;in METAREC.C
DeleteMetaFile		   equ <IDeleteMetaFile>		;in METAPLAY.ASM
;PlayMetaFile		   equ <IPlayMetaFile> 		        ;in METAPLAY.ASM
GetMetaFile		   equ <IGetMetaFile>			;in METAPLAY.ASM
PlayMetaFileRecord	   equ <IPlayMetaFileRecord>		;in META.C
EnumMetaFile		   equ <IEnumMetaFile>			;in META.C
GetMetaFileBits		   equ <IGetMetaFileBits>		;in METAREC.C
SetMetaFileBits		   equ <ISetMetaFileBits>		;in METAREC.C
SetMetaFileBitsBetter	   equ <ISetMetaFileBitsBetter>		;in METAREC.C
DPtoLP			   equ <IDPtoLP>			;in XLATE.ASM
LPtoDP			   equ <ILPtoDP>			;in XLATE.ASM
CreateEllipticRgnIndirect  equ <ICreateEllipticRgnIndirect>	;in ARC.ASM
CreatePolygonRgn	   equ <ICreatePolygonRgn>		;in ARC.ASM
CreatePolyPolygonRgn	   equ <ICreatePolyPolygonRgn>		;in ARC.ASM
Ellipse			   equ <IEllipse>			;in ARC.ASM
Arc			   equ <IArc>				;in ARC.ASM
Pie			   equ <IPie>				;in ARC.ASM
Chord			   equ <IChord>				;in ARC.ASM
RoundRect		   equ <IRoundRect>			;in ARC.ASM
Rectangle		   equ <IRectangle>			;in RECT.C
FloodFill		   equ <IFloodFill>			;in FLOOD.ASM
ExtFloodFill		   equ <IExtFloodFill>			;in FLOOD.ASM
;Escape 		   equ <IEscape>			;in ESC.ASM (hooked by ATM)
EnumObjects		   equ <IEnumObjects>			;in ENUMOBJE.ASM
;EnumFonts		   equ <IEnumFonts>			;in ENUMFONT.ASM (hooked by ATM)
EnumFontFamilies	   equ <IEnumFontFamilies>		;in ENUMFONT.ASM (new for Win 3.1)
; GetCurrentPosition	   equ <IGetCurrentPosition>		;in GETSTUFF.ASM
; GetDCOrg		   equ <IGetDCOrg>			;in GETSTUFF.ASM
; GetBrushOrg		   equ <IGetBrushOrg>			;in GETSTUFF.ASM
; GetBkColor		   equ <IGetBkColor>			;in GETSTUFF.ASM
; GetBkMode		   equ <IGetBkMode>			;in GETSTUFF.ASM
; GetTextColor		   equ <IGetTextColor>			;in GETSTUFF.ASM
;GetTextAlign		   equ <IGetTextAlign>			;in GETSTUFF.ASM
;GetROP2		   equ <IGetROP2>			;in GETSTUFF.ASM
; GetStretchBltMode	   equ <IGetStretchBltMode>		;in GETSTUFF.ASM
; GetPolyFillMode	   equ <IGetPolyFillMode>		;in GETSTUFF.ASM
; GetMapMode		   equ <IGetMapMode>			;in GETSTUFF.ASM
; GetWindowOrg		   equ <IGetWindowOrg>			;in GETSTUFF.ASM
;GetWindowExt		   equ <IGetWindowExt>			;in GETSTUFF.ASM
; GetViewportOrg	   equ <IGetViewportOrg>		;in GETSTUFF.ASM
; GetViewportExt	   equ <IGetViewportExt>		;in GETSTUFF.ASM
;GetCharWidth		   equ <IGetCharWidth> 			;in CHARWID.ASM
GetPixel		   equ <IGetPixel>			;in SETPIXEL.ASM
SetPixel		   equ <ISetPixel>			;in SETPIXEL.ASM
GetStockObject		   equ <IGetStockObject>		;in STOCK.ASM
GetBitmapBits		   equ <IGetBitmapBits>			;in GDIINQ1.ASM
GetDeviceCaps		   equ <IGetDeviceCaps>			;in GDIINQ1.ASM
SetBitmapBits		   equ <ISetBitmapBits>			;in GDIINQ1.ASM
GetObject		   equ <IGetObject>			;in GDIINQ2.ASM
GetAspectRatioFilter	   equ <IGetAspectRatioFilter>		;in FASPECT.ASM
SetMapperFlags		   equ <ISetMapperFlags>		;in FASPECT.ASM
GetNearestColor		   equ <IGetNearestColor>		;in XFORMMAN.ASM
OffsetViewportOrg	   equ <IOffsetViewportOrg>		;in XFORMMAN.ASM
OffsetWindowOrg		   equ <IOffsetWindowOrg>		;in XFORMMAN.ASM
SetMapMode		   equ <ISetMapMode>			;in XFORMMAN.ASM
SetWindowExt		   equ <ISetWindowExt>			;in XFORMMAN.ASM
SetViewportExt		   equ <ISetViewportExt>		;in XFORMMAN.ASM
ScaleViewportExt	   equ <IScaleViewportExt>		;in XFORMMAN.ASM
ScaleWindowExt		   equ <IScaleWindowExt>		;in XFORMMAN.ASM
GetRgnBox		   equ <IGetRgnBox>			;in HELPER.ASM
;GetTextExtent		   equ <IGetTextExtent>		        ;in GETTEXTE.ASM
GetTextCharacterExtra	   equ <IGetTextCharacterExtra>		;in TEXTATTS.ASM
GetTextFace		   equ <IGetTextFace>			;in GETTEXTF.ASM
GetTextMetrics		   equ <IGetTextMetrics>		;in GETTEXTM.ASM
GetEnvironment		   equ <IGetEnvironment>		;in ENVIRON.ASM
SetEnvironment		   equ <ISetEnvironment>		;in ENVIRON.ASM
AddFontResource		   equ <IAddFontResource>		;in ADDFONTR.ASM
RemoveFontResource	   equ <IRemoveFontResource>		;in DELFONT.ASM
CreateScalableFontResource equ <ICreateScalableFontResource>	;in FONTENG2.ASM (new for Win 3.1)
GetGlyphOutline		   equ <IGetGlyphOutline>		;in FONTENG2.ASM (new for Win 3.1)
GetCharABCWidths	   equ <IGetCharABCWidths>		;in FONTENG2.ASM (new for Win 3.1)
GetOutlineTextMetrics	   equ <IGetOutlineTextMetrics>		;in FONTENG2.ASM (new for Win 3.1)
LineTo			   equ <ILineTo>			;in OUTMAN.ASM
MoveTo			   equ <IMoveTo>			;in OUTMAN.ASM
Polyline		   equ <IPolyline>			;in OUTMAN.ASM
LineDDA			   equ <ILineDDA>			;in LINEDDA.ASM

;MulDiv has no validation code, so we do not need the I variant.
;MulDiv			   equ <IMulDiv>			;in MULDIV.ASM

Polygon			   equ <IPolygon>			;in POLYGON.ASM
PolyPolygon		   equ <IPolyPolygon>			;in POLYGON.ASM
StretchBlt		   equ <IStretchBlt>			;in PATBL.ASM
BitBlt			   equ <IBitBlt>			;in PATBL.ASM
PatBlt			   equ <IPatBlt>			;in PATBL.ASM
SetBrushOrg		   equ <ISetBrushOrg>			;in GETPOBJ.ASM
UnrealizeObject		   equ <IUnrealizeObject>		;in GETPOBJ.ASM
ExcludeClipRect		   equ <IExcludeClipRect>		;in CLIPMAN.ASM
GetClipBox		   equ <IGetClipBox>			;in CLIPMAN.ASM
IntersectClipRect	   equ <IIntersectClipRect>		;in CLIPMAN.ASM
SelectClipRgn		   equ <ISelectClipRgn>			;in CLIPMAN.ASM
CreateRectRgnIndirect	   equ <ICreateRectRgnIndirect>		;in RG.ASM
EqualRgn		   equ <IEqualRgn>			;in RG.ASM
RectInRegion		   equ <IRectInRegion>			;in RG.ASM
RectVisible		   equ <IRectVisible>			;in RG.ASM
OffsetRgn		   equ <IOffsetRgn>			;in RG.ASM
OffsetClipRgn		   equ <IOffsetClipRgn>			;in RG.ASM
CombineRgn		   equ <ICombineRgn>			;in REGION.ASM
SetRectRgn		   equ <ISetRectRgn>			;in REGION.ASM
FillRgn			   equ <IFillRgn>			;in RGOUT.C
PtInRegion		   equ <IPtInRegion>			;in RGOUT.C
PaintRgn		   equ <IPaintRgn>			;in RGOUT.C
PtVisible		   equ <IPtVisible>			;in RGOUT.C
FrameRgn		   equ <IFrameRgn>			;in RGOUT.C
InvertRgn		   equ <IInvertRgn>			;in RGOUTZ.ASM
;SelectObject		   equ <ISelectObject> 		        ;in OBJSEL.ASM (hooked by ATM)
SetTextColor		   equ <ISetTextColor>			;in COLOR.ASM
SetBkColor		   equ <ISetBkColor>			;in COLOR.ASM
SetBkMode		   equ <ISetBkMode>			;in NEWXFORM.ASM
SetTextAlign		   equ <ISetTextAlign>			;in NEWXFORM.ASM
SetROP2			   equ <ISetROP2>			;in NEWXFORM.ASM
SetStretchBltMode	   equ <ISetStretchBltMode>		;in NEWXFORM.ASM
SetPolyFillMode		   equ <ISetPolyFillMode>		;in NEWXFORM.ASM
SetWindowOrg		   equ <ISetWindowOrg>			;in NEWXFORM.ASM
SetViewportOrg		   equ <ISetViewportOrg>		;in NEWXFORM.ASM
SetDIBits		   equ <ISetDIBits>			;in DIBITM.ASM
CreateDIBitmap		   equ <ICreateDIBitmap>		;in DIBITM.ASM
SetDIBitsToDevice	   equ <ISetDIBitsToDevice>		;in DIBITM.ASM
GetDIBits		   equ <IGetDIBits>			;in DIBITM.ASM
StretchDIBits		   equ <IStretchDIBits>			;in DIBSTRCH.ASM
;ExtTextOut		   equ <IExtTextOut>			;in TEXTOUT.C
TextOut			   equ <ITextOut>			;in TEXTOUT.C
ResetDC			   equ <IResetDC>		        ;in RESETDC.C

endif

if 0

*/

#ifndef DEBUG

#define	GetBitmapDimensionEx	   IGetBitmapDimensionEx	/* in WIN32.C */
// #define	GetBrushOrgEx	   IGetBrushOrgEx		/* in WIN32.C */
// #define	GetCurrentPositionEx   IGetCurrentPositionEx	/* in WIN32.C */
#define	GetTextExtentPoint	   IGetTextExtentPoint		/* in WIN32.C */
// #define	GetViewportExtEx   IGetViewportExtEx		/* in WIN32.C */
// #define	GetViewportOrgEx   IGetViewportOrgEx		/* in WIN32.C */
// #define	GetWindowExtEx	   IGetWindowExtEx		/* in WIN32.C */
// #define	GetWindowOrgEx	   IGetWindowOrgEx		/* in WIN32.C */
#define	OffsetViewportOrgEx	   IOffsetViewportOrgEx		/* in WIN32.C */
#define	OffsetWindowOrgEx	   IOffsetWindowOrgEx		/* in WIN32.C */
#define	SetBitmapDimensionEx	   ISetBitmapDimensionEx	/* in WIN32.C */
#define	SetViewportExtEx	   ISetViewportExtEx		/* in WIN32.C */
#define	SetViewportOrgEx	   ISetViewportOrgEx		/* in WIN32.C */
#define	SetWindowExtEx		   ISetWindowExtEx		/* in WIN32.C */
#define	SetWindowOrgEx		   ISetWindowOrgEx		/* in WIN32.C */
#define	MoveToEx		   IMoveToEx			/* in WIN32.C */
#define	ScaleViewportExtEx	   IScaleViewportExtEx		/* in WIN32.C */
#define	ScaleWindowExtEx	   IScaleWindowExtEx		/* in WIN32.C */
#define	GetAspectRatioFilterEx	   IGetAspectRatioFilterEx	/* in WIN32.C */


#define AnimatePalette		   IAnimatePalette 		/* in PALETTE.ASM */
#define CreatePalette		   ICreatePalette 		/* in PALETTE.ASM */
#define GetPaletteEntries	   IGetPaletteEntries 		/* in PALETTE.ASM */
#define GetNearestPaletteIndex	   IGetNearestPaletteIndex 	/* in PALETTE.ASM */
#define GetSystemPaletteEntries	   IGetSystemPaletteEntries 	/* in PALETTE.ASM */
#define GetSystemPaletteUse	   IGetSystemPaletteUse 	/* in PALETTE.ASM */
#define ResizePalette		   IResizePalette 		/* in PALETTE.ASM */
#define SetPaletteEntries	   ISetPaletteEntries 		/* in PALETTE.ASM */
#define SetSystemPaletteUse	   ISetSystemPaletteUse 	/* in PALETTE.ASM */
#define UpdateColors		   IUpdateColors 		/* in PALETTE.ASM */
#define AbortDoc		   IAbortDoc			/* in PRNTCTL.C (new for Win 3.1) */
#define EndPage			   IEndPage			/* in PRNTCTL.C	(New for Win 3.1) */
#define EndDoc			   IEndDoc			/* in PRNTCTL.C	(New for Win 3.1) */
#define StartDoc		   IStartDoc			/* in PRNTCTL.C (new for 3.1) */
#define StartPage		   IStartPage			/* in PRNTCTL.C (new for 3.1) */
#define SetAbortProc		   ISetAbortProc		/* in PRNTCTL.C	(new for 3.1) */
//#define CreateDC		   ICreateDC                    /* in DCMAN1.ASM */
#define CreateIC		   ICreateIC 			/* in DCMAN1.ASM */
#define CreateCompatibleDC	   ICreateCompatibleDC		/* in DCMAN1.ASM */
//#define DeleteDC		   IDeleteDC			/* in DCMAN2.ASM */
#define RestoreDC		   IRestoreDC			/* in DCMAN2.ASM */
#define SaveDC			   ISaveDC			/* in DCMAN2.ASM */
#define DeleteObject		   IDeleteObject		/* in OBJDEL.ASM */
#define CreatePen		   ICreatePen			/* in OBJMAN.ASM */
#define CreatePenIndirect	   ICreatePenIndirect		/* in OBJMAN.ASM */
#define CreateHatchBrush	   ICreateHatchBrush		/* in OBJMAN.ASM */
#define CreatePatternBrush	   ICreatePatternBrush		/* in OBJMAN.ASM */
#define CreateBrushIndirect	   ICreateBrushIndirect		/* in OBJMAN.ASM */
#define CreateBitmap		   ICreateBitmap		/* in OBJMAN.ASM */
#define CreateBitmapIndirect	   ICreateBitmapIndirect	/* in OBJMAN.ASM */
#define CreateCompatibleBitmap	   ICreateCompatibleBitmap	/* in OBJMAN.ASM */
#define CreateDiscardableBitmap	   ICreateDiscardableBitmap	/* in OBJMAN.ASM */
#define CreateFont		   ICreateFont			/* in OBJMAN.ASM */
#define CreateFontIndirect	   ICreateFontIndirect		/* in OBJMAN.ASM */
#define CreateDIBPatternBrush	   ICreateDIBPatternBrush	/* in OBJMAN.ASM */
#define SetBitmapDimension	   ISetBitmapDimension		/* in OBJMAN.ASM */
#define GetBitmapDimension	   IGetBitmapDimension		/* in OBJMAN.ASM */
#define SetTextJustification	   ISetTextJustification	/* in OBJMAN.ASM */
#define SetTextCharacterExtra	   ISetTextCharacterExtra	/* in OBJMAN.ASM */
#define CopyMetaFile		   ICopyMetaFile		/* in METAREC.C */
#define CreateMetaFile		   ICreateMetaFile		/* in METAREC.C */
#define CloseMetaFile		   ICloseMetaFile		/* in METAREC.C */
#define DeleteMetaFile		   IDeleteMetaFile		/* in METAPLAY.ASM */
//#define PlayMetaFile		   IPlayMetaFile 		/* in METAPLAY.ASM */
#define GetMetaFile		   IGetMetaFile			/* in METAPLAY.ASM */
#define PlayMetaFileRecord	   IPlayMetaFileRecord		/* in META.C */
#define EnumMetaFile		   IEnumMetaFile		/* in META.C */
#define GetMetaFileBits		   IGetMetaFileBits		/* in METAREC.C */
#define SetMetaFileBits		   ISetMetaFileBits		/* in METAREC.C */
#define SetMetaFileBitsBetter	   ISetMetaFileBitsBetter	/* in METAREC.C */
#define DPtoLP			   IDPtoLP			/* in XLATE.ASM */
#define LPtoDP			   ILPtoDP			/* in XLATE.ASM */
#define CreateEllipticRgnIndirect  ICreateEllipticRgnIndirect	/* in ARC.ASM */
#define CreatePolygonRgn	   ICreatePolygonRgn		/* in ARC.ASM */
#define CreatePolyPolygonRgn	   ICreatePolyPolygonRgn	/* in ARC.ASM */
#define Ellipse			   IEllipse			/* in ARC.ASM */
#define Arc			   IArc				/* in ARC.ASM */
#define Pie			   IPie				/* in ARC.ASM */
#define Chord			   IChord			/* in ARC.ASM */
#define RoundRect		   IRoundRect			/* in ARC.ASM */
#define Rectangle		   IRectangle			/* in RECT.C */
#define FloodFill		   IFloodFill			/* in FLOOD.ASM */
#define ExtFloodFill		   IExtFloodFill		/* in FLOOD.ASM */
//#define Escape		   IEscape			/* in ESC.ASM */ hooked by ATM
#define EnumObjects		   IEnumObjects			/* in ENUMOBJE.ASM */
//#define EnumFonts		   IEnumFonts 			/* in ENUMFONT.ASM */ hooked by ATM
#define EnumFontFamilies	   IEnumFontFamilies		/* in ENUMFONT.ASM (new for Win 3.1) */
// #define GetCurrentPosition	   IGetCurrentPosition		/* in GETSTUFF.ASM */
// #define GetDCOrg		   IGetDCOrg			/* in GETSTUFF.ASM */
// #define GetBrushOrg		   IGetBrushOrg			/* in GETSTUFF.ASM */
// #define GetBkColor		   IGetBkColor			/* in GETSTUFF.ASM */
// #define GetBkMode		   IGetBkMode			/* in GETSTUFF.ASM */
// #define GetTextColor		   IGetTextColor		/* in GETSTUFF.ASM */
// #define GetTextAlign		   IGetTextAlign		/* in GETSTUFF.ASM */
// #define GetROP2		   IGetROP2			/* in GETSTUFF.ASM */
// #define GetStretchBltMode	   IGetStretchBltMode		/* in GETSTUFF.ASM */
// #define GetPolyFillMode	   IGetPolyFillMode		/* in GETSTUFF.ASM */
// #define GetMapMode		   IGetMapMode			/* in GETSTUFF.ASM */
// #define GetWindowOrg		   IGetWindowOrg		/* in GETSTUFF.ASM */
// #define GetWindowExt		   IGetWindowExt		/* in GETSTUFF.ASM */
// #define GetViewportOrg	   IGetViewportOrg		/* in GETSTUFF.ASM */
// #define GetViewportExt	   IGetViewportExt		/* in GETSTUFF.ASM */
//#define GetCharWidth		   IGetCharWidth		/* in CHARWID.ASM */
#define GetPixel		   IGetPixel			/* in SETPIXEL.ASM */
#define SetPixel		   ISetPixel			/* in SETPIXEL.ASM */
#define GetStockObject		   IGetStockObject		/* in STOCK.ASM */
#define GetBitmapBits		   IGetBitmapBits		/* in GDIINQ1.ASM */
#define GetDeviceCaps		   IGetDeviceCaps		/* in GDIINQ1.ASM */
#define SetBitmapBits		   ISetBitmapBits		/* in GDIINQ1.ASM */
#define GetObject		   IGetObject			/* in GDIINQ2.ASM */
#define GetAspectRatioFilter	   IGetAspectRatioFilter	/* in FASPECT.ASM */
#define SetMapperFlags		   ISetMapperFlags		/* in FASPECT.ASM */
#define GetNearestColor		   IGetNearestColor		/* in XFORMMAN.ASM */
#define OffsetViewportOrg	   IOffsetViewportOrg		/* in XFORMMAN.ASM */
#define OffsetWindowOrg		   IOffsetWindowOrg		/* in XFORMMAN.ASM */
#define SetMapMode		   ISetMapMode			/* in XFORMMAN.ASM */
#define SetWindowExt		   ISetWindowExt		/* in XFORMMAN.ASM */
#define SetViewportExt		   ISetViewportExt		/* in XFORMMAN.ASM */
#define ScaleViewportExt	   IScaleViewportExt		/* in XFORMMAN.ASM */
#define ScaleWindowExt		   IScaleWindowExt		/* in XFORMMAN.ASM */
#define GetRgnBox		   IGetRgnBox			/* in HELPER.ASM */
//#define GetTextExtent 	   IGetTextExtent  	        /* in GETTEXTE.ASM */
#define GetTextCharacterExtra	   IGetTextCharacterExtra	/* in TEXTATTS.ASM */
#define GetTextFace		   IGetTextFace			/* in GETTEXTF.ASM */
#define GetTextMetrics		   IGetTextMetrics		/* in GETTEXTM.ASM */
#define GetEnvironment		   IGetEnvironment		/* in ENVIRON.ASM */
#define SetEnvironment		   ISetEnvironment		/* in ENVIRON.ASM */
#define AddFontResource		   IAddFontResource		/* in ADDFONTR.ASM */
#define RemoveFontResource	   IRemoveFontResource		/* in DELFONT.ASM */
#define CreateScalableFontResource ICreateScalableFontResource	/* in FONTENG2.ASM (new for Win 3.1) */
#define GetGlyphOutline		   IGetGlyphOutline		/* in FONTENG2.ASM (new for Win 3.1) */
#define GetCharABCWidths	   IGetCharABCWidths		/* in FONTENG2.ASM (new for Win 3.1) */
#define GetOutlineTextMetrics	   IGetOutlineTextMetrics	/* in FONTENG2.ASM (new for Win 3.1) */
#define LineTo			   ILineTo			/* in OUTMAN.ASM */
#define MoveTo			   IMoveTo			/* in OUTMAN.ASM */
#define Polyline		   IPolyline			/* in OUTMAN.ASM */
#define LineDDA			   ILineDDA			/* in LINEDDA.ASM */

/*MulDiv has no validation code, so we do not need the I variant. */
/*#define MulDiv       		   IMulDiv			in MULDIV.ASM */

#define Polygon			   IPolygon			/* in POLYGON.ASM */
#define PolyPolygon		   IPolyPolygon			/* in POLYGON.ASM */
#define StretchBlt		   IStretchBlt			/* in PATBL.ASM */
#define BitBlt			   IBitBlt			/* in PATBL.ASM */
#define PatBlt			   IPatBlt			/* in PATBL.ASM */
#define SetBrushOrg		   ISetBrushOrg			/* in GETPOBJ.ASM */
#define UnrealizeObject		   IUnrealizeObject		/* in GETPOBJ.ASM */
#define ExcludeClipRect		   IExcludeClipRect		/* in CLIPMAN.ASM */
#define GetClipBox		   IGetClipBox			/* in CLIPMAN.ASM */
#define IntersectClipRect	   IIntersectClipRect		/* in CLIPMAN.ASM */
#define SelectClipRgn		   ISelectClipRgn		/* in CLIPMAN.ASM */
#define CreateRectRgnIndirect	   ICreateRectRgnIndirect	/* in RG.ASM */
#define EqualRgn		   IEqualRgn			/* in RG.ASM */
#define RectInRegion		   IRectInRegion		/* in RG.ASM */
#define RectVisible		   IRectVisible			/* in RG.ASM */
#define OffsetRgn		   IOffsetRgn			/* in RG.ASM */
#define OffsetClipRgn		   IOffsetClipRgn		/* in RG.ASM */
#define CombineRgn		   ICombineRgn			/* in REGION.ASM */
#define SetRectRgn		   ISetRectRgn			/* in REGION.ASM */
#define FillRgn			   IFillRgn			/* in RGOUT.C */
#define PtInRegion		   IPtInRegion			/* in RGOUT.C */
#define PaintRgn		   IPaintRgn			/* in RGOUT.C */
#define PtVisible		   IPtVisible			/* in RGOUT.C */
#define FrameRgn		   IFrameRgn			/* in RGOUT.C */
#define InvertRgn		   IInvertRgn			/* in RGOUTZ.ASM */
//#define SelectObject		   ISelectObject		/* in OBJSEL.ASM */ hooked by ATM
#define SetTextColor		   ISetTextColor		/* in COLOR.ASM */
#define SetBkColor		   ISetBkColor			/* in COLOR.ASM */
#define SetBkMode		   ISetBkMode			/* in NEWXFORM.ASM */
#define SetTextAlign		   ISetTextAlign		/* in NEWXFORM.ASM */
#define SetROP2			   ISetROP2			/* in NEWXFORM.ASM */
#define SetStretchBltMode	   ISetStretchBltMode		/* in NEWXFORM.ASM */
#define SetPolyFillMode		   ISetPolyFillMode		/* in NEWXFORM.ASM */
#define SetWindowOrg		   ISetWindowOrg		/* in NEWXFORM.ASM */
#define SetViewportOrg		   ISetViewportOrg		/* in NEWXFORM.ASM */
#define SetDIBits		   ISetDIBits			/* in DIBITM.ASM */
#define CreateDIBitmap		   ICreateDIBitmap		/* in DIBITM.ASM */
#define SetDIBitsToDevice	   ISetDIBitsToDevice		/* in DIBITM.ASM */
#define GetDIBits		   IGetDIBits			/* in DIBITM.ASM */
#define StretchDIBits		   IStretchDIBits		/* in DIBSTRCH.ASM */
//#define ExtTextOut		   IExtTextOut		        /* in TEXTOUT.C */
#define TextOut			   ITextOut			/* in TEXTOUT.C */
#define ResetDC			   IResetDC			/* in RESETDC.C */

#endif				  			       
/*
endif  
; */

				   			     
				   			    
				   			   
				   			  
				   
				   
				   
				   
				   
				   

