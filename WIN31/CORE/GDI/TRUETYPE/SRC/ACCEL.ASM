         page    ,132
;---------------------------Module-Header-------------------------------;
; Module Name: ACCEL.ASM
;
; Contains Code moved from C to assembly to speed up the True type
; rasterizer.
;
; Created:  Wed 29-Aug-1990
; Author: Jean-Francois Peyroux [jeanp]
;
;         Copyright (c) Microsoft Corporation 1987, 1989
;
;         All Rights Reserved
;-----------------------------------------------------------------------;

	.xlist
        .286
	.list
        include accel.inc

ifdef   MemL
_near   equ <far>
else
_near   equ <near>
endif

ET      typedef fnt_ElementType
SK      typedef fsg_SplineKey
PB      typedef fnt_ParameterBlock
GG      typedef fnt_GlobalGraphicStateType
LG      typedef fnt_LocalGraphicState
SR      typedef fnt_ScaleRecord
DIR_E   typedef sfnt_DirectoryEntry

ifdef   WINDOWS
  SEG_TEXT_NAME equ _TEXT_T2
  SEG_DATA_NAME equ _DATA_T2
  CLASS_DATA    equ WORD PUBLIC 'FAR_DATA'
else
  SEG_TEXT_NAME equ _TEXT
  SEG_DATA_NAME equ _DATA
  CLASS_DATA    equ WORD PUBLIC 'DATA'
endif

SEG_DATA_NAME SEGMENT CLASS_DATA

ifdef       IN_ASM

Count1      DW      ?           ; FastScaleChar 1st counter

ifndef      DEBUG

aCodeIF     DB     IF_CODE, ELSE_CODE, EIF_CODE, NPUSHB_CODE, NPUSHW_CODE
ajCodeIF    DW     if_npushw, if_npushb, if_eif, if_else, if_if

afPushB     DW     @fnt_PUSHB1, @fnt_PUSHB2, @fnt_PUSHB3, @fnt_PUSHB4, @fnt_PUSHB5, @fnt_PUSHB6, @fnt_PUSHB7, @fnt_PUSHB8
afPushW     DW     @fnt_PUSHW1, @fnt_PUSHW2, @fnt_PUSHW3, @fnt_PUSHW4, @fnt_PUSHW5, @fnt_PUSHW6, @fnt_PUSHW7, @fnt_PUSHW8

endif

TagTableLo  DW     6568h, 6868h, 6f6ch, 616dh, 7663h, 7270h, 6c67h, 6d68h, 6d63h, 7066h, 6f70h, 6468h, 544ch, 616eh, 534fh, 4456h
TagTableHi  DW     6461h, 6165h, 6163h, 7078h, 2074h, 7065h, 6679h, 7874h, 7061h, 6d67h, 7473h, 786dh, 4853h, 656dh, 322fh, 584dh

extrn       _function:word
extrn       _LocalGS:fnt_LocalGraphicState
extrn       _sfnt_Format2Proc:word

endif

SEG_DATA_NAME ENDS

ifdef       IN_ASM

SEG_TEXT_NAME    segment word public 'CODE'

extrn       @ShortFracMul        :_near
extrn       @MulDivShorts        :_near
extrn       @SfntReadFragment    :_near
extrn       @ReleaseSFNT         :_near
extrn       @sfnt_GetTablePtr    :_near

            assume cs:SEG_TEXT_NAME
            assume ds:SEG_DATA_NAME
            assume es:nothing

;---------------------------Public-Routine------------------------------;
; @sfnt_UnfoldCurve                                                     ;
;									;
; Push bytes or word into the interpreter stack                         ;
;									;
; Entry:								;
;       BX      *key                                                    ;
;       AX      *charData                                               ;
;       DX      Length                                                  ;
;               *elementCount                                           ;
;									;
; Returns:								;
;       None                                                            ;
; Registers destroyed:							;
;       C convention                                                    ;
; History:								;
;  Wed 29-Aug-1990 -by-  Jean-Francois Peyroux [jeanp]                  ;
; Wrote it.								;
;-----------------------------------------------------------------------;

;---------------------------Pseudo code --------------------------------;
;static int      sfnt_UnfoldCurve (fsg_SplineKey*key,
;sfnt_PackedSplineFormat*charData,
;unsigned length,
;unsigned *elementCount)
;{
;  register int z;
;  register uint8 flag, *byteP, *byteP2;
;  register int8  FAR *p;
;  register F26Dot6 *cpPtr;
;  fnt_ElementType * elementPtr;
;  int numPoints;
;
;  elementPtr  = & (key->elementInfoRec.interpreterElements[GLYPHELEMENT]);
;
;  if (*elementCount == GLYPHELEMENT)
;  {
;    key->totalContours = 0;
;    fsg_SetUpElement (key, GLYPHELEMENT);
;  }
;  else
;  {
;/*                                       # of points in previous component */
;    fsg_IncrementElement (key, GLYPHELEMENT, key->numberOfRealPointsInComponent, elementPtr->nc);
;  }
;  key->totalComponents = *elementCount;
;
; (*elementCount)++;
;
;  key->glyphLength = length;
;  if (length <= 0)
;  {
;    elementPtr->nc = 1;
;    key->totalContours += 1;
;
;    elementPtr->sp[0] = 0;
;    elementPtr->ep[0] = 0;
;
;    elementPtr->onCurve[0] = ON_CURVE;
;    elementPtr->oox[0] = 0;
;    elementPtr->ooy[0] = 0;
;    return NO_ERR; /***************** exit here ! *****************/
;  }
;
;  elementPtr->nc = charData->numberContours;
;  z = (int) elementPtr->nc;
;  key->totalContours += z;
;  if (z < 0 || z > (int)key->maxProfile.maxContours)
;    return CONTOUR_DATA_ERR;
;
;  {   /* <4> */
;    register int16*sp = elementPtr->sp;
;    register int16*ep = elementPtr->ep;
;    int16 FAR * charDataEP = charData->endPoints;
;    register LoopCount i;
;    *sp++ = 0;
;    *ep = SWAPWINC (charDataEP);
;    for (i = z - 2; i >= 0; --i)
;    {
;      *sp++ = *ep++ + 1;
;      *ep = SWAPWINC (charDataEP);
;    }
;    numPoints = *ep + 1;
;  }
;
;/* Do flags */
;  p = charData->flags;
;  byteP = elementPtr->onCurve;
;  byteP2 = byteP + numPoints;         /* only need to set this guy once */
;  while (byteP < byteP2)
;  {
;    *byteP++ = flag = GetUnsignedByte (p);
;    if (flag & REPEAT_FLAGS)
;    {
;      register LoopCount count = GetUnsignedByte (p);
;      while (count--)
;      {
;        *byteP++ = flag;
;      }
;    }
;  }
;
;/* Do X first */
;  z = 0;
;  byteP = elementPtr->onCurve;
;  cpPtr = elementPtr->oox;
;  while (byteP < byteP2)
;  {
;    if ((flag = *byteP++) & XSHORT)
;    {
;      if (flag & SHORT_X_IS_POS)
;        z += GetUnsignedByte (p);
;      else
;        z -= GetUnsignedByte (p);
;    }
;    else if (! (flag & NEXT_X_IS_ZERO))
;    { /* This means we have a int32 (2 byte) vector */
;#ifdef BYTEREAD
;      z += (int) (*p++) << 8;
;      z += (uint8) * p++;
;#else
;      z += * ((int16 FAR *)p);
;      p += sizeof (int16);
;#endif
;    }
;    *cpPtr++ = (F26Dot6) z;
;  }
;
;/* Now Do Y */
;  z = 0;
;  byteP = elementPtr->onCurve;
;  cpPtr = elementPtr->ooy;
;  while (byteP < byteP2)
;  {
;    if ((flag = *byteP) & YSHORT)
;    {
;      if (flag & SHORT_Y_IS_POS)
;        z += GetUnsignedByte (p);
;      else
;        z -= GetUnsignedByte (p);
;    }
;    else if (! (flag & NEXT_Y_IS_ZERO))
;    { /* This means we have a int32 (2 byte) vector */
;#ifdef BYTEREAD
;      z += (int) (*p++) << 8;
;      z += (uint8) * p++;
;#else
;      z += * ((int16 FAR *)p);
;      p += sizeof (int16);
;#endif
;    }
;    *cpPtr++ = z;
;
;    *byteP++ = flag & (uint8)ON_CURVE; /* Filter out unwanted stuff */
;  }
;
;  key->numberOfRealPointsInComponent = numPoints;
;  if (numPoints > (int) key->maxProfile.maxPoints)
;    return POINTS_DATA_ERR;
;
;  if (! (key->compFlags & NON_OVERLAPPING))
;    elementPtr->onCurve[0] |= OVERLAP;
;
;  return NO_ERR;
;}
;-----------------------------------------------------------------------;

NUMPOINT equ    Count1

PackedSpline STRUC

        numberContours  DW      ?
        endPoints       DD      ?    ;** vector: indexes into x[], y[] *
        flags           DD      ?    ;** vector *

PackedSpline ENDS

extrn   @fsg_SetUpElement        :_near
extrn   @fsg_IncrementElement    :_near

        public @sfnt_UnfoldCurve
        align   2

@sfnt_UnfoldCurve proc _near

        push    bp
        mov     bp, sp
        push    si
        push    di

;       BX      key
;       SI      charData
;       DI      elementPtr
;       DX      Length

        mov     di, bx              ;elementPtr = &(key->elementInfoRec.interpreterElements[GLYPHELEMENT]);
        add     di, SK.elementInfoRec + fsg_ElementInfo.interpreterElements + (size ET) * GLYPHELEMENT

        push    dx                  ;Length
        push    bx                  ;lost throught C calling convention

        mov     si, word ptr [bp+4]
        mov     cx, word ptr [si]   ;CX = *elementCount
        mov     [bx].SK.totalComponents, cx ;key->totalComponents = *elementCount
        inc     word ptr [si]       ;(*elementCount)++

        mov     si, ax              ;SI = charData

        mov     ax, GLYPHELEMENT
        cmp     cx, ax              ;if (*elementCount == GLYPHELEMENT)
        jne     short suc_inc_element

        mov     [bx].SK.totalContours, 0
        call    @fsg_SetUpElement
        jmp     short suc_restore_key

        even
suc_inc_element:
        mov     dx, [bx].SK.numberOfRealPointsInComponent
        push    [di].ET.nc
        call    @fsg_IncrementElement

suc_restore_key:
        pop     bx
        pop     dx

;  key->glyphLength = length;
;  if (length <= 0)
;  {
;    elementPtr->nc = 1;
;    key->totalContours += 1;
;
;    elementPtr->sp[0] = 0;
;    elementPtr->ep[0] = 0;
;
;    elementPtr->onCurve[0] = ON_CURVE;
;    elementPtr->oox[0] = 0;
;    elementPtr->ooy[0] = 0;
;    return NO_ERR; /***************** exit here ! *****************/
;  }

        mov     [bx].SK.glyphLength, dx
        test    dx, dx
        jg      short suc_get_contour

        mov     [di].ET.nc, 1       ;elementPtr->nc = 1
        inc     [bx].SK.totalContours  ;key->totalContours += 1

        xor     ax, ax
        mov     bx, [di].ET.sp_
        mov     word ptr [bx], ax   ;elementPtr->sp[0] = 0
        mov     bx, [di].ET.ep_
        mov     word ptr [bx], ax   ;elementPtr->ep[0] = 0
        mov     bx, [di].ET.onCurve
        mov     word ptr [bx], ON_CURVE ;elementPtr->onCurve[0] = ON_CURVE
        mov     bx, [di].ET.oox
        mov     word ptr [bx], ax   ;elementPtr->oox[0] = 0
        mov     bx, [di].ET.ooy
        mov     word ptr [bx], ax   ;elementPtr->ooy[0] = 0

        jmp     suc_exit

;  elementPtr->nc = charData->numberContours;
;  z = (int) elementPtr->nc;
;  key->totalContours += z;

        even
suc_get_contour:
        mov     cx, [si].PackedSpline.numberContours
        mov     [di].ET.nc, cx
        add     [bx].SK.totalContours, cx


;       Save ds and key

        push    bx
        push    ds

;  {   /* <4> */
;    register int16*sp = elementPtr->sp;
;    register int16*ep = elementPtr->ep;
;    int16 FAR * charDataEP = charData->endPoints;
;    register LoopCount i;
;    *sp++ = 0;
;    *ep = SWAPWINC (charDataEP);
;    for (i = z - 2; i >= 0; --i)
;    {
;      *sp++ = *ep++ + 1;
;      *ep = SWAPWINC (charDataEP);
;    }
;    numPoints = *ep + 1;
;  }

;       SI      charDataEP
;       DI      ep
;       BX      sp
;       CX      nc

        push    di                  ;push elementPtr
        mov     bx, [di].ET.sp_
        mov     di, [di].ET.ep_
        push    si                  ;push charData
        push    word ptr [si].PackedSpline.endPoints+2
        mov     si,word ptr [si].PackedSpline.endPoints

        mov     word ptr [bx], 0    ;*sp++ = 0;
        add     bx, 2

        push    ds                  ;Setup es=_DATA_T2
        pop     es                  ;Setup ds=raw data
        pop     ds

        lodsw                       ;*ep = SWAPWINC (charDataEP);
        xchg    ah, al
        stosw

        sub     cx, 2               ;for (i = z - 2; i >= 0; --i)
        js      short suc_do_flags

        ;even
suc_next_sp:
        inc     ax                  ;*sp++ = *ep++ + 1;
        mov     es:[bx], ax
        add     bx, 2

        lodsw                       ;*ep = SWAPWINC (charDataEP);
        xchg    ah, al
        stosw
        dec     cx
        jns     short suc_next_sp

suc_do_flags:
        inc     ax                  ;ax = numPoints
        mov     es:NUMPOINT, ax

;/* Do flags */
;  p = charData->flags;
;  byteP = elementPtr->onCurve;
;  byteP2 = byteP + numPoints;         /* only need to set this guy once */
;  while (byteP < byteP2)
;  {
;    *byteP++ = flag = GetUnsignedByte (p);
;    if (flag & REPEAT_FLAGS)
;    {
;      register LoopCount count = GetUnsignedByte (p);
;      while (count--)
;        *byteP++ = flag;
;    }
;  }

;       SI      p
;       DI      byteP
;       BP      byteP2
;       AL      flag
;       CX      count

        xor     ch, ch              ;hiword of count is always 0
        pop     bx                  ;charData
        mov     si, word ptr es:[bx].PackedSpline.flags ;p
        pop     bx                  ;ElementPtr
        push    bx
        mov     di, es:[bx].ET.onCurve ;byteP
        mov     bp, di
        add     bp, ax              ;byteP2


        even
suc_next_flags:
        lodsb                       ;*byteP++ = GetUnsignedByte (p)
        stosb
        test    al, REPEAT_FLAGS    ;if (flag & REPEAT_FLAGS)
        jnz     short suc_flag_loop
        cmp     di, bp
        jb      short suc_next_flags
        jmp     short suc_do_x

        even
suc_flag_loop:
        mov     cl, byte ptr [si]   ;count = GetUnsignedByte (p);
        inc     si                  ;while (count--)
        rep     stosb               ;  *byteP++ = flag;
        cmp     di, bp              ;
        jb      short suc_next_flags


