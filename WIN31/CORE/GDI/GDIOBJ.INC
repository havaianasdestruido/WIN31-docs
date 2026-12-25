;/*     GDIOBJ.INC

;       Objects defined by GDI

; This flag, when set, will protect objects from being deleted by
; DeleteObject.  This bit is set/reset by MakeObjectPrivate.
ObjPrivate      equ     2000H

OBJ_FLAGS       equ     (Stock or ObjPrivate)

;
; NOTE: The order of the following OBJ_* constants is assumed throughout
;	the code.  The device driver OEMRealizeObject entry point expects
;	ID values starting from 1, rather than MIN_OBJ.  To correct for this,
;	use (OBJ_XXX-MIN_OBJ+1).
;
Stock           equ     8000H           ;Stock object flag


MIN_OBJ 	equ	('G' or ('O' * 256))

OBJ_PEN 	equ	MIN_OBJ 	;OBJECT types used for OEM
OBJ_BRUSH       equ     OBJ_PEN+1       ;  realize.  Also stuffed into
OBJ_FONT        equ     OBJ_BRUSH+1     ;  objects to identify their type
OBJ_PALETTE     equ     OBJ_FONT+1

OBJ_BITMAP      equ     OBJ_PALETTE+1   ;Internal object types not passed
OBJ_RGN         equ     OBJ_BITMAP+1    ;  to the OEM for realize but still
OBJ_DC          equ     OBJ_RGN+1       ;  stuffed into objects
OBJ_IC		equ	OBJ_DC+1
OBJ_DISABLED_DC equ	OBJ_IC+1
OBJ_METADC      equ     OBJ_DISABLED_DC+1
OBJ_METAFILE    equ     OBJ_METADC+1

MAX_OBJ         equ     OBJ_METAFILE

OBJ_STOCK_PEN   equ     Stock+OBJ_PEN
OBJ_STOCK_BRUSH equ     Stock+OBJ_BRUSH
OBJ_STOCK_FONT  equ     Stock+OBJ_FONT

;       Note that the stock bitmap isn't part of the defined "STOCK"
;       objects, but there is one bitmap which will be flaged as
;       such so that it cannot be deleted.  This bitmap is the one
;       selected into all memory DCs when they are first created.

OBJ_STOCK_BITMAP equ    Stock+OBJ_BITMAP

include         logerror.inc        ; ERR_* code definitions
;
; DebugErr macro - used for generating debugging messages
;
; Preserves all registers
;
ifndef LAYER_INCLUDE
ifdef DEBUG
externFP    DebugOutput,<C>

DebugErr    macro   flags,msg
        local   a,b
        push    cs
        push    offset a
        push    flags or DBF_GDI
        cCall   DebugOutput
        add     sp,2+4      ; DebugOutput is cdecl!
        jmp     short b
a:
        db      "GDI: "
        db      msg
        db      0
b:
endm

else;   DEBUG

DebugErr    macro   flags,msg
endm

endif;  DEBUG

externFP	LogError
;
; GdiLogError macro - used for generating error diagnostic calls
;
; Preserves all registers
;
GdiLogError    macro flags,errcode,msg
        DebugErr <flags>,<msg>
        push    errcode
	push	0
	push	0
        call    LogError
endm

endif;  LAYER_INCLUDE

        if      0
*/
/* Object definitions used by GDI support routines written in C */

#define RealObjType(x)  ((x) & ~OBJ_FLAGS)

#define ObjPrivate      0x2000

#define OBJ_FLAGS       (Stock | ObjPrivate)

#define Stock	0x8000

#define MIN_OBJ 	('G' | ('O' << 8))

#define OBJ_PEN 	MIN_OBJ
#define OBJ_BRUSH       OBJ_PEN+1
#define OBJ_FONT        OBJ_BRUSH+1
#define OBJ_PALETTE     OBJ_FONT+1
#define OBJ_BITMAP      OBJ_PALETTE+1
#define OBJ_RGN         OBJ_BITMAP+1
#define OBJ_DC          OBJ_RGN+1
#define OBJ_IC		OBJ_DC+1
#define OBJ_DISABLED_DC OBJ_IC+1
#define OBJ_METADC      OBJ_DISABLED_DC+1
#define OBJ_METAFILE    OBJ_METADC+1

#define MAX_OBJ         OBJ_METAFILE

#include "logerror.h"

#ifdef DEBUG

#define DebugErr(flags, sz)       \
    { static char _based(_segname("_CODE")) rgch[] = "GDI: "sz; DebugOutput((flags) | DBF_GDI, rgch); }

#else

#define DebugErr(flags, lpsz)

#endif

#define GdiLogError(flags, err, lpsz)   \
    { DebugErr((flags), lpsz); \
      LogError((err), NULL); }

/*
        endif
;*/