;  z = 0;
;  byteP = elementPtr->onCurve;
;  cpPtr = elementPtr->oox;
;  while (byteP < byteP2)
;  {
;    if ((flag = *byteP++) & XSHORT)
;    {
;      if (flag & SHORT_X_IS_POS)
;        z += GetUnsignedByte (p);
;      else
;        z -= GetUnsignedByte (p);
;    }
;    else
;      if (! (flag & NEXT_X_IS_ZERO))
;      { /* This means we have a int32 (2 byte) vector */
;        z += SWAPW (* ((int16 FAR *)p));
;        p += sizeof (int16);
;      }
;    *cpPtr++ = (F26Dot6) z;
;  }

;       AX      z
;       DL      flag
;       SI      p
;       DI      cpPtr
;       BX      byteP
;       BP      byteP2

suc_do_x:
        xor     ax, ax              ;z = 0
        pop     bx                  ;ElementPtr
        push    bx                  ;resave it for later
        mov     di, es:[bx].ET.oox  ;elementPtr->oox
        mov     bx, es:[bx].ET.onCurve ;elementPtr->onCurve
        jmp     short suc_more_x

        even
suc_x_next:
        mov     dx, ax
        mov     cl, es:[bx]
        inc     bx                  ;flag = *byteP++
        test    cl, XSHORT
        jz      short suc_x_not_xshort

        lodsb                       ;GetUnsigned
        xor     ah, ah
        test    cl, SHORT_X_IS_POS
        jnz     short suc_x_pos
        neg     ax

suc_x_pos:
        add     ax, dx
        stosw
        cmp     bx, bp              ;while (byteP < byteP2)
        jb      short suc_x_next
        jmp     short suc_do_y

        even
suc_x_not_xshort:
        test    cl, NEXT_X_IS_ZERO
        jnz     short suc_x_is_zero
        lodsw
        xchg    al,ah
        add     ax, dx
        stosw
        cmp     bx, bp
        jb      short suc_x_next
        jmp     short suc_do_y

        even
suc_x_is_zero:
        mov     ax, dx
        stosw

suc_more_x:
        cmp     bx, bp
        jb      short suc_x_next


;
;       Same deal in the y as with the x direction
;

suc_do_y:
        xor     ax, ax              ;z = 0
        pop     bx                  ;ElementPtr
        mov     di, es:[bx].ET.ooy  ;elementPtr->ooy
        mov     bx, es:[bx].ET.onCurve ;elementPtr->onCurve
        push    bx
        jmp     short suc_more_y

        even
suc_y_next:
        mov     dx, ax
        mov     cl, es:[bx]
        and     byte ptr es:[bx], ON_CURVE ;filter out unwanted stuff
        inc     bx                  ;flag = *byteP++
        test    cl, YSHORT
        jz      short suc_y_not_yshort

        lodsb                       ;GetUnsigned
        xor     ah, ah
        test    cl, SHORT_Y_IS_POS
        jnz     short suc_y_pos
        neg     ax

        even
suc_y_pos:
        add     ax, dx
        stosw
        cmp     bx, bp              ;while (byteP < byteP2)
        jb      short suc_y_next
        jmp     short suc_last_stuff

        even
suc_y_not_yshort:
        test    cl, NEXT_Y_IS_ZERO
        jnz     short suc_y_is_zero
        lodsw
        xchg    al,ah
        add     ax, dx
        stosw
        cmp     bx, bp
        jb      short suc_y_next
        jmp     short suc_last_stuff

        even
suc_y_is_zero:
        mov     ax, dx
        stosw

suc_more_y:
        cmp     bx, bp
        jb      short suc_y_next

;  key->numberOfRealPointsInComponent = numPoints;
;
;  if (! (key->compFlags & NON_OVERLAPPING))
;    elementPtr->onCurve[0] |= OVERLAP;
;

;       SI      key
;       BX      elementPtr->onCurve

suc_last_stuff:
        pop     bx
        pop     ds
        pop     si

        mov     ax, NUMPOINT
        mov     [si].SK.numberOfRealPointsInComponent, ax
        mov     ax, [si].SK.compFlags
        test    ax, NON_OVERLAPPING
        jnz     short suc_exit

        or      byte ptr [bx], OVERLAP

suc_exit:
        xor     ax, ax              ;No error
        pop     di
        pop     si
        pop     bp
        ret     2

@sfnt_UnfoldCurve endp

;---------------------------Public-Routine------------------------------;
; sfnt_Classify (register fsg_SplineKey *key,                           ;
;									;
; Set up the array of table offsets.                                    ;
;									;
; Entry:								;
;       BX      key                                                     ;
;       stack   dir                                                     ;
;									;
;									;
; Returns:								;
;       None                                                            ;
; Registers destroyed:							;
;       C convention                                                    ;
; History:								;
;  Wed 06-Feb-1991 -by-  Jean-Francois Peyroux [jeanp]                  ;
; Wrote it.								;
;-----------------------------------------------------------------------;

;---------------------------Pseudo code --------------------------------;
;-----------------------------------------------------------------------;

        public @sfnt_Classify
        align   2

@sfnt_Classify proc _near

        push    bp
        mov     bp, sp
        push    di
        push    si

        les     si, dword ptr [bp+4] ;ES:SI  == dir
        mov     ax, word ptr es:[si].DIR_E.tag; Loword of the tag.
        mov     dx, word ptr es:[si].DIR_E.tag+2; Hiword of the tag.

; Set up the scasw for the low word comparaison

        mov     cx, ds
        mov     es, cx
        mov     di, offset TagTableLo
        mov     cx, (offset TagTableHi - offset TagTableLo) / 2

        repnz   scasw               ;do it
        jnz     scy_exit            ;not found, skip

; Set up the di for for the high word comparaison

        sub     di, (offset TagTableLo) + 2 ;di-TagTableLow == offset in the arrays
        cmp     TagTableHi [di], dx
        jnz     scy_exit            ;not found, skip

; Compute the address of key->offsetTableMap[tag]

        mov     cx, di
        shl     di, 1
        add     di, cx
        add     bx, di

        .errnz  (size fsg_OffsetLength) - 6

        mov     es, word ptr [bp+6] ;ES:SI  == dir
        mov     ax, word ptr es:[si+2].DIR_E.length_dir
        xchg    ah, al
        mov     [bx].SK.offsetTableMap.fsg_OffsetLength.Length__, ax ; key->offsetTableMap[tag].length
        mov     ax, word ptr es:[si+2].DIR_E.offset_dir
        xchg    ah, al
        mov     dx, word ptr es:[si].DIR_E.offset_dir
        xchg    dh, dl
        mov     word ptr [bx].SK.offsetTableMap.fsg_OffsetLength.Offset__, ax ; key->offsetTableMap[tag].offset
        mov     word ptr [bx+2].SK.offsetTableMap.fsg_OffsetLength.Offset__, dx ; key->offsetTableMap[tag].offset

scy_exit:
        pop     si
        pop     di
        pop     bp
        ret     4

@sfnt_Classify endp

;---------------------------Public-Routine------------------------------;
; sfnt_ComputeIndex0 (uint8 FAR * mapping, register uint16 charCode)    ;
;									;
; Get a glyph indice from the character code                            ;
;									;
; Entry:								;
;       AX      charCode                                                ;
;       stack   mapping                                                 ;
;									;
; Returns:								;
;       None                                                            ;
; Registers destroyed:							;
;       C convention                                                    ;
; History:								;
;  Wed 20-Feb-1991 -by-  Jean-Francois Peyroux [jeanp]                  ;
; Wrote it.								;
;-----------------------------------------------------------------------;

;---------------------------Pseudo code --------------------------------;
;static uint16 sfnt_ComputeIndex0 (uint8 FAR * mapping, register uint16 charCode)
;{
;  return (charCode < 256 ? mapping[charCode] : 0);
;}
;-----------------------------------------------------------------------;

        public @sfnt_ComputeIndex0
        align   2

@sfnt_ComputeIndex0 proc _near

        pop     dx
        pop     bx
        pop     es

        mov     cx, ax
        xor     ax, ax
        cmp     cx, 256
        jae     sc0_exit

        add     bx, cx
        mov     al,byte ptr es:[bx]

sc0_exit:
        jmp     dx

@sfnt_ComputeIndex0 endp

;---------------------------Public-Routine------------------------------;
; sfnt_ComputeIndex4 (uint8 FAR * mapping, register uint16 charCode)    ;
;									;
; Get a glyph indice from the character code                            ;
;									;
; Entry:								;
;       AX      charCode                                                ;
;       stack   mapping                                                 ;
;									;
; Returns:								;
;       None                                                            ;
; Registers destroyed:							;
;       C convention                                                    ;
; History:								;
;  Wed 20-Feb-1991 -by-  Jean-Francois Peyroux [jeanp]                  ;
; Wrote it.								;
;-----------------------------------------------------------------------;

;---------------------------Pseudo code --------------------------------;
;-----------------------------------------------------------------------;

        public @sfnt_ComputeIndex4
        align   2

@sfnt_ComputeIndex4 proc _near

        push    bp
        mov     bp, sp
        push    si
        push    ds

;   Setup the regs

        mov     dx, ax
        lds     si, dword ptr [bp+4]
        mov     cx, [si].sfnt_mappingTable4.segCountX2
        xchg    ch, cl
        add     si, sfnt_mappingTable4.endCount

;       DS:SI   Table->endCount
;       CX      segcountX2
;       DX      CharCode

sc4_find_seg:                       ;while (CharCode > Table->endCount [i])
        lodsw
        xchg    ah, al
        cmp     dx, ax
        jbe     short sc4_get_seg
        lodsw
        xchg    ah, al
        cmp     dx, ax
        jbe     short sc4_get_seg
        lodsw
        xchg    ah, al
        cmp     dx, ax
        jbe     short sc4_get_seg
        lodsw
        xchg    ah, al
        cmp     dx, ax
        ja      short sc4_find_seg

sc4_get_seg:
        add     si, cx              ;DS:SI Table->StartCount[n]
        mov     bx, word ptr [si]   ;bx = Table->StartCount[n]
        xchg    bh, bl
        cmp     dx, bx              ;exit if Charcode < Table->StartCount[n]
        jb      short sc4_exit_missing

        add     si, cx
        mov     ax, word ptr [si]   ;idDelta
        xchg    ah, al
        add     si, cx
        mov     cx, word ptr [si]   ;idRangeOffset

;       DS:SI   Table->idRangeOffset[i]
;       AX      idDelta
;       BX      startCode
;       CX      idRangeOffset   (swaped)
;       DX      CharCode


        or      cx, cx              ;if (idRangeOffset)
        jz      short sc_idDelta    ;  goto use_idDelta

;   Bad case glyph indice = charCode + idDelta

        xchg    ch, cl
        sub     dx, bx              ;dx = charCode - startCode
        shl     dx, 1
        add     dx, cx              ;idRangeOffset [i] / 2 + (c - startCode)
        add     si, dx              ;
        mov     dx, word ptr [si]   ;* Table->glyphArray[i]
        xchg    dh, dl
        or      dx, dx
        jz      sc4_exit_missing
        add     ax, dx
        jmp     short sc4_exit

sc4_exit_missing:
        xor     ax, ax
        jmp     short sc4_exit

;   Easy case glyph indice = charCode + idDelta

sc_idDelta:
        add     ax, dx

sc4_exit:
        pop     ds
        pop     si
        pop     bp
        ret     4

@sfnt_ComputeIndex4 endp

;---------------------------Public-Routine------------------------------;
; sfnt_ComputeIndex6 (uint8 FAR * mapping, register uint16 charCode)    ;
;									;
; Get a glyph indice from the character code                            ;
;									;
; Entry:								;
;       AX      charCode                                                ;
;       stack   mapping                                                 ;
;									;
; Returns:								;
;       None                                                            ;
; Registers destroyed:							;
;       C convention                                                    ;
; History:								;
;  Wed 20-Feb-1991 -by-  Jean-Francois Peyroux [jeanp]                  ;
; Wrote it.								;
;-----------------------------------------------------------------------;

;---------------------------Pseudo code --------------------------------;
;static uint16 sfnt_ComputeIndex6 (uint8 FAR * mapping, uint16 charCode)
;{
;  register sfnt_mappingTable6 FAR *Table6 = (sfnt_mappingTable6 FAR *) mapping;
;
;/* mapping */
;  charCode  -= SWAPW (Table6->firstCode);
;  return (charCode < (uint16) SWAPW (Table6->entryCount) ? (uint16) SWAPW (Table6->glyphIdArray [charCode]) : 0);
;}
;-----------------------------------------------------------------------;

        public @sfnt_ComputeIndex6
        align   2

@sfnt_ComputeIndex6 proc _near

        push    bp
        mov     bp, sp

        mov     cx, ax
        xor     ax, ax

        les     bx, dword ptr [bp+4]
        mov     dx, es:[bx].sfnt_mappingTable6.firstCode
        xchg    dh, dl
        sub     cx, dx
        mov     dx, es:[bx].sfnt_mappingTable6.entryCount
        xchg    dh, dl
        cmp     cx, dx
        jae     sc6_exit

        shl     cx, 1
        add     bx, cx
        mov     ax, word ptr es:[bx].sfnt_mappingTable6.glyphIdArray

sc6_exit:
        pop     bp
        ret     4

@sfnt_ComputeIndex6 endp

;---------------------------Public-Routine------------------------------;
; sfnt_ComputeMapping (uint8 FAR * mapping, register uint16 charCode)    ;
;									;
; Get a glyph indice from the character code                            ;
;									;
; Entry:								;
;       AX      charCode                                                ;
;       stack   mapping                                                 ;
;									;
; Returns:								;
;       None                                                            ;
; Registers destroyed:							;
;       C convention                                                    ;
; History:								;
;  Wed 20-Feb-1991 -by-  Jean-Francois Peyroux [jeanp]                  ;
; Wrote it.								;
;-----------------------------------------------------------------------;

;---------------------------Pseudo code --------------------------------;
;int     sfnt_ComputeMapping (register fsg_SplineKey *key, uint16 platformID, uint16 specificID)
;{
;  sfnt_char2IndexDirectoryPtr table = (sfnt_char2IndexDirectoryPtr)sfnt_GetTablePtr (key, sfnt_charToIndexMap, true);
;  uint8 FAR * mapping = (uint8 FAR *)table;
;  uint16 format;
;  boolean found = false;
;  int   Ret = NO_ERR;
;
;  platformID = (uint16) SWAPW (platformID);
;  specificID = (uint16) SWAPW (specificID);
;
;/* mapping */
;  {
;    register sfnt_platformEntryPtr plat = (sfnt_platformEntryPtr) table->platform;    /* <4> */
;    for (; plat < &table->platform [SWAPW (table->numTables)]; ++plat)
;    {
;      if (plat->platformID == platformID && plat->specificID == specificID)
;      {
;        found = true;
;        key->mappOffset = (unsigned) SWAPL (plat->offset);  /* skip header */
;        break;
;      }
;    }
;  }
;
;  if (!found)
;  {
;    Ret = OUT_OF_RANGE_SUBTABLE;
;    format = (uint16) -1;
;  }
;  else
;  {
;    format = * (uint16 FAR *)(mapping + key->mappOffset);     /* back up for header */
;    format = SWAPW (format);
;    key->mappOffset += sizeof (sfnt_mappingTable);
;  }
;
; {
;   static uint16 (*Format2Proc []) ....a344
;
;   key->mappingF = format <= 6 ? Format2Proc [format]: sfnt_ComputeUnkownIndex;
; }
; RELEASESFNTFRAG(key, table);
; return Ret;
;}
;-----------------------------------------------------------------------;

        public @sfnt_ComputeMapping
        align   2

@sfnt_ComputeMapping proc _near

        push    si
        push    di

        xchg    ah, al              ;platformID = (uint16) SWAPW (platformID)
        xchg    dh, dl              ;specificID = (uint16) SWAPW (specificID)

        mov     si, ax
        mov     di, dx

        push    bx                  ;save bx
        mov     ax, sfnt_charToIndexMap
        mov     dx, 1
        call    @sfnt_GetTablePtr
        push    ds
        mov     ds, dx
        mov     bx, ax

        mov     ax, si              ;ax    = platformID
        mov     si, bx              ;si = plat
        add     si, sfnt_char2IndexDirectory.platform
        mov     cx, [bx].sfnt_char2IndexDirectory.numTables
        xchg    ch, cl
        shl     cx, 3
        add     cx, si              ;table->platform [table->numTable]
        mov     dx, bx
        jmp     short scm_test_exit

        .errnz  (size sfnt_platformEntry) - 8

;       ES:SI   plat
;       CX      table->platform [table->numTable]
;       AX      platformID
;       DI      specificID
;       ES:DX,BX mapping and table

;    for (; plat < &table->platform [SWAPW (table->numTables)]; ++plat)
;    {
;      if (plat->platformID == platformID && plat->specificID == specificID)
;      {
;        found = true;
;        key->mappOffset = SWAPL (plat->offset);  /* skip header */
;        break;
;      }

scm_testIDs:
        cmp     [si].sfnt_platformEntry.platformID, ax
        jnz     scm_test_exit_add
        cmp     [si].sfnt_platformEntry.specificID, di
        jz      short scm_found

scm_test_exit_add:
        add     si, size sfnt_platformEntry
scm_test_exit:
        cmp     si, cx
        jb      short scm_testIDs

;  if (!found)
;  {
;    Ret = OUT_OF_RANGE_SUBTABLE;
;    format = (uint16) -1;
;  }

        mov     di, OUT_OF_RANGE_SUBTABLE       ;Ret
        mov     bx, -1                          ;format
        jmp     short scm_get_proc

;  {
;    format = * (uint16 FAR *)(mapping + key->mappOffset);     /* back up for header */
;    format = SWAPW (format);
;    key->mappOffset += sizeof (sfnt_mappingTable);
;  }
scm_found:
        xor     di, di              ;Ret
        mov     cx, word ptr [si+2].sfnt_platformEntry.offset_pfe  ;assume < 64 Kb
        xchg    ch, cl              ;SWAPL (plat->offset)
        add     bx, cx                          ;
        mov     bx, word ptr [bx]   ;format
        xchg    bh, bl
        add     cx, size sfnt_mappingTable      ;key->mappOffset += sizeof (sfnt_mappingTable)

;       DS:DX   table
;       BX      format
;       CX      mappOffset
;       DI      Ret

;   key->mappingF = format <= 6 ? sfnt_Format2Proc [format]: sfnt_ComputeUnkownIndex;

scm_get_proc:
        mov     ax, ds
        pop     ds
        pop     si                          ;ds:si key
        mov     [si].SK.mappOffset, cx      ;set key->mappOffset
        cmp     bx, 6                       ;if (format <= 6)
        ja      short scm_exit
        shl     bx, 1                       ;  _sfnt_Format2Proc [format]
        mov     bx, _sfnt_Format2Proc [bx]  ;
        mov     [si].SK.mappingF, bx ;

scm_exit:
        push    ax                          ;ax:dx table
        push    dx
        call    @ReleaseSFNT

        mov     ax, di
        pop     di
        pop     si
        ret

@sfnt_ComputeMapping endp

;---------------------------Public-Routine------------------------------;
; void sfnt_ReadSFNTMetrics (fsg_SplineKey*key, register uint16 glyphIndex) ;
;									;
; Get a glyph indice from the character code                            ;
;									;
; Entry:								;
;       BX      key                                                     ;
;       AX      glyphIndex                                              ;
;									;
; Returns:								;
;       None                                                            ;
; Registers destroyed:							;
;       C convention                                                    ;
; History:								;
;  Wed 20-Feb-1991 -by-  Jean-Francois Peyroux [jeanp]                  ;
; Wrote it.								;
;-----------------------------------------------------------------------;

;---------------------------Pseudo code --------------------------------;
;void sfnt_ReadSFNTMetrics (fsg_SplineKey*key, register uint16 glyphIndex)
;{
;  register sfnt_HorizontalMetricsPtr  horizMetricPtr;
;  register uint16                     numberOf_LongHorMetrics = key->numberOf_LongHorMetrics;
;
;  horizMetricPtr  = (sfnt_HorizontalMetricsPtr)sfnt_GetTablePtr (key, sfnt_horizontalMetrics, true);
;
;  if (glyphIndex < numberOf_LongHorMetrics)
;  {
;    key->nonScaledAW    = SWAPW (horizMetricPtr[glyphIndex].advanceWidth);
;    key->nonScaledLSB   = SWAPW (horizMetricPtr[glyphIndex].leftSideBearing);
;  }
;  else
;  {
;    int16 FAR * lsb = (int16 FAR *) & horizMetricPtr[numberOf_LongHorMetrics]; /* first entry after[AW,LSB] array */
;
;    key->nonScaledAW    = SWAPW (horizMetricPtr[numberOf_LongHorMetrics-1].advanceWidth);
;    key->nonScaledLSB   = SWAPW (lsb[glyphIndex - numberOf_LongHorMetrics]);
;  }
;  RELEASESFNTFRAG(key, horizMetricPtr);
;}
;-----------------------------------------------------------------------;

        public @sfnt_ReadSFNTMetrics
        align   2

@sfnt_ReadSFNTMetrics proc _near

        push    si
        push    di

        mov     si, bx              ;SI == key
        mov     di, ax              ;DI == glyphIndex

;  DS:BX  = sfnt_GetTablePtr (key, sfnt_horizontalMetrics, true);

        mov     ax, sfnt_horizontalMetrics
        mov     dx, 1
        call    @sfnt_GetTablePtr

        mov     cx, [si].SK.numberOf_LongHorMetrics ;CX = numberOf_LongHorMetrics
        push    ds                  ;DS:BX horizontalMetrics
        mov     ds, dx
        mov     bx, ax

;  if (glyphIndex < numberOf_LongHorMetrics)

        cmp     di, cx
        jae     srm_beyond_last

;  {
;    key->nonScaledAW    = SWAPW (horizMetricPtr[glyphIndex].advanceWidth);
;    key->nonScaledLSB   = SWAPW (horizMetricPtr[glyphIndex].leftSideBearing);
;  }

        shl     di, 2
        mov     ax, [bx+di].sfnt_HorizontalMetric.advanceWidth_srm    ;get dx on the LSB on the exit
        jmp     short srm_exit

        .errnz  size sfnt_HorizontalMetric - 4

;  {
;    int16 FAR * lsb = (int16 FAR *) & horizMetricPtr[numberOf_LongHorMetrics]; /* first entry after[AW,LSB] array */
;
;    key->nonScaledAW    = SWAPW (horizMetricPtr[numberOf_LongHorMetrics-1].advanceWidth);
;    key->nonScaledLSB   = SWAPW (lsb[glyphIndex - numberOf_LongHorMetrics]);
;  }

srm_beyond_last:
        sub     di, cx
        dec     cx
        shl     di, 2
        shl     cx, 2
        xchg    di, cx
        mov     ax, [bx+di].sfnt_HorizontalMetric.advanceWidth_srm
        xchg    di, cx
        sub     di, cx

        .errnz  size sfnt_HorizontalMetric - 4

srm_exit:
        mov     dx, [bx+di].sfnt_HorizontalMetric.leftSideBearing_srm
        mov     di, ds               ;di:bx == horizontalMetrics
        pop     ds
        xchg    ah, al
        xchg    dh, dl
        mov     [si].SK.nonScaledAW, ax
        mov     [si].SK.nonScaledLSB, dx

        push    di                   ;di:bx table
        push    bx
        call    @ReleaseSFNT

        pop     di
        pop     si
        ret

@sfnt_ReadSFNTMetrics endp

;---------------------------Public-Routine------------------------------;
; @FastScaleChar                                                        ;
;									;
; Scale a contour and the left side bearing plus the advance width.     ;
;									;
; Entry:								;
;       BX      ScaleRecord                                             ;
;       AX      *oop                                                      ;
;       DX      *p                                                      ;
;               Count                                                   ;
;									;
; Returns:								;
;       None                                                            ;
; Registers destroyed:							;
;       C convention                                                    ;
; History:								;
;  Wed 29-Aug-1990 -by-  Jean-Francois Peyroux [jeanp]                  ;
; Wrote it.								;
;-----------------------------------------------------------------------;

FROUND  macro
        imul    bp                  ; dx:ax => SHORTMUL (x, n)
        add     ax, bx
        adc     dx, 0               ; dx:ax => SHORTMUL (x, n) + d
        shr     ax, cl
        xchg    cl, ch
        shl     dx, cl
        xchg    cl, ch
        or      ax, dx
endm


        align   2

@FastScaleChar  proc _near pascal public uses si di, Count: word

;       Setup the registers
;
;       SI      Untouch points
;       DI      Scaled points
;       BX      nScaledX
;       BP      dScaledX
;       CL      ShiftX count
;       CH      16 - Shift count

        mov     si, Count           ;Count
        push    bp
        dec     si                  ;Count is zero ?
        js      short fsc_exit_x
        mov     Count1, si

        mov     si, ax              ;Untouch points
        mov     di, dx              ;Scaled points

        mov     cx, [bx].SR.shift   ;CL is the shift count
        mov     ch, 16
        sub     ch, cl              ;CH = 16 - the shift count
        mov     bp, word ptr [bx].SR.numer
        mov     bx, word ptr [bx].SR.denom
        shr     bx, 1
        mov     ax, ds
        mov     es, ax

;       Scale the x first

        even
fsc_inner_x:
        lodsw                       ;Get an unscaled point
        FROUND
        stosw                       ;Write a scaled point

        dec     Count1
        jns     short fsc_inner_x

fsc_exit_x:
        pop     bp
        ret

@FastScaleChar endp

;---------------------------Public-Routine------------------------------;
; @fsg_CopyElementBackwards                                             ;
;									;
; Copy the untouch part of an element                                   ;
;									;
; Entry:								;
;       BX      ElementPtr                                              ;
;									;
; Returns:								;
;       None                                                            ;
; Registers destroyed:							;
;       C convention                                                    ;
; History:								;
;  Wed 29-Aug-1990 -by-  Jean-Francois Peyroux [jeanp]                  ;
; Wrote it.								;
;-----------------------------------------------------------------------;

;---------------------------Pseudo code --------------------------------;
;static void fsg_CopyElementBackwards (fnt_ElementType *elementPtr)
;{
;  register F26Dot6        *srcZero, *destZero;
;  register F26Dot6        *srcOne, *destOne;
;  register int8           *flagPtr;
;  register LoopCount      i;
;  register int8           zero = 0;
;
;  srcZero     = elementPtr->x;
;  srcOne      = elementPtr->y;
;  destZero    = elementPtr->ox;
;  destOne     = elementPtr->oy;
;  flagPtr     = elementPtr->f;
;
;/* Update the point arrays. */
;  i = NUMBEROFPOINTS (elementPtr);
;  LOOPDOWN (i)
;  {
;    *destZero++    = *srcZero++;
;    *destOne++     = *srcOne++;
;    *flagPtr++     = zero;
;  }
;}
;-----------------------------------------------------------------------;

        public @fsg_CopyElementBackwards
        align   2

@fsg_CopyElementBackwards proc _near

        push    si
        push    di

        mov     si, [bx].ET.ep_
        mov     di, [bx].ET.nc
        dec     di
        shl     di, 1
        add     si, di
        mov     cx, [si]
        add     cx, 5               ;i = NUMBEROFPOINTS (elementPtr)

        push    cx                  ;Save the number of points
        push    cx                  ; twice
        push    ds                  ;es=ds
        pop     es

        mov     si, [bx].ET.x
        mov     di, [bx].ET.ox
        rep     movsw               ; *destZero++    = *srcZero++

        pop     cx
        mov     si, [bx].ET.y
        mov     di, [bx].ET.oy
        rep     movsw               ; *destOne++    = *srcOne++

        pop     cx
        xor     al, al
        mov     di, [bx].ET.flags_
        rep     stosb

        pop     di
        pop     si
        ret

@fsg_CopyElementBackwards endp

;_TEXT_T2   ends

ifndef DEBUG

;_INTERPRETER segment word public 'CODE'

;            assume cs:_INTERPRETER
extrn       @fnt_XProject   :_near
extrn       @fnt_YProject   :_near
extrn       @Div26Dot6      :_near
extrn       @Mul26Dot6      :_near
extrn       @fnt_RoundOff   :_near
extrn       @fnt_CheckSingleWidth :_near

;---------------------------Public-Routine------------------------------;
; @fnt_XMovePoint and fnt_YMovePoint                                    ;
;									;
; Move a point on a contour                                             ;
;									;
; Entry:								;
;       BX      element                                                 ;
;       AX      point                                                   ;
;       DX      Delta                                                   ;
;									;
; Returns:								;
;       None                                                            ;
; Registers destroyed:							;
;       C convention                                                    ;
; History:								;
;  Wed 29-Aug-1990 -by-  Jean-Francois Peyroux [jeanp]                  ;
; Wrote it.								;
;-----------------------------------------------------------------------;

;---------------------------Pseudo code --------------------------------;
;void fnt_XMovePoint (fnt_Element*element, ArrayIndex point, F26Dot6 delta)
;{
;  element->x[point] += delta;
;  element->f[point] |= XMOVED;
;}
;-----------------------------------------------------------------------;

        public @fnt_XMovePoint
        public @fnt_YMovePoint
        align   2

@fnt_XMovePoint proc _near

        mov     cx, di              ;Save DI

        mov     di, ax              ;DI = point
        mov     ax, [bx].ET.x       ;AX = element->x
        mov     bx, [bx].ET.flags_  ;BX = element->f
        or      byte ptr [di+bx], XMOVED    ;element->f[point] |= XMOVED

        shl     di, 1               ;DI = point*2
        add     di, ax              ;DI = element->x[point]
        add     word ptr [di], dx   ;element->x[point] += delta

        mov     di, cx              ;restore di
        ret

@fnt_XMovePoint endp

;

        align   2
@fnt_YMovePoint proc _near

        mov     cx, di              ;Save DI
        mov     di, ax              ;DI = point
        mov     ax, [bx].ET.y       ;AX = element->x
        mov     bx, [bx].ET.flags_  ;BX = element->f
        or      byte ptr [di+bx], YMOVED    ;element->f[point] |= XMOVED

        shl     di, 1               ;DI = point*2
        add     di, ax              ;DI = element->x[point]
        add     word ptr [di], dx   ;element->x[point] += delta

        mov     di, cx              ;restore di
        ret

@fnt_YMovePoint endp

;---------------------------Public-Routine------------------------------;
; @fnt_GetCVTEntryFast                                                  ;
;									;
; Inner loop for the t2 interpreter                                     ;
;									;
; Entry:								;
;       AX      n                                                       ;
;									;
; Returns:								;
;       None                                                            ;
; Registers destroyed:							;
;       C convention                                                    ;
; History:								;
;  Wed 29-Aug-1990 -by-  Jean-Francois Peyroux [jeanp]                  ;
; Wrote it.								;
;-----------------------------------------------------------------------;

;---------------------------Pseudo code --------------------------------;
;F26Dot6 fnt_GetCVTEntryFast (ArrayIndex n)
;{
;  CHECK_CVT (gs, n);
;  return gs->globalGS->controlValueTable[ n ];
;}
;-----------------------------------------------------------------------;

        public @fnt_GetCVTEntryFast
        align   2

@fnt_GetCVTEntryFast proc _near

        mov     bx, _LocalGS.globalGS       ;bx = gs->globalGS
        mov     bx, [bx].GG.controlValueTable  ;gs->globalGS->controlValueTable
        shl     ax, 1
        add     bx, ax                      ;gs->globalGS->controlValueTable[n]
        mov     ax, word ptr [bx]
        ret

@fnt_GetCVTEntryFast endp

;---------------------------Public-Routine------------------------------;
; @fnt_InnerExecute                                                     ;
;									;
; Inner loop for the t2 interpreter                                     ;
;									;
; Entry:								;
;       BX      ptr                                                     ;
;       AX      eptr                                                    ;
;									;
; Returns:								;
;       None                                                            ;
; Registers destroyed:							;
;       C convention                                                    ;
; History:								;
;  Wed 29-Aug-1990 -by-  Jean-Francois Peyroux [jeanp]                  ;
; Wrote it.								;
;-----------------------------------------------------------------------;

;---------------------------Pseudo code --------------------------------;
;void fnt_InnerExecute (uint8 *ptr, uint8 *eptr)
;{
;  uint8 * oldInsPtr;
;
;  oldInsPtr = gs->insPtr;
;  gs->insPtr = ptr;
;
;  while (gs->insPtr < eptr)
;  {
;    function[ gs->opCode = *gs->insPtr++ ] (gs);
;  }
;  gs->insPtr = oldInsPtr;
;}
;-----------------------------------------------------------------------;

        public @fnt_InnerExecute
        align   2

@fnt_InnerExecute  proc _near

        push    si
        push    di
        push    bp

        push    ds                          ;In the interpreter ES==DS always
        pop     es

        push    word ptr _LocalGS.insPtr    ;Save the instructionPtr
        mov     word ptr _LocalGS.insPtr, bx;gs->insPtr
        mov     bp, ax

        cmp     bx, bp                      ;while (LocalGS.insPtr < eptr)
        jae     short fie_exit

        even
fie_do_inst:

if 1    ;-----
        mov     bl, byte ptr [bx]           ;bl = LocalGS.insPtr
        xor     bh, bh                      ;bx == LocalGS.opCode
        mov     byte ptr _LocalGS.opCode, bl;LocalGS.opCode = LocalGS.insPtr
        inc     word ptr _LocalGS.insPtr    ;LocalGS.insPtr++
        shl     bx, 1
        call    _function [bx]

        mov     bx, word ptr _LocalGS.insPtr;LocalGS.insPtr
        cmp     bx, bp                      ;while (LocalGS.insPtr < eptr)
        jae     short fie_exit

        mov     bl, byte ptr [bx]           ;bl = LocalGS.insPtr
        xor     bh, bh                      ;bx == LocalGS.opCode
        mov     byte ptr _LocalGS.opCode, bl;LocalGS.opCode = LocalGS.insPtr
        inc     word ptr _LocalGS.insPtr    ;LocalGS.insPtr++
        shl     bx, 1
        call    _function [bx]

        mov     bx, word ptr _LocalGS.insPtr;LocalGS.insPtr
        cmp     bx, bp                      ;while (LocalGS.insPtr < eptr)
        jae     short fie_exit

        mov     bl, byte ptr [bx]           ;bl = LocalGS.insPtr
        xor     bh, bh                      ;bx == LocalGS.opCode
        mov     byte ptr _LocalGS.opCode, bl;LocalGS.opCode = LocalGS.insPtr
        inc     word ptr _LocalGS.insPtr    ;LocalGS.insPtr++
        shl     bx, 1
        call    _function [bx]

        mov     bx, word ptr _LocalGS.insPtr;LocalGS.insPtr
        cmp     bx, bp                      ;while (LocalGS.insPtr < eptr)
        jb      short fie_do_inst

else    ;-----
        .386
        movzx   ebx, byte ptr [bx]          ;LocalGS.insPtr, al = LocalGS.opCode
        mov     byte ptr _LocalGS.opCode, bl;LocalGS.opCode = LocalGS.insPtr
        inc     word ptr _LocalGS.insPtr    ;Save it
        call    _function [ebx*2]

        mov     bx, word ptr _LocalGS.insPtr
        cmp     bx, bp                      ;while (LocalGS.insPtr < eptr)
        jae     short fie_exit

        movzx   ebx, byte ptr [bx]          ;LocalGS.insPtr, al = LocalGS.opCode
        mov     byte ptr _LocalGS.opCode, bl;LocalGS.opCode = LocalGS.insPtr
        inc     word ptr _LocalGS.insPtr    ;Save it
        call    _function [ebx*2]

        mov     bx, word ptr _LocalGS.insPtr
        cmp     bx, bp                      ;while (LocalGS.insPtr < eptr)
        jae     short fie_exit

        movzx   ebx, byte ptr [bx]          ;LocalGS.insPtr, al = LocalGS.opCode
        mov     byte ptr _LocalGS.opCode, bl;LocalGS.opCode = LocalGS.insPtr
        inc     word ptr _LocalGS.insPtr    ;Save it
        call    _function [ebx*2]

        mov     bx, word ptr _LocalGS.insPtr
        cmp     bx, bp                      ;while (LocalGS.insPtr < eptr)
        jb      short fie_do_inst
        .286
endif   ;-----

fie_exit:
        pop     word ptr _LocalGS.insPtr    ;LocalGS.insPtr = oldInstructionPtr
        pop     bp
        pop     di
        pop     si
        ret

@fnt_InnerExecute endp

;---------------------------Public-Routine------------------------------;
; @fnt_SWAP                                                             ;
;									;
; SWAP 2 words                                                          ;
;									;
; Entry:								;
;									;
; Returns:								;
;       None                                                            ;
; Registers destroyed:							;
;       C convention                                                    ;
; History:								;
;  Wed 29-Aug-1990 -by-  Jean-Francois Peyroux [jeanp]                  ;
; Wrote it.								;
;-----------------------------------------------------------------------;

;---------------------------Pseudo code --------------------------------;
; static void fnt_SWAP (register fnt_LocalGraphicStateType *gs)
; {
;   register F26Dot6*stack = gs->stackPointer;
;   register F26Dot6 arg2 = CHECK_POP (gs, stack);
;   register F26Dot6 arg1 = CHECK_POP (gs, stack);
;
;   CHECK_PUSH (gs, stack, arg2);
;   CHECK_PUSH (gs, stack, arg1);
; }
;-----------------------------------------------------------------------;


        public @fnt_SWAP
        align   2

@fnt_SWAP proc _near

        mov     bx, _LocalGS.stackPointer
        mov     ax, [bx-2]                  ; ax = *[sp]
        xchg    ax, [bx-4]                  ; *[sp-1] <-> ax
        mov     [bx-2], ax                  ; *[sp] = *[sp]
        ret

@fnt_SWAP endp


;---------------------------Public-Routine------------------------------;
; @fnt_IP                                                               ;
;									;
; Interpolate points                                                    ;
;									;
; Entry:								;
;									;
; Returns:								;
;       None                                                            ;
; Registers destroyed:							;
;       C convention                                                    ;
; History:								;
;  Wed 29-Aug-1990 -by-  Jean-Francois Peyroux [jeanp]                  ;
; Wrote it.								;
;-----------------------------------------------------------------------;

;---------------------------Pseudo code --------------------------------;
; void fnt_IP ()
; {
;   register ArrayIndex arg1;
;   F26Dot6 oldRange;
;   F26Dot6 proj;
;   FntMoveFunc MovePoint = gs->MovePoint;
;   LoopCount cLoop = gs->loop;
;   fnt_ElementType * pCE0 = gs->CE0;
;   fnt_ElementType * pCE1 = gs->CE1;
;   fnt_ElementType * pCE2 = gs->CE2;
;   boolean twilight = pCE0 == gs->elements || gs->CE1 == gs->elements || pCE2 == gs->elements;
;   int o_oo = twilight ? 0 : pCE2->oox - pCE2->ox;
;   F26Dot6 x_RP1 = pCE0->x[gs->Pt1];
;   F26Dot6 * pCE2_x =  pCE2->x;
;   F26Dot6 ox_RP1 = (pCE0->ox + o_oo)[gs->Pt1];
;   F26Dot6 * pCE2_ox = pCE2->ox + o_oo;
;   ArrayIndex RP2 = gs->Pt2;
;
;   gs->loop = 0;
;   if (gs->Project == fnt_XProject)
;   {
;       if (oldRange = (pCE1->ox + o_oo)[RP2] - ox_RP1)
;         proj = pCE1->x[RP2] - x_RP1;
;
;     for (; cLoop >= 0; cLoop--)
;     {
;         /* old ratio = old projection / oldRange , desired projection  = oldRatio * currentRange */
;         /* Otherwise => desired projection = old projection */
;       arg1 = (ArrayIndex)CHECK_POP (gs->stackPointer);
;       MovePoint(pCE2, arg1, (oldRange ? (F26Dot6) MulDiv16Dot6( proj, pCE2_ox[arg1] - ox_RP1, oldRange ) : pCE2_ox[arg1] - ox_RP1)
;           -(pCE2_x[arg1] - x_RP1), gs);
;     }
;   }
;   else
;   {
;     F26Dot6 y_RP1 = pCE0->y[gs->Pt1];
;     F26Dot6 oy_RP1 = (pCE0->oy + o_oo)[gs->Pt1];
;     F26Dot6 * pCE2_y =  pCE2->y;
;     F26Dot6 * pCE2_oy = pCE2->oy + o_oo;
;
;     if (gs->Project == fnt_YProject)
;     {
;       FntProject Project    = gs->Project;
;       FntProject OldProject = gs->OldProject;
;
;       if (oldRange = (pCE1->oy + o_oo)[RP2] - oy_RP1)
;         proj = pCE1->y[RP2] - y_RP1;
;
;       for (; cLoop >= 0; cLoop--)
;       {
;   /* old ratio = old projection / oldRange , desired projection  = oldRatio * currentRange */
;   /* Otherwise => desired projection = old projection */
;         arg1 = (ArrayIndex)CHECK_POP (gs->stackPointer);
;         MovePoint ( pCE2, arg1, (oldRange ? (F26Dot6) MulDiv26Dot6(proj, pCE2_oy[arg1] - oy_RP1, oldRange) : pCE2_oy[arg1] - oy_RP1)
;             -(pCE2_y[arg1] - y_RP1), gs);
;       }
;     }
;     else
;     {
;       FntProject Project    = gs->Project;
;       FntProject OldProject = gs->OldProject;
;
;       if (oldRange = OldProject ((pCE1->ox + o_oo)[RP2] - ox_RP1, (pCE1->oy + o_oo)[RP2] - oy_RP1))
;         proj = Project (pCE1->x[RP2] - x_RP1, pCE1->y[RP2] - y_RP1);
;
;       for (; cLoop >= 0; cLoop--)
;       {
;   /* old ratio = old projection / oldRange , desired projection  = oldRatio * currentRange */
;   /* Otherwise => desired projection = old projection */
;         arg1 = (ArrayIndex)CHECK_POP (gs->stackPointer);
;         MovePoint ( pCE2, arg1, (oldRange ? (F26Dot6) MulDiv26Dot6(proj, Project (pCE2_ox[arg1] - ox_RP1, pCE2_oy[arg1] -
;             oy_RP1), oldRange) : Project (pCE2_ox[arg1] - ox_RP1, pCE2_oy[arg1] - oy_RP1)) - Project (pCE2_x[arg1] - x_RP
;              pCE2_y[arg1] - y_RP1), gs);
;       }
;     }
;   }
; }
;-----------------------------------------------------------------------;

        public @fnt_IP
        align   2

ip_oldRange     equ     word ptr [bp+0]
ip_proj         equ     word ptr [bp+2]
ip_cLoop        equ     word ptr [bp+4]
ip_x_RP1        equ     word ptr [bp+6]
ip_y_RP1        equ     word ptr [bp+8]
ip_ox_RP1       equ     word ptr [bp+10]
ip_oy_RP1       equ     word ptr [bp+12]
ip_pCE2         equ     word ptr [bp+14]
ip_pCE2_x       equ     word ptr [bp+16]
ip_pCE2_y       equ     word ptr [bp+18]
ip_pCE2_ox      equ     word ptr [bp+20]
ip_pCE2_oy      equ     word ptr [bp+22]
ip_MovePoint    equ     word ptr [bp+24]
ip_Project      equ     word ptr [bp+26]
ip_OldProject   equ     word ptr [bp+28]

IP_ACCEL_X      equ     1
IP_ACCEL_Y      equ     2

@fnt_IP proc _near

        push    bp
        sub     sp, 30
        mov     bp, sp

        xor     dx, dx
        mov     di, offset _LocalGS         ;DI=gs->CE0

;   twilight = pCE0 == gs->elements || gs->CE1 == gs->elements || pCE2 == gs->elements;
;   int o_oo = twilight ? 0 : pCE2->oox - pCE2->ox;

        mov     ax, _LocalGS.elements
        mov     cx, 3
        repne scasw
        je      short ip_save_CE2
        mov     di, [word ptr di-2]         ;DI = pCE2
        mov     dx, [di].ET.oox
        sub     dx, [di].ET.ox

        .errnz  LG.CE0
        .errnz  LG.CE1 - 2
        .errnz  LG.CE2 - 4

ip_save_CE2:
        mov     si, _LocalGS.CE2            ;gs->CE2
        mov     ip_pCE2, si
        lea     di, ip_pCE2_x
        movsw                               ;pCE2_x =  pCE2->x
        movsw                               ;pCE2_y =  pCE2->y
        lodsw                               ;pCE2->ox + o_oo
        add     ax, dx
        stosw
        lodsw                               ;pCE2->oy + o_oo
        add     ax, dx
        stosw

        .errnz  ET.x
        .errnz  ET.y-2
        .errnz  ET.ox-4
        .errnz  ET.oy-6

        lea     si, _LocalGS.MovePoint      ;MovePoint = gs->MovePoint
        movsw
        lodsw                               ;Project    = gs->Project
        stosw
        mov     cx, word ptr [si]           ;OldProject = gs->OldProject
        mov     word ptr [di], cx           ;ax = Project

        .errnz  LG.Project - LG.MovePoint - 2
        .errnz  LG.OldProject - LG.MovePoint - 4

        mov     cx, _LocalGS.loop_
        inc     cx                          ;loop till cLoop > 0
        mov     ip_cloop, cx
        mov     _LocalGS.loop_, 0
        mov     si, _LocalGS.CE0            ;gs->CE0
        mov     cx, _LocalGS.Pt1            ;BX=gs->Pt1
        shl     cx, 1

;       Test if this is one of the fast case ?.

        mov     bx, IP_ACCEL_X              ;Flags
        cmp     ax, offset @fnt_XProject    ;ax = Project
        jz      short ip_init
        mov     bx, IP_ACCEL_Y
        cmp     ax, offset @fnt_YProject    ;ax = Project
        jz      short ip_init_y
        xor     bx, bx

ip_init:
        mov     di, word ptr [si].ET.x      ;gs->CE0->x
        add     di, cx                      ;&gs->CE0->x[gs->Pt1]
        mov     ax, word ptr [di]           ;gs->CE0->x[gs->Pt1]
        mov     ip_x_RP1, ax                ;x_RP1 = gs->CE0->x[gs->Pt1]

        mov     di, word ptr [si].ET.ox     ;gs->CE0->ox
        add     di, cx                      ;&(gs->CE0->ox)[gs->Pt1]
        add     di, dx                      ;&(gs->CE0->ox + o_oo)[gs->Pt1]
        mov     ax, word ptr [di]           ;(gs->CE0->ox + o_oo)[gs->Pt1]
        mov     ip_ox_RP1, ax               ;ox_RP1 = (gs->CE0->ox + o_oo)[gs->Pt1]
        test    bx, IP_ACCEL_X
        jnz     short ip_init_end

ip_init_y:
        mov     di, word ptr [si].ET.y      ;gs->CE0->y
        add     di, cx                      ;&gs->CE0->y[gs->Pt1]
        mov     ax, word ptr [di]           ;gs->CE0->y[gs->Pt1]
        mov     ip_y_RP1, ax                ;y_RP1 = gs->CE0->y[gs->Pt1]

        mov     di, word ptr [si].ET.oy     ;gs->CE0->oy
        add     di, cx                      ;&(gs->CE0->oy)[gs->Pt1]
        add     di, dx                      ;&(gs->CE0->oy + o_oo)[gs->Pt1]
        mov     ax, word ptr [di]           ;(gs->CE0->oy + o_oo)[gs->Pt1]
        mov     ip_oy_RP1, ax               ;oy_RP1 = (gs->CE0->oy + o_oo)[gs->Pt1]

ip_init_end:
        mov     ax, bx
        mov     si, _LocalGS.CE1
        mov     cx, _LocalGS.Pt2
        shl     cx, 1

        test    ax, IP_ACCEL_X
        jnz     short ip_x
        test    ax, IP_ACCEL_Y
        jnz     short ip_y
        jmp     ip_xy


;
;       Projection on the X only
;

;       SI      pCE1
;       CX      RP2 >> 1
;       DX      o_oo
;
;   if (oldRange = (pCE1->ox + o_oo)[RP2] - ox_RP1)
;     proj = pCE1->x[RP2] - x_RP1;

ip_x:
        mov     di, [si].ET.ox              ;pCE1->ox
        add     di, cx
        add     di, dx                      ;&(pCE1->ox + o_oo)[RP2]
        mov     ax, word ptr [di]           ;(pCE1->ox + o_oo)[RP2]
        sub     ax, ip_ox_RP1               ;(pCE1->ox + o_oo)[RP2] - ox_RP1
        mov     ip_OldRange, ax
        mov     di, [si].ET.x               ;pCE1->x
        add     di, cx                      ;&pCE1->x[RP2]
        mov     ax, word ptr [di]           ;pCE1->x[RP2]
        sub     ax, ip_x_RP1                ;pCE1->x[RP2] - x_RP1
        mov     ip_proj, ax

;       SI      arg1 * 2
;       DI      gs
;
;   for (; cLoop >= 0; cLoop--)
;   {
;     arg1 = (ArrayIndex)CHECK_POP (gs->stackPointer);
;     MovePoint(pCE2, arg1, (oldRange ? (F26Dot6) MulDiv26Dot6( proj, pCE2_ox[arg1] - ox_RP1, oldRange ) : pCE2_ox[arg1] - ox_RP1)
;         -(pCE2_x[arg1] - x_RP1), gs);
;   }

ip_loop_x:
        dec     ip_cLoop
        js      short ip_loop_x_exit

ip_inner_loop_x:
        sub     _LocalGS.stackPointer, 2
        mov     bx, _LocalGS.stackPointer
        mov     si, word ptr [bx]           ;CHECK_POP (gs->stackPointer)
        shl     si, 1

        mov     bx, ip_pCE2_ox
        add     bx, si                      ;&pCE2_ox[arg1]
        mov     ax, word ptr [bx]           ;pCE2_ox[arg1]
        sub     ax, ip_ox_RP1               ;pCE2_ox[arg1] - ox_RP1
        mov     bx, ip_oldRange
        or      bx, bx
        jz      short ip_loop_nofix_x

        mov     dx, ip_Proj
        call    @MulDivShorts               ;ax = oy[], dx = ip_proj, bx = oldRange

ip_loop_nofix_x:                            ;Project (pCE2_x[arg1] - x_RP1, pCE2_y[arg1] - y_RP1)
        mov     dx, ax
        mov     bx, ip_pCE2_x
        add     bx, si                      ;&pCE2_x[arg1]
        mov     ax, word ptr [bx]           ;pCE2_x[arg1]
        sub     ax, ip_x_RP1                ;pCE2_x[arg1] - x_RP1
        sub     dx, ax
        mov     bx, ip_pCE2
        mov     ax, si
        shr     ax, 1
        call    ip_MovePoint


ip_loop_test_x:
        dec     ip_cLoop
        jns     short ip_inner_loop_x

ip_loop_x_exit:
        add     sp, 30
        pop     bp
        ret

;       SI      pCE1
;       CX      RP2 >> 1
;       DX      o_oo
;
;   if (oldRange = (pCE1->oy + o_oo)[RP2] - oy_RP1)
;     proj = pCE1->y[RP2] - y_RP1;

ip_y:

        mov     di, [si].ET.oy              ;pCE1->oy
        add     di, cx                      ;
        add     di, dx                      ;&(pCE1->oy + o_oo)[RP2]
        mov     ax, word ptr [di]           ;(pCE1->oy + o_oo)[RP2]
        sub     ax, ip_oy_RP1               ;(pCE1->oy + o_oo)[RP2] - oy_RP1
        mov     ip_OldRange, ax
        mov     di, [si].ET.y               ;pCE1->y
        add     di, cx                      ;&pCE1->y[RP2]
        mov     ax, word ptr [di]           ;pCE1->y[RP2]
        sub     ax, ip_y_RP1                ;pCE1->y[RP2] - y_RP1
        mov     ip_proj, ax

;       SI      arg1 * 2
;       DI      gs
;
;   for (; cLoop >= 0; cLoop--)
;   {
;     for (; cLoop >= 0; cLoop--)
;     {
;       arg1 = (ArrayIndex)CHECK_POP (gs->stackPointer);
;       MovePoint ( pCE2, arg1, (oldRange ? (F26Dot6) MulDiv26Dot6(proj, pCE2_oy[arg1] - oy_RP1, oldRange) : pCE2_oy[arg1] - oy_RP1)
;           -(pCE2_y[arg1] - y_RP1), gs);
;     }

ip_loop_y:
        dec     ip_cLoop
        js      short ip_loop_y_exit

ip_inner_loop_y:
        sub     _LocalGS.stackPointer, 2
        mov     bx, _LocalGS.stackPointer
        mov     si, word ptr [bx]           ;CHECK_POP (gs->stackPointer)
        shl     si, 1

        mov     bx, ip_pCE2_oy
        add     bx, si                      ;&pCE2_oy
        mov     ax, word ptr [bx]           ;pCE2_oy[arg1]
        sub     ax, ip_oy_RP1               ;pCE2_oy[arg1] - oy_RP1
        mov     bx, ip_oldRange
        or      bx, bx
        jz      short ip_loop_nofix_y

        mov     dx, ip_Proj
        call    @MulDivShorts               ;ax = oy[], dx = ip_proj, bx = oldRange

ip_loop_nofix_y:                            ;Project (pCE2_x[arg1] - x_RP1, pCE2_y[arg1] - y_RP1)
        mov     dx, ax
        mov     bx, ip_pCE2_y
        add     bx, si                      ;&pCE2_oy
        mov     ax, word ptr [bx]           ;pCE2_oy[arg1]
        sub     ax, ip_y_RP1                ;pCE2_oy[arg1] - oy_RP1
        sub     dx, ax
        mov     bx, ip_pCE2
        mov     ax, si
        shr     ax, 1
        call    ip_MovePoint


ip_loop_test_y:
        dec     ip_cLoop
        jns     short ip_inner_loop_y

ip_loop_y_exit:
        add     sp, 30
        pop     bp
        ret

;       SI      pCE1
;       CX      RP2 >> 1
;       DX      o_oo
;
;   if (oldRange = OldProject ((pCE1->ox + o_oo)[RP2] - ox_RP1, (pCE1->oy + o_oo)[RP2] - oy_RP1))
;     proj = Project (pCE1->x[RP2] - x_RP1, pCE1->y[RP2] - y_RP1);

ip_xy:
        mov     di, [si].ET.ox              ;pCE1->ox
        add     di, cx                      ;&pCE1->ox[RP2]
        add     di, dx
        mov     ax, word ptr [di]           ;pCE1->ox[RP2]
        sub     ax, ip_ox_RP1               ;pCE1->ox[RP2] - ox_RP1
        mov     di, [si].ET.oy              ;&pCE1->oy[RP2]
        add     di, cx                      ;&pCE1->ox[RP2]
        add     di, dx
        mov     dx, word ptr [di]           ;pCE1->ox[RP2]
        sub     dx, ip_oy_RP1               ;pCE1->oy[RP2] - oy_RP1
        mov     di, cx
        call    ip_OldProject
        mov     ip_OldRange, ax
        test    ax, ax
        jz      short ip_loop

        mov     cx, di
        mov     di, [si].ET.x               ;pCE1->x
        add     di, cx                      ;&pCE1->x[RP2]
        mov     ax, word ptr [di]           ;pCE1->x[RP2]
        sub     ax, ip_x_RP1                ;pCE1->x[RP2] - x_RP1
        mov     di, [si].ET.y               ;&pCE1->y[RP2]
        add     di, cx                      ;&pCE1->x[RP2]
        mov     dx, word ptr [di]           ;pCE1->x[RP2]
        sub     dx, ip_y_RP1                ;pCE1->y[RP2] - y_RP1
        call    ip_Project
        mov     ip_proj, ax

;       SI      arg1 * 2
;       DI      gs
;
;   for (; cLoop >= 0; cLoop--)
;   {
;     arg1 = (ArrayIndex)CHECK_POP (gs->stackPointer);
;     MovePoint ( pCE2, arg1, (oldRange ? (F26Dot6) MulDiv26Dot6(proj, Project (pCE2_ox[arg1] - ox_RP1, pCE2_oy[arg1] -
;         oy_RP1), oldRange) : Project (pCE2_ox[arg1] - ox_RP1, pCE2_oy[arg1] - oy_RP1)) - Project (pCE2_x[arg1] - x_RP1,
;          pCE2_y[arg1] - y_RP1), gs);
;   }

ip_loop:
        jmp     short ip_loop_test

ip_inner_loop:
        sub     _LocalGS.stackPointer, 2
        mov     bx, _LocalGS.stackPointer
        mov     si, word ptr [bx]           ;CHECK_POP (gs->stackPointer)
        shl     si, 1

        mov     bx, ip_pCE2_ox
        add     bx, si                      ;&pCE2_ox[arg1]
        mov     ax, word ptr [bx]           ;pCE2_ox[arg1]
        sub     ax, ip_ox_RP1               ;pCE2_ox[arg1] - ox_RP1
        mov     bx, ip_pCE2_oy
        add     bx, si                      ;&pCE2_oy
        mov     dx, word ptr [bx]           ;pCE2_oy[arg1]
        sub     dx, ip_oy_RP1               ;pCE2_oy[arg1] - oy_RP1
        call    ip_Project
        mov     bx, ip_oldRange
        or      bx, bx
        jz      short ip_loop_nofix

        mov     dx, ip_Proj
        call    @MulDivShorts               ;ax = oy[], dx = ip_proj, bx = oldRange

ip_loop_nofix:                              ;Project (pCE2_x[arg1] - x_RP1, pCE2_y[arg1] - y_RP1)
        push    ax
        mov     bx, ip_pCE2_x
        add     bx, si                      ;&pCE2_x[arg1]
        mov     ax, word ptr [bx]           ;pCE2_x[arg1]
        sub     ax, ip_x_RP1                ;pCE2_x[arg1] - x_RP1
        mov     bx, ip_pCE2_y
        add     bx, si                      ;&pCE2_oy
        mov     dx, word ptr [bx]           ;pCE2_oy[arg1]
        sub     dx, ip_y_RP1                ;pCE2_oy[arg1] - oy_RP1
        call    ip_Project
        pop     dx
        sub     dx, ax
        mov     bx, ip_pCE2
        mov     ax, si
        shr     ax, 1
        call    ip_MovePoint


ip_loop_test:
        dec     ip_cLoop
        jns     short ip_inner_loop

        add     sp, 30
        pop     bp
        ret

@fnt_IP endp

;---------------------------Public-Routine------------------------------;
; @fnt_NPUSHB                                                           ;
;									;
; Push bytes into the interpreter stack                                 ;
;									;
; Entry:								;
;									;
; Returns:								;
;       None                                                            ;
; Registers destroyed:							;
;       C convention                                                    ;
; History:								;
;  Wed 29-Aug-1990 -by-  Jean-Francois Peyroux [jeanp]                  ;
; Wrote it.								;
;-----------------------------------------------------------------------;

;---------------------------Pseudo code --------------------------------;
; void fnt_NPUSHB ()
; {
;   register F26Dot6*stack = gs->stackPointer;
;   register uint8*instr = gs->insPtr;
;   register count = GETBYTE (instr)
;
;     for (--count; count >= 0; --count)
;       CHECK_PUSH (gs, stack, GETBYTE (instr));
;
;   gs->stackPointer = stack;
;   gs->insPtr = instr;
; }
;-----------------------------------------------------------------------;


        public @fnt_NPUSHB
        align   2

@fnt_NPUSHB proc _near

        mov     di, _LocalGS.insPtr         ;count = GETBYTE (instr)
        inc     _LocalGS.insPtr
        mov     di, word ptr [di]
        and     di, 0ffh
        jz      short fps_exit_byte

        dec     di                          ;SI = Count-1
        mov     cx, bx                      ;CX = gs, CX get preserved
        sub     di, 8                       ;Loop while Count > 8
        js      short fps_push_byte_last    ;Push n bytes at a time

        even
fps_push_byte:
        call    @fnt_PUSHB8
        mov     bx, cx                      ;Set up the parameter of the call
        sub     di, 8                       ;Loop while Count > 8
        jns     short fps_push_byte         ;Push n bytes at a time

fps_push_byte_last:
        add     di, 8                       ;Last call, makes it positive
        shl     di, 1
        call    afPushB [di]                ;call the proper item in the array

fps_exit_byte:
        ret

@fnt_NPUSHB endp


;---------------------------Public-Routine------------------------------;
; @fnt_NPUSHW                                                           ;
;									;
; Push words into the interpreter stack                                 ;
;									;
; Entry:								;
;       BX      gs                                                      ;
;									;
; Returns:								;
;       None                                                            ;
; Registers destroyed:							;
;       C convention                                                    ;
; History:								;
;  Wed 29-Aug-1990 -by-  Jean-Francois Peyroux [jeanp]                  ;
; Wrote it.								;
;-----------------------------------------------------------------------;

;---------------------------Pseudo code --------------------------------;
; void fnt_NPUSHW (fnt_LocalGraphicStateType *gs)
; {
;   register F26Dot6*stack = gs->stackPointer;
;   register uint8*instr = gs->insPtr;
;   register count = GETBYTE (instr)
;
;     for (--count; count >= 0; --count)
;       CHECK_PUSH (gs, stack, GETWORD (instr));
;
;   gs->stackPointer = stack;
;   gs->insPtr = instr;
; }
;-----------------------------------------------------------------------;


        public @fnt_NPUSHW
        align   2

@fnt_NPUSHW proc _near

        mov     di, _LocalGS.insPtr         ;count = GETBYTE (instr)
        inc     _LocalGS.insPtr
        mov     di, word ptr [di]
        and     di, 0ffh
        jz      short fps_exit_word

        dec     di                          ;SI = Count-1
        mov     cx, bx                      ;CX = gs, CX get preserved
        sub     di, 8
        js      short fps_push_word_last    ;Push n bytes at a time

        even
fps_push_word:                              ;Loop while Count > 8
        call    @fnt_PUSHW8
        mov     bx, cx                      ;Set up the parameter of the call
        sub     di, 8
        jns     short fps_push_word         ;Push n bytes at a time

fps_push_word_last:
        add     di, 8                       ;Last call, makes it positive
        shl     di, 1
        call    afPushW [di]                ;call the proper item in the array

fps_exit_word:
        ret


@fnt_NPUSHW endp


;---------------------------Public-Routine------------------------------;
; @fnt_PushByte[n] and @fnt_PushWord [n]                                ;
;									;
; Push bytes or word into the interpreter stack                         ;
; The function called has th number of items to push.                   ;
;									;
; Entry:								;
;       BX      gs                                                      ;
;									;
; Returns:								;
;       None                                                            ;
; Registers destroyed:							;
;       C convention - CX                                               ;
; History:								;
;  Wed 29-Aug-1990 -by-  Jean-Francois Peyroux [jeanp]                  ;
; Wrote it.								;
;-----------------------------------------------------------------------;

Make_PushByte   macro   n
        local   fps_push_byte,fps_exit

        public @fnt_PUSHB&n
        align   2

@fnt_PUSHB&n proc _near

        mov     bx, di
        mov     si, _LocalGS.insPtr
        add     _LocalGS.insPtr, n
        mov     di, _LocalGS.stackPointer
        add     _LocalGS.stackPointer, n * 2
        xor     ax, ax

fps_push_byte:
        rept    (n-1)
                lodsb
                stosw
        endm
        lodsb
        mov     word ptr [di], ax

fps_exit:
        mov     di, bx
        ret

@fnt_PUSHB&n endp

        endm

;
;
;

Make_PushWord   macro   n
        local   fps_push_word,fps_exit

        public @fnt_PUSHW&n
        align   2

@fnt_PUSHW&n proc _near

        mov     bx, di
        mov     si, _LocalGS.insPtr
        add     _LocalGS.insPtr, n * 2
        mov     di, _LocalGS.stackPointer
        add     _LocalGS.stackPointer, n * 2

fps_push_word:
        rept    (n-1)
                lodsw
                xchg    al, ah
                stosw
        endm
        lodsw
        xchg    al, ah
        mov     [di], ax

fps_exit:
        mov     di, bx
        ret

@fnt_PUSHW&n endp

        endm

Make_PushByte   1
Make_PushByte   2
Make_PushByte   3
Make_PushByte   4
Make_PushByte   5
Make_PushByte   6
Make_PushByte   7
Make_PushByte   8

Make_PushWord   1
Make_PushWord   2
Make_PushWord   3
Make_PushWord   4
Make_PushWord   5
Make_PushWord   6
Make_PushWord   7
Make_PushWord   8

;---------------------------Public-Routine------------------------------;
; Binary function                                                       ;
;									;
; @fnt_ADD                                                              ;
; @fnt_LT                                                               ;
; @fnt_LTEQ                                                             ;
; @fnt_GT                                                               ;
; @fnt_GTEQ                                                             ;
; @fnt_EQ                                                               ;
; @fnt_NEQ                                                              ;
; @fnt_AND                                                              ;
; @fnt_OR                                                               ;
; @fnt_ADD                                                              ;
; @fnt_SUB                                                              ;
; @fnt_DIV                                                              ;
; @fnt_MUL                                                              ;
; @fnt_MAX                                                              ;
; @fnt_MIN                                                              ;
;									;
; Entry:								;
;       BX      gs                                                      ;
;									;
; Returns:								;
;       None                                                            ;
; Registers destroyed:							;
;       C convention                                                    ;
; History:								;
;  Wed 29-Aug-1990 -by-  Jean-Francois Peyroux [jeanp]                  ;
; Wrote it.								;
;-----------------------------------------------------------------------;

binaryS  macro procname

        public @&procname
        align   2

@&procname proc _near
        sub     _LocalGS.stackPointer, 2
        mov     bx, _LocalGS.stackPointer
        mov     ax, word ptr [bx-2]

        endm

binaryE macro procname

        mov     word ptr [bx-2], ax
        ret

@&procname endp

        endm

binaryS fnt_LT
        sub     ax, word ptr [bx]
        sar     ax, 16
binaryE fnt_LT

binaryS fnt_LTEQ
        dec     ax
        sub     ax, word ptr [bx]
        sar     ax, 16
binaryE fnt_LTEQ

binaryS fnt_GT
        dec     ax
        sub     ax, word ptr [bx]
        sar     ax, 16
        not     ax
binaryE fnt_GT

binaryS fnt_GTEQ
        sub     ax, word ptr [bx]
        sar     ax, 16
        not     ax
binaryE fnt_GTEQ

binaryS fnt_EQ
        sub     ax, word ptr [bx]
        jz      short fnt_EQ_exit
        mov     ax, -1
fnt_EQ_exit:
        not     ax
binaryE fnt_EQ

binaryS fnt_NEQ
        sub     ax, word ptr [bx]
        jz      short fnt_NEQ_exit
        mov     ax, -1
fnt_NEQ_exit:
binaryE fnt_NEQ

binaryS fnt_AND
        or      ax,ax
        jz      short fnt_AND_exit
        mov     ax, word ptr [bx]
fnt_AND_exit:
binaryE fnt_AND

binaryS fnt_OR
        or      ax, word ptr [bx]
binaryE fnt_OR

binaryS fnt_ADD
        add     ax, word ptr [bx]
binaryE fnt_ADD

binaryS fnt_SUB
        sub     ax, word ptr [bx]
binaryE fnt_SUB

binaryS fnt_MUL
        mov     dx, word ptr [bx]
        push    bx
        call    @Mul26Dot6
        pop     bx
binaryE fnt_MUL

binaryS fnt_div
if 1
	mov	dx, ax
        sar     dx, 10
        shl     ax, 6
        idiv    word ptr [bx]
else
        mov     dx, word ptr [bx]
        push    bx
        call    @Div26Dot6
        pop     bx
endif
binaryE fnt_DIV

binaryS fnt_MAX
        cmp     ax, word ptr [bx]
        jg      short fnt_MAX_exit
        mov     ax, word ptr [bx]
fnt_MAX_exit:
binaryE fnt_MAX

binaryS fnt_MIN
        cmp     ax, word ptr [bx]
        jl      short fnt_MIN_exit
        mov     ax, word ptr [bx]
fnt_MIN_exit:
binaryE fnt_MIN


;---------------------------Public-Routine------------------------------;
; @fnt_IUP                                                              ;
;									;
; Interpolate unsigned point                                            ;
;									;
; Entry:								;
;       BX      gs                                                      ;
;									;
; Returns:								;
;       None                                                            ;
; Registers destroyed:							;
;       C convention                                                    ;
; History:								;
;  Wed 29-Aug-1990 -by-  Jean-Francois Peyroux [jeanp]                  ;
; Wrote it.								;
;-----------------------------------------------------------------------;

;---------------------------Pseudo code --------------------------------;
;static void fnt_IUP (register fnt_LocalGraphicStateType *gs)
;{
;  register ArrayIndex pt;
;  register F26Dot6 *ooCoord;          /* Jean made me lie, these are really ints */
;  LoopCount ctr;
;  F26Dot6 * coord, *oCoord;
;  int mask;
;  ArrayIndex ptOrg, end;
;  ArrayIndex ep_ctr, sp_ctr;
;  fnt_ElementType *pCE2 = gs->CE2;
;  int8  *pFlags = pCE2->f;
;
;  if (gs->opCode & 0x01)
;  {
;      /* do x */
;    coord = pCE2->x;
;    oCoord = pCE2->ox;
;    ooCoord = pCE2->oox;
;    mask = XMOVED;
;  }
;  else
;  {
;      /* do y */
;    coord = pCE2->y;
;    oCoord = pCE2->oy;
;    ooCoord = pCE2->ooy;
;    mask = YMOVED;
;  }
;
;    /* loop through contours */
;  for (ctr = 0; ctr < pCE2->nc; ctr++)
;  {
;    sp_ctr = pt = pCE2->sp[ctr];
;    ep_ctr = pCE2->ep[ctr];
;    while (! (pFlags[pt] & mask) && pt <= ep_ctr)
;      pt++;
;    if (pt > ep_ctr)
;      continue;
;    ptOrg = pt;
;    do
;    {
;      ArrayIndex start;
;      ArrayIndex ptMin, ptMax;
;      F26Dot6 _min, o_min, oo_min, dmin, oo_delta;
;
;      do
;      {
;        start = pt;
;        pt = fnt_NextPt1 (pt);
;      }
;      while (ptOrg != pt && (pFlags[pt] & mask));
;
;      if (ptOrg == pt)
;        break;
;
;      end = pt;
;      do
;        end = fnt_NextPt1 (end);
;      while (!(pFlags[end] & mask));
;
;      if (ooCoord[start] < ooCoord[end])
;      {
;        ptMin = start;
;        ptMax = end;
;      }
;      else
;      {
;        ptMin = end;
;        ptMax = start;
;      }
;
;      _min  = coord[ptMin];
;      o_min = oCoord[ptMin];
;      dmin  = _min - o_min;
;      oo_delta = ooCoord[ptMax] - (oo_min = ooCoord[ptMin]);
;
;      if (oo_delta)
;      {
;        F26Dot6 dmax;
;        F26Dot6 _delta, o_max, corr, oCoord_pt;
;        register int32 tmp;
;
;        o_max = oCoord[ptMax];
;        dmax = _delta  = coord[ptMax];
;        dmax -= o_max;
;        _delta -= _min;
;
;        corr = oo_delta >> 1;                                                                                         min) != 0)
;        for (; pt != end; pt = fnt_NextPt1 (pt))
;        {
;          oCoord_pt = oCoord[pt];
;          if (oCoord_pt > o_min && oCoord_pt < o_max)
;          {
;            tmp = SHORTMUL (ooCoord[pt] - oo_min, _delta);
;            tmp += corr;
;            tmp /= oo_delta;
;            coord[pt] = (F26Dot6) tmp + _min;
;          }
;          else
;          {
;            if (oCoord_pt >= o_max)
;              oCoord_pt += dmax;
;            else
;              oCoord_pt += dmin;
;            coord[pt] = oCoord_pt;
;          }
;        }
;      }
;      else
;        while (pt != end)
;        {
;          coord[pt] += dmin;
;          pt = fnt_NextPt1 (pt);
;        }
;    } while (pt != ptOrg);
;  }
;}
;-----------------------------------------------------------------------;


iup_mask        equ     word ptr [bp+0]
iup_Coord       equ     word ptr [bp+2]
iup_oCoord      equ     word ptr [bp+4]
iup_ooCoord     equ     word ptr [bp+6]
iup_ctr         equ     word ptr [bp+8]
iup_pCE2        equ     word ptr [bp+10]
iup_sp_ctr      equ     word ptr [bp+12]
iup_ep_ctr      equ     word ptr [bp+14]
iup_ptOrg       equ     word ptr [bp+16]
iup_pt          equ     word ptr [bp+18]
iup_end         equ     word ptr [bp+20]
iup_min         equ     word ptr [bp+22]
iup_oo_min      equ     word ptr [bp+24]
iup_dmin        equ     word ptr [bp+26]
iup_o_max       equ     word ptr [bp+28]
iup_dmax        equ     word ptr [bp+30]
iup_delta       equ     word ptr [bp+32]
iup_oo_delta    equ     word ptr [bp+34]
iup_corr        equ     word ptr [bp+36]

        public @fnt_IUP
        align   2

@fnt_IUP proc _near

        push    bp
        sub     sp, 38
        mov     bp, sp

;  if (gs->opCode & 0x01)
;  {
;      /* do x */
;    coord = pCE2->x;
;    oCoord = pCE2->ox;
;    ooCoord = pCE2->oox;
;    mask = XMOVED;
;  }
;  else
;  {
;      /* do y */
;    coord = pCE2->y;
;    oCoord = pCE2->oy;
;    ooCoord = pCE2->ooy;
;    mask = YMOVED;
;  }

        mov     si,_LocalGS.CE2
        mov     iup_pCE2, si

;       SI      pCE2
;       BX      gs

        xor     dx, dx                      ;mask = YMOVED
        mov     ax, XMOVED                  ;increment to get the Y
        test    _LocalGS.opCode, 1          ;if (gs->opCode & 1)
        jnz     short iup_prep_xy

        inc     ax                          ;mask = YMOVED
        mov     dx, ET.y - ET.x ;increment to get the Y

        .errnz  (YMOVED-XMOVED-1)

iup_prep_xy:
        lea     di, iup_mask
        stosw                               ;mask
        add     si, dx                      ;dx selector x/y
        mov     ax, [si]                    ;pCE2->x/y
        add     si, 4
        stosw                               ;iup_Coord
        mov     ax, [si]                    ;pCE2->ox/oy
        add     si, 4
        stosw                               ;iup_oCoord
        mov     ax, [si]                    ;pCE2->oox/ooy
        add     si, 4
        stosw                               ;iup_ooCoord

        .errnz  ET.x
        .errnz  (ET.oy-ET.ox)-(ET.y-ET.x)
        .errnz  (ET.ooy-ET.oox)-(ET.y-ET.x)
        .errnz  (ET.ox-ET.x-4)
        .errnz  (ET.oox-ET.ox-4)

;    /* loop through contours */
;  for (ctr = 0; ctr < pCE2->nc; ctr++)
;  {
;    sp_ctr = pt = pCE2->sp[ctr];
;    ep_ctr = pCE2->ep[ctr];
;    while (! (pCE2->f[pt] & mask) && pt <= ep_ctr)
;      pt++;
;    if (pt > ep_ctr)
;      continue;
;    ptOrg = pt;

        xor     bx, bx
        mov     iup_ctr, bx
        jmp     iup_test_ctr2

;       Code standing here to perform the NextPt macro for the bad case
;       pt = ep_ctr

        even
iup_lpWrapPt:
        mov     bx, iup_sp_ctr
        jmp     short iup_lpInner2

        even
iup_lpWrapPt2:
        mov     bx, iup_sp_ctr
        jmp     short iup_lpEndInner2

iup_test_ctr_relay:
        jmp     iup_test_ctr

;;;;
;       SI      pCE2->f
;       BX      ctr

iup_loop_ctr:
        shl     bx, 1
        mov     di, [si].ET.ep_             ;pCE2->ep
        mov     cx, [di+bx]                 ;CX = pCE2->ep[ctr]
        add     bx, [si].ET.sp_             ;pCE2->sp
        mov     bx, [bx]                    ;BX = pCE2->sp[ctr]
        mov     dx, iup_mask
        mov     si, [si].ET.flags_

;       SI      pCE2->f
;       BX      pt
;       CX      ep_ctr
;       DX      mask

        mov     iup_sp_ctr, bx              ;Save the world
        mov     iup_ep_ctr, cx

iup_first_touched:
        cmp     bx, cx                      ;while (pt <= ep_ctr
        ja      short iup_test_ctr_relay
        inc     bx                          ;pt++;
        test    byte ptr [si+bx-1], dl      ;     && ! (pCE2->f[pt] & mask)
        jz      short iup_first_touched


iup_set_ptOrg:
        dec     bx
        mov     iup_ptOrg, bx
        mov     iup_pt, bx

;    do
;    {
;      ArrayIndex ptMin, ptMax;
;
;      do
;      {
;        start = pt;
;        pt = ((start) == ep_ctr ? sp_ctr : start+1);
;      }
;      while ((pCE2->f[pt] & mask) && ptOrg != pt);
;
;      if (ptOrg == pt)
;        break;
;      end = pt;

iup_loop_points:
        mov     cx, iup_ep_ctr
        mov     dx, iup_mask
        mov     di, iup_ptOrg

;       SI      pCE2->f
;       DI      ptOrg
;       AX      start
;       BX      pt
;       CX      ep_ctr
;       DX      mask

iup_lpInner:                                ;{
        mov     ax, bx                      ;  start = pt
        cmp     bx, cx                      ;  pt == ep_ptr
        jz      short iup_lpWrapPt          ;       ? pt = sp_ctr
        inc     bx                          ;       : pt + 1
iup_lpInner2:
        cmp     bx, di                      ;} while ((pt != ptOrg)
        jz      short iup_test_ctr_relay
        test    byte ptr [si+bx], dl        ;    && (CE2->f[pt] & mask))
        jnz     short iup_lpInner

        mov     iup_pt, bx

;      do
;        end = ((end) == ep_ctr ? sp_ctr : end+1);
;      while (!(pCE2->f[end] & mask));
;

;       SI      pCE2->f
;       AX      start*2
;       BX      end*2
;       CX      ep_ctr*2
;       DX      mask

iup_lpEndInner:                             ;
        cmp     bx, cx                      ;  pt == ep_ptr
        jz      short iup_lpWrapPt2         ;     ? pt = sp_ctr
        inc     bx                          ;       : pt + 1
iup_lpEndInner2:
        test    byte ptr [si+bx], dl        ;    && (CE2->f[pt] & mask))
        jz      short iup_lpEndInner

        mov     iup_end, bx                 ;end = pt

;      if (ooCoord[start] < ooCoord[end])
;      {
;        ptMin = start;
;        ptMax = end;
;      }
;      else
;      {
;        ptMin = end;
;        ptMax = start;
;      }
;
;      _min  = coord[ptMin];
;      o_min = oCoord[ptMin];
;      dmin  = _min - o_min;
;      oo_delta = ooCoord[ptMax] - (oo_min = ooCoord[ptMin]);

        mov     si, iup_ooCoord
        shl     ax, 1
        shl     bx, 1

;       SI      ooCoord
;       AX      start*2
;       BX      end*2

        mov     dx, [si+bx]                 ;ooCoord[end]
        xchg    bx, ax                      ;bx=start, ax=end
        cmp     [si+bx], dx                 ;if (ooCoord[start] < ooCoord[end])
        jg      iup_ptMinMax2

        mov     si, bx                      ;ptMin = start
        mov     di, ax                      ;ptMax = end
        jmp     short iup_comp_min_max

iup_ptMinMax2:
        mov     si, ax                      ;ptMin = start
        mov     di, bx                      ;ptMax = end

;       SI      ptMin
;       DI      ptMax

iup_comp_min_max:
        mov     bx, iup_Coord
        mov     ax, [si+bx]                 ;_min =Coord [ptMin]
        mov     bx, iup_oCoord
        mov     cx, [si+bx]                 ;o_min = oCoord [ptMin]
        mov     iup_min, ax
        sub     ax, cx
        mov     iup_dmin, ax                ;dmin = _min - o_min
        mov     bx, iup_ooCoord
        mov     dx, [si+bx]                 ;ooCoord [ptMin]
        mov     iup_oo_min, dx              ;oo_min = ooCoord [ptMin]
        mov     bx, [di+bx]                 ;ooCoord [ptMax]
        sub     bx, dx                      ;ooCoord [ptMax] - ooCoord [ptMin]

;      if (oo_delta)

       jz       iup_oo_delta_zero

;        corr = oo_delta >> 1;
;        dmax = _delta  = coord[ptMax];
;        o_max = oCoord[ptMax];
;        dmax -= o_max;
;        _delta -= _min;

iup_oo_delta_not_zero:

;       SI      ptMin
;       DI      ptMax
;       BX      oo_delta
;       CX      o_min
;       DX      oo_min

        mov     iup_oo_delta, bx
        shr     bx, 1
        mov     iup_corr, bx                ;corr = oo_delta >> 1
        mov     bx, iup_coord
        mov     dx, [di+bx]                 ;dmax = _delta = coord [ptMax]
        mov     bx, di
        mov     si, iup_oCoord              ;SI = oCoord
        mov     di, [si+bx]                 ;oCoord[ptMax];
        mov     iup_o_max, di               ;o_max = oCoord[ptMax];
        mov     bx, dx
        sub     bx, di                      ;coord [ptMax] - o_max
        mov     iup_dmax, bx                ;dmax = coord [ptMax] - o_max
        sub     dx, iup_min                 ;_delta -= _min
        mov     iup_delta, dx

;        for (; pt != end; pt = ((pt) == ep_ctr ? sp_ctr : pt+1))
;        {
;          oCoord_pt = oCoord[pt];
;          if (oCoord_pt > o_min && oCoord_pt < o_max)


        mov     bx, iup_pt
        cmp     bx, iup_end
        je      iup_end_oo_delta_loop

;       SI      oCoord
;       BX      pt
;       CX      o_min


iup_nz:
        shl     bx, 1
        mov     ax, [si+bx]                 ;oCoord [pt]
        cmp     ax, cx                      ;if (oCoord_pt > o_min
        jle     iup_nz_off_range
        cmp     ax, iup_o_max               ;  && oCoord_pt < o_max)
        jge     iup_nz_off_range

;          {
;            tmp = SHORTMUL (ooCoord[pt] - oo_min, _delta);
;            tmp += corr;
;            tmp = tmp / oo_delta;
;            coord[pt] = (F26Dot6) tmp + _min;
;          }

        mov     di, iup_ooCoord
        mov     ax, [di+bx]                 ;ooCoord [pt]
        sub     ax, iup_oo_min              ;ooCoord [pt] - oo_min
        imul    iup_delta                   ;tmp =(ooCoord [pt] - oo_min) * delta
        add     ax, iup_corr                ;tmp += coor
        adc     dx, 0
        idiv    iup_oo_delta                ; tmp /= oo_delta
        add     ax, iup_min                 ;tmp += _min

iup_nz_test:
        mov     di, iup_Coord
        mov     [di+bx], ax                 ; coord [pt] = tmp
        shr     bx, 1
        cmp     bx, iup_ep_ctr              ;  pt == ep_ptr
        jz      short iup_lpWrapPt4         ;       ? pt = sp_ctr
        inc     bx                          ;       : pt + 1
iup_nzTest2:
        cmp     bx, iup_end
        jnz     short iup_nz

iup_end_oo_delta_loop:
        cmp     bx, iup_ptOrg                   ;while (pt != ptOrg)
        jz      short iup_test_ctr
        mov     si, iup_pCE2                    ;AX = start * 2
        mov     si, [si].ET.flags_                 ;SI = pCE2->f
        jmp     iup_loop_points

;        while (pt != end)
;        {
;          coord[pt] += dmin;
;          pt = ((pt) == ep_ctr ? sp_ctr : pt+1);
;        }

iup_oo_delta_zero:
        mov     si, iup_Coord
        mov     bx, iup_pt
        mov     cx, iup_ep_ctr
        mov     dx, iup_end

;       SI      Coord
;       AX      dmin
;       BX      pt
;       CX      ep_ctr
;       DX      end

        cmp     bx, dx
        jz      short iup_end_oo_delta_loop

iup_z:
        shl     bx, 1
        add     [si+bx], ax                 ;coord[pt] += dmin;
        shr     bx, 1
        cmp     bx, cx                      ;  pt == ep_ptr
        jz      short iup_lpWrapPt3         ;       ? pt = sp_ctr
        inc     bx                          ;       : pt + 1
iup_z2:
        cmp     bx, dx                      ;while (pt != end)
        jnz     short iup_z
        jmp     short iup_end_oo_delta_loop

        even
iup_lpWrapPt3:
        mov     bx, iup_sp_ctr
        jmp     short iup_z2

;
;       Spaguetti call because of the jump conditionnal.
;
        even
;          else
;          {
;            if (oCoord_pt >= o_max)
;              oCoord_pt += dmax;
;            else
;              oCoord_pt += dmin;
;            coord[pt] = oCoord_pt;
;          }
;        }

iup_nz_off_range:
        cmp     ax, iup_o_max               ;if (oCoord [pt] >= o_max)
        jl      iup_nz_off_range_below      ;{
        add     ax, iup_dmax                ;  oCoord [pt] + dmax
        jmp     short iup_nz_test           ;}

        even                                ;else
iup_nz_off_range_below:                     ;{
        add     ax, iup_dmin                ;  oCoord [pt] + dmin
        jmp     short iup_nz_test           ;}

;
;
;
iup_test_ctr:
        inc     iup_ctr
        mov     bx, iup_ctr

iup_test_ctr2:
        mov     si, iup_pCE2
        cmp     bx, [si].ET.nc
        jnb     short fnt_iup_exit
        jmp     iup_loop_ctr

fnt_iup_exit:
        add     sp, 38
        pop     bp
        ret

        even
iup_lpWrapPt4:
        mov     bx, iup_sp_ctr
        jmp     short iup_nzTest2


@fnt_IUP endp




;---------------------------Public-Routine------------------------------;
; @fnt_IF                                                               ;
;									;
; If function                                                           ;
;									;
; Entry:								;
;       BX      gs                                                      ;
;									;
; Returns:								;
;       None                                                            ;
; Registers destroyed:							;
;       C convention                                                    ;
; History:								;
;  Wed 29-Aug-1990 -by-  Jean-Francois Peyroux [jeanp]                  ;
; Wrote it.								;
;-----------------------------------------------------------------------;

;---------------------------Pseudo code --------------------------------;
; static void fnt_IF (register fnt_LocalGraphicStateType *gs)
; {
;   register int        level;
;   register uint8 *insPtr = gs->insPtr;
;
;   if (!CHECK_POP (gs, gs->stackPointer))
;   {
;       /* Now skip instructions */
;     for (level = 1; level;)
;     {
;         /* level = # of "ifs" minus # of "endifs" */
;       switch (*insPtr++)
;       {
;         case EIF_CODE:
;           level--;
;           break;
;
;         case IF_CODE:
;           level++;
;           break;
;
;         case ELSE_CODE:
;           if (level == 1)
;             goto fnt_IF_exit;
;           break;
;       }
;     }
;fnt_IF_exit:
;     gs->insPtr = insPtr;
;   }
; }
;-----------------------------------------------------------------------;
        public @fnt_IF
        align   2

@fnt_IF proc _near

;       BX      gs
;       SI      InstPtr
;       DX      level

        sub     _LocalGS.stackPointer, 2
        mov     si, _LocalGS.stackPointer
        or      word ptr [si], 0
        jnz     short fnt_IF_exit

        mov     si, _LocalGS.insPtr
        mov     dx, 1

        even
if_loop:
        lodsb                       ;AL = opCode
        mov     ah, al
        sub     ah, PUSHB_START
        cmp     ah, PUSHW_END - PUSHB_START
        jbe     short if_push

        mov     cx, (offset ajCodeIF - offset aCodeIF)
        mov     di, offset aCodeIF
        repne scasb
        jnz     short if_loop

        mov     di, cx
        shl     di, 1
        jmp     ajCodeIF [di]

if_push:
        even
        cmp     al, PUSHW_START
        jae     short if_pushw

        shr     ax, 8
        inc     ax
        add     si, ax
        jmp     short if_loop


if_pushw:
        even
        xor     ah, ah
        sub     al, PUSHW_START - 1
        add     ax, ax
        add     si, ax
        jmp     short if_loop

if_npushb  label near
        even
        lodsb
        xor     ah, ah
        add     si, ax
        jmp     short if_loop

if_npushw  label near
        even
        lodsb
        xor     ah, ah
        add     ax, ax
        add     si, ax
        jmp     short if_loop

if_if label near
        even
        inc     dx
        jmp     short if_loop

if_else  label near
        even
        cmp     dx, 1                  ;if (level == 1)
        je      short fnt_IF_exit_save ;  goto fnt_IF_exit_save
        jmp     short if_loop

if_eif  label near
        even
        dec     dx                  ;level--
        jnz     short if_loop

fnt_IF_exit_save:
        mov     _LocalGS.insPtr, si     ;gs->insPtr = insPtr

fnt_IF_exit:
        ret

@fnt_IF endp

;---------------------------Public-Routine------------------------------;
; @fnt_MIRP                                                             ;
;									;
; Move Indirect Relative Point                                          ;
;									;
; Entry:								;
;       BX      gs                                                      ;
;									;
; Returns:								;
;       None                                                            ;
; Registers destroyed:							;
;       C convention                                                    ;
; History:								;
;  Wed 29-Aug-1990 -by-  Jean-Francois Peyroux [jeanp]                  ;
; Wrote it.								;
;-----------------------------------------------------------------------;

;---------------------------Pseudo code --------------------------------;
;static void fnt_MIRP (register fnt_LocalGraphicStateType *gs)
;{
;  register ArrayIndex ptNum;
;           ArrayIndex Pt0;
;  register F26Dot6 tmp, tmpB, tmpC, tmpProj;
;  register F26Dot6 *engine = gs->globalGS->engine;
;  register fnt_ParameterBlock *pb = &gs->globalGS->localParBlock;
;  fnt_ElementType *pCE0 = gs->CE0;
;  fnt_ElementType *pCE1 = gs->CE1;
;  unsigned opCode = (unsigned) gs->opCode;
;
;  tmp = gs->GetCVTEntry (gs, (ArrayIndex)CHECK_POP (gs, gs->stackPointer));
;  if (pb->sWCI)
;    tmp = fnt_CheckSingleWidth (tmp, gs);
;
;  ptNum = (ArrayIndex)CHECK_POP (gs, gs->stackPointer);
;  gs->Pt1 = Pt0 = gs->Pt0;
;  gs->Pt2 = ptNum;
;
;  if (BIT4 (opCode))
;    gs->Pt0 = ptNum; /* move the reference point */
;
;  if (pCE1 == gs->elements)
;  {
;    pCE1->x [ptNum] = pCE1->ox[ptNum] = pCE0->ox [Pt0] + (F26Dot6) VECTORMUL (tmp, gs->pvx);
;    pCE1->y [ptNum] = pCE1->oy[ptNum] = pCE0->oy [Pt0] + (F26Dot6) VECTORMUL (tmp, gs->pvy);
;  }
;
;  if (gs->OldProject == fnt_XProject)
;    tmpC = pCE1->ox[ptNum] - pCE0->ox[Pt0];
;  else
;    if (gs->OldProject == fnt_YProject)
;      tmpC = pCE1->oy[ptNum] - pCE0->oy[Pt0];
;    else
;      tmpC  = gs->OldProject (gs, pCE1->ox[ptNum] - pCE0->ox[Pt0], pCE1->oy[ptNum] - pCE0->o
;
;  if (gs->Project == fnt_XProject)
;    tmpProj = pCE1->x[ptNum] - pCE0->x[Pt0];
;  else
;    if (gs->Project == fnt_YProject)
;      tmpProj = pCE1->y[ptNum] - pCE0->y[Pt0];
;    else
;  tmpProj  = gs->Project (gs, pCE1->x[ptNum] - pCE0->x[Pt0], pCE1->y[ptNum] - pCE0->y[Pt0]);
;
;
;  if (pb->autoFlip)
;    if (((tmpC ^ tmp)) < 0)
;      tmp = -tmp; /* Do the auto flip */
;
;  if (BIT2 (opCode))
;  {
;    tmpB = tmp - tmpC;
;    if (tmpB < 0)
;      tmpB = -tmpB;
;    if (tmpB > pb->wTCI)
;      tmp = tmpC;
;    tmp = pb->RoundValue (tmp, engine[opCode & 0x03], gs);
;  }
;  else
;    tmp = fnt_RoundOff (tmp, engine[opCode & 0x03], 0);
;
;
;  if (BIT3 (opCode))
;  {
;    tmpB = pb->minimumDistance;
;    if (tmpC >= 0)
;    {
;      if (tmp < tmpB)
;        tmp = tmpB;
;    }
;    else
;    {
;      tmpB = -tmpB;
;      if (tmp > tmpB)
;        tmp = tmpB;
;    }
;  }
;
;  gs->MovePoint (pCE1, ptNum, tmp - tmpProj, gs);
;}
;-----------------------------------------------------------------------;

mi_gs           equ     word ptr [bp+0]
mi_opcode       equ     word ptr [bp+2]
mi_Project      equ     word ptr [bp+4]
mi_OldProject   equ     word ptr [bp+6]
mi_engine       equ     word ptr [bp+8]
mi_tmp          equ     word ptr [bp+10]
mi_tmpC         equ     word ptr [bp+12]
mi_tmpProj      equ     word ptr [bp+14]
mi_pb           equ     word ptr [bp+16]

        public @fnt_MIRP
        align   2

@fnt_MIRP proc _near

        push    bp
        sub     sp, 18
        mov     bp, sp

        xor     ah, ah
        mov     al, _LocalGS.opCode
        mov     mi_opcode, ax               ;opCode = (unsigned) gs->opCode
        mov     si, _LocalGS.globalGS
        lea     di, [si].GG.localParBlock
        mov     mi_pb, di                   ;pb = &gs->globalGS->localParBlock
        lea     ax, [si].GG.engine          ;DI == pb
        mov     mi_engine, ax               ;engine = gs->globalGS->engine
        mov     ax, _LocalGS.OldProject
        mov     mi_OldProject, ax           ;OldProject = gs->OldProject
        mov     ax, _LocalGS.Project
        mov     mi_Project, ax              ;Project = gs->Project

;  tmp = gs->GetCVTEntry (gs, (ArrayIndex)CHECK_POP (gs, gs->stackPointer));
;  if (pb->sWCI)
;    tmp = fnt_CheckSingleWidth (tmp, gs);
;
        sub     _LocalGS.stackPointer, 4
        mov     si, _LocalGS.stackPointer
        mov     ax, word ptr [si+2]         ;CHECK_POP (gs, gs->stackPointer)
        call    _LocalGS.GetCVTEntry        ;tmp = fs->GetCVTEntry (gs, ax)

        test    [di].PB.sWCI, -1
        jz      short mi_fill_CE1
        call    @fnt_CheckSingleWidth       ;  tmp = fnt_CheckSingleWidth (tmp, gs);

;  ptNum = (ArrayIndex)CHECK_POP (gs, gs->stackPointer);
;  gs->Pt1 = Pt0 = gs->Pt0;
;  gs->Pt2 = ptNum;
;
;  if (BIT4 (opCode))
;    gs->Pt0 = ptNum; /* move the reference point */
;
;  if (pCE1 == gs->elements)
;  {
;    pCE1->x [ptNum] = pCE1->ox[ptNum] = pCE0->ox [Pt0] + (F26Dot6) VECTORMUL (tmp, gs->pvx);
;    pCE1->y [ptNum] = pCE1->oy[ptNum] = pCE0->oy [Pt0] + (F26Dot6) VECTORMUL (tmp, gs->pvy);
;  }

;       SI      pCE0
;       DI      pCE1
;       CX      ptNum * 2
;       DX      pt0 * 2

mi_fill_CE1:
        mov     mi_tmp, ax                  ;save tmp
        mov     cx, word ptr [si]           ;ptNum = CHECK_POP ();
        mov     _LocalGS.Pt2, cx            ;gs->Pt2 = ptNum;
        push    cx                          ;save ptnum for MovePoint
        mov     dx, _LocalGS.Pt0            ;DX = gs->Pt0
        test    mi_opcode, 10h              ;
        jz      short mi_no_bit4            ;if (BIT4 (opCode))
        mov     _LocalGS.Pt0, cx            ;  gs->Pt0 = ptNum;

mi_no_bit4:
        shl     cx, 1                       ;CX = ptNum * 2

        mov     si, _LocalGS.CE0
        mov     di, _LocalGS.CE1
        mov     _LocalGS.Pt1, dx            ;gs->Pt1 = Pt0
        shl     dx, 1                       ;DX = gs->Pt0 * 2

        cmp     di, _LocalGS.elements
        jnz     short mi_do_oldproj

        push    _LocalGS.pvy                ;save gs->pvy
        push    dx
        mov     dx, _LocalGS.pvx            ;DX = gs->pvx
        call    @ShortFracMul               ;VECTORMUL (tmp, gs->pvx)

        pop     dx                          ;DX = gs->Pt0 * 2
        mov     bx, [si].ET.ox              ;&gs->CE0->ox
        add     bx, dx                      ;&gs->CE0->ox [Pt0]
        add     ax, word ptr [bx]           ;gs->CE0->ox [Pt0] + VECTORMUL (tmp, gs->pvx)

        mov     bx, [di].ET.ox
        add     bx, cx
        mov     word ptr [bx], ax           ;pCE1->ox = ax
        mov     bx, [di].ET.x
        add     bx, cx
        mov     word ptr [bx], ax           ;pCE1->x = ax

        mov     bx, dx
        pop     dx
        mov     ax, mi_tmp
        call    @ShortFracMul

        mov     dx, bx                      ;DX = gs->Pt0 * 2
        mov     bx, [si].ET.oy              ;&gs->CE0->oy
        add     bx, dx                      ;&gs->CE0->oy [Pt0]
        add     ax, word ptr [bx]           ;gs->CE0->oy [Pt0] + VECTORMUL (tmp, gs->pvy)

        mov     bx, [di].ET.oy
        add     bx, cx
        mov     word ptr [bx], ax           ;pCE1->oy = ax
        mov     bx, [di].ET.y
        add     bx, cx
        mov     word ptr [bx], ax           ;pCE1->y = ax

;  if (gs->OldProject == fnt_XProject)
;    tmpC = pCE1->ox[ptNum] - pCE0->ox[Pt0];
;  else
;    if (gs->OldProject == fnt_YProject)
;      tmpC = pCE1->oy[ptNum] - pCE0->oy[Pt0];
;    else
;      tmpC  = gs->OldProject (gs, pCE1->ox[ptNum] - pCE0->ox[Pt0], pCE1->oy[ptNum] - pCE0->o

mi_do_oldproj:
        mov     ax, mi_OldProject
        cmp     ax, offset @fnt_XProject
        jz      short mi_OldProj_X
        cmp     ax, offset @fnt_YProject
        jnz     short mi_OldProj_XY

        mov     bx, [di].ET.oy
        add     bx, cx
        mov     ax, word ptr [bx]           ;pCE1->oy[ptNum]
        mov     bx, [si].ET.oy
        add     bx, dx
        sub     ax, word ptr [bx]           ;pCE1->oy[ptNum] - pCE0->oy[Pt0]
        jmp     short mi_do_project

        even
mi_OldProj_X:
        mov     bx, [di].ET.ox
        add     bx, cx
        mov     ax, word ptr [bx]           ;pCE1->ox[ptNum]
        mov     bx, [si].ET.ox
        add     bx, dx
        sub     ax, word ptr [bx]           ;pCE1->ox[ptNum] - pCE0->ox[Pt0]
        jmp     short mi_do_project

        even
mi_OldProj_XY:
        push    cx
        push    dx
        mov     bx, [di].ET.ox
        add     bx, cx
        mov     ax, word ptr [bx]           ;pCE1->ox[ptNum]
        mov     bx, [si].ET.ox
        add     bx, dx
        sub     ax, word ptr [bx]           ;pCE1->ox[ptNum] - pCE0->ox[Pt0]
        push    ax
        mov     bx, [di].ET.oy
        add     bx, cx
        mov     ax, word ptr [bx]           ;pCE1->oy[ptNum]
        mov     bx, [si].ET.oy
        add     bx, dx
        sub     ax, word ptr [bx]           ;pCE1->oy[ptNum] - pCE0->oy[Pt0]
        mov     dx, ax
        pop     ax
        call    mi_OldProject
        pop     dx
        pop     cx

;  if (gs->Project == fnt_XProject)
;    tmpProj = pCE1->x[ptNum] - pCE0->x[Pt0];
;  else
;    if (gs->Project == fnt_YProject)
;      tmpProj = pCE1->y[ptNum] - pCE0->y[Pt0];
;    else
;  tmpProj  = gs->Project (gs, pCE1->x[ptNum] - pCE0->x[Pt0], pCE1->y[ptNum] - pCE0->y[Pt0]);

        even
mi_do_project:
        mov     mi_tmpC, ax

        mov     ax, mi_Project
        cmp     ax, offset @fnt_XProject
        jz      short mi_Proj_X
        cmp     ax, offset @fnt_YProject
        jnz     short mi_Proj_XY

        mov     bx, [di].ET.y
        add     bx, cx
        mov     ax, word ptr [bx]           ;pCE1->y[ptNum]
        mov     bx, [si].ET.y
        add     bx, dx
        sub     ax, word ptr [bx]           ;pCE1->y[ptNum] - pCE0->y[Pt0]
        jmp     short mi_autoflip

        even
mi_Proj_X:
        mov     bx, [di].ET.x
        add     bx, cx
        mov     ax, word ptr [bx]           ;pCE1->x[ptNum]
        mov     bx, [si].ET.x
        add     bx, dx
        sub     ax, word ptr [bx]           ;pCE1->x[ptNum] - pCE0->x[Pt0]
        jmp     short mi_autoflip

        even
mi_Proj_XY:
        mov     bx, [di].ET.x
        add     bx, cx
        mov     ax, word ptr [bx]           ;pCE1->x[ptNum]
        mov     bx, [si].ET.x
        add     bx, dx
        sub     ax, word ptr [bx]           ;pCE1->x[ptNum] - pCE0->x[Pt0]
        push    ax
        mov     bx, [di].ET.y
        add     bx, cx
        mov     ax, word ptr [bx]           ;pCE1->y[ptNum]
        mov     bx, [si].ET.y
        add     bx, dx
        sub     ax, word ptr [bx]           ;pCE1->y[ptNum] - pCE0->y[Pt0]
        mov     dx, ax
        pop     ax
        call    mi_Project

        even

;  if (pb->autoFlip)
;    if (((tmpC ^ tmp)) < 0)
;      tmp = -tmp; /* Do the auto flip */

;       SI      pb
;       DI      pCE1
;       AX      tmp
;       DX      tmpC
;       CX      tmpB

mi_autoflip:
        mov     mi_tmpProj, ax

        mov     ax, mi_tmp
        mov     dx, mi_tmpC
        mov     si, mi_pb
        test    [si].PB.autoFlip, -1
        jz      short mi_bit2

        mov     cx, ax
        xor     cx, dx
        jns     short mi_bit2
        neg     ax

;
;  if (BIT2 (opCode))
;  {
;    tmpB = tmp - tmpC;
;    if (tmpB < 0)
;      tmpB = -tmpB;
;    if (tmpB > pb->wTCI)
;      tmp = tmpC;
;    tmp = pb->RoundValue (tmp, engine[opCode & 0x03], gs);
;  }
;  else
;    tmp = fnt_RoundOff (tmp, engine[opCode & 0x03], 0);

mi_bit2:
        mov     bx, mi_opcode
        mov     cx, bx
        and     bx, 3
        shl     bx, 1
        add     bx, mi_engine
        test    cx, 4
        lea     cx, @fnt_RoundOff
        jz      short mi_bit3

        mov     cx, ax
        sub     cx, dx
        jns     short mi_bit2_wTCI
        neg     cx

mi_bit2_wTCI:
        cmp     cx, [si].PB.wTCI
        jle     short mi_bit2_RoundValue
        mov     ax, dx
mi_bit2_RoundValue:
        mov     cx, [si].PB.RoundValue

mi_bit3:
        push    dx
        mov     dx, word ptr [bx]
        call    cx
        pop     dx

;
;
;  if (BIT3 (opCode))
;  {
;    tmpB = pb->minimumDistance;
;    if (tmpC >= 0)
;    {
;      if (tmp < tmpB)
;        tmp = tmpB;
;    }
;    else
;    {
;      tmpB = -tmpB;
;      if (tmp > tmpB)
;        tmp = tmpB;
;    }
;  }

        test    mi_opcode, 8
        jz      short mi_move_point
        mov     cx, [si].PB.minimumDistance ;tmpB = pb->minimumDistance
        test    dx, dx
        js      short mi_bit3_2             ;if (tmpC >= 0)
        cmp     ax, cx                      ;if (tmp < tmpB)
        jge     short mi_move_point
        mov     ax, cx
        jmp     short mi_move_point

mi_bit3_2:
        neg     cx
        cmp     cx, ax
        jge     short mi_move_point
        mov     ax, cx

;  gs->MovePoint (pCE1, ptNum, tmp - tmpProj, gs);

mi_move_point:
        mov     bx, di                      ;pCE1
        sub     ax, mi_tmpProj
        mov     dx, ax                      ;tmp - tmpProj
        pop     ax                          ;ptNum
        call    _LocalGS.MovePoint          ;gs->MovePoint (pCE1, ptNum, tmp - tmpProj)

        add     sp, 18
        pop     bp
        ret

@fnt_MIRP endp

;_INTERPRETER ends

endif  ;DEBUG
SEG_TEXT_NAME ends

endif

        end

