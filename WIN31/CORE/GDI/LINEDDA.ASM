        Title   LineDDA
        %out    LineDDA
	page	,132
;----------------------------Module-Header------------------------------;
; Module Name: linedda.asm
;
;   !!! The DDA in the driver for line drawing has been changed to adopt
;        what is done in PM. The calculations for the initial error and the
;	 error increment are different, but I think the net result is still
;	 the same (ie, the two DDA would elect the same set of points given
;	 identical start and end points). However if this is not so, then
;	 the DDA in GDI must be changed to match the driver's DDA
;
;    	 Amit Chatterjee [amitc] Tue Apr-25-1989.
;
; 
; Created:
; Author:
;
; Copyright (c) 1985, 1986, 1987  Microsoft Corporation
;
; A general description of how the module is used goes here.
;
; Additional information such as restrictions, limitations, or special
; algorithms used if they are externally visible or effect proper use
; of the module.
;-----------------------------------------------------------------------;

        .xlist
        include cmacros.inc
        include gdimacro.inc
        include gditype.inc
        .list


createSeg _PIXDDA,nres,byte,public,CODE
sBegin  nres
assumes cs,nres

;--------------------------Public-Routine-------------------------------;
; INTEGER FAR lineDDA(short,short,short,short,INTEGER,LPCLIENTDATA)
; short        x1;
; short        y1;
; short        x2;
; short        y2;
; INTEGER      Fn;
; LPCLIENTDATA lpClientData;
;
; Concise paragraph describing function and arguments
; much like spec entry.
;
; Warnings:
;
; Effects:
;
; History:
;  Wed 21-Jan-1987 14:48:14	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc	ILineDDA,<FAR,PUBLIC,LOADDS>

cBegin  nogen

        xor     dx,dx                   ;0 indicates normal error term
        jmpnext

cEnd    nogen
page

;--------------------------Public-Routine-------------------------------;
; INTEGER FAR StretchDDA(short,short,short,short,INTEGER,LPCLIENTDATA)
; short        x1;
; short        y1;
; short        x2;
; short        y2;
; INTEGER      Fn;
; LPCLIENTDATA lpClientData;
;
; Concise paragraph describing function and arguments
; much like spec entry.
;
; Warnings:
;
; Effects:
;
; History:
;  Wed 21-Jan-1987 14:48:14	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc   StretchDDA,<FAR,PUBLIC>

cBegin  nogen

	mov	dl,1	    ;1 indicates use error term for stretchblt.
        jmpnext stop
        errn$   InnerLineDDA

cEnd    nogen
page

;--------------------------Public-Routine-------------------------------;
; INTEGER FAR InnerLineDDA(short,short,short,short,INTEGER,LPCLIENTDATA)
; short        x1;
; short        y1;
; short        x2;
; short        y2;
; INTEGER      Fn;
; LPCLIENTDATA lpClientData;
;
; Concise paragraph describing function and arguments
; much like spec entry.
;
; Warnings:
;
; Effects:
;
; History:
;  Wed 21-Jan-1987 14:48:14	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc	InnerLineDDA,<FAR,PUBLIC>,<si,di,ds>

        parmw   x1                      ;Starting (x,y) coordinate
        parmw   y1
        parmw   x2                      ;Ending (x,y) coordinate
        parmw   y2
        parmd   Fn                      ;Callback function
        parmd   lpClientData            ;Callback data

        localw  deltax
        localw  xinc
        localw  deltay
        localw  yinc

cBegin  lineDDA

;
; NOTE NOTE NOTE!!!!
;
; This entire routine assumes that DS and ES are NOT USED, so that we
; may set them up to something other than GDI'S DS at the beginning of
; the function.  We do this to prevent apps from accidentally diddling
; GDI's DS.  It's faster to do this setup once outside the loops than
; it is to do it in the loop.
;
	mov	ax,ss
	mov	ds,ax			;Set these to SS to ensure that
	mov	es,ax			;  no one diddles GDI's DS.
assumes ds,NOTHING
assumes es,NOTHING

        mov     ax,x2                   ;Assume x2>x1
        mov     bx,x1
        mov     cx,1                    ;increasing x
        sub     ax,bx
        jge     dda1                    ;Increasing x
        neg     ax                      ;x2<x1
        neg     cx                      ;decreasing x
dda1:
        mov     deltax,ax
        mov     xinc,cx

        mov     ax,y2                   ;Assume y2>y1
        mov     bx,y1
        mov     cx,1                    ;increasing y
        sub     ax,bx
        jge     dda2                    ;Increasing y
        neg     ax                      ;y2<y1
        neg     cx                      ;decreasing y
        jmp     dda3                    ;match DDA in OEM code

dda2:
        mov     deltay,ax
        mov     yinc,cx

        mov     ax,deltay
        mov     bx,deltax
        cmp     ax,bx
        jl      AxMajor                 ;Vector is x major vector

;       Process an ascending Y-major vector.

AyMajor:
        mov     di,dx                   ; set initial running remainder
        mov     dx,ax                   ; if regular linedda call
        or      di,di                   ;       error = deltay/2
        jz      AyM1                    ; else (stretch)
        add     dx,dx                   ;       error = deltay - deltax/2
        sub     dx,bx

AyM1:
        sar     dx,1

        mov     si,x1                   ;Set starting point
        mov     di,y1
        mov     cx,deltay               ;Set loop count
        jcxz    AyMajorLoop2            ;No points!

AyMajorLoop:
	save	<cx,dx>
        cCall   fn,<si,di,lpClientData>,NoUnderscore

        add     di,yInc                 ;Step major axis
        sub     dx,deltax               ;Subtract minor axis delta
        jge     AyMajorLoop1            ;Don't step minor axis
        add     dx,deltaY               ;Add back major axis
        add     si,xinc                 ;  and step minor axis

AyMajorLoop1:
        loop    AyMajorLoop

AyMajorLoop2:
        jmp     ddaExit


;       Process an ascending X-major vector.

AxMajor:
        mov     di,dx                   ; set initial running remainder
        mov     dx,bx                   ; if regular linedda call
        or      di,di                   ;       error = deltax/2
        je      AxM1                    ; else (stretch)
        add     dx,dx                   ;       error = deltax - deltay/2
        sub     dx,ax

AxM1:
        sar     dx,1

        mov     si,x1                   ;Set starting point
        mov     di,y1
        mov     cx,deltax               ;Set loop count
        jcxz    AxMajorLoop2            ;No points!

AxMajorLoop:
	xor	ax,ax
	mov	es,ax

	save	<cx,dx>
        cCall   fn,<si,di,lpClientData>,NoUnderscore

        add     si,xInc                 ;Step major axis
        sub     dx,deltay               ;Subtract minor axis delt
        jge     AxMajorLoop1            ;Don't step minor axis
        add     dx,deltax               ;Add back major axis
        add     di,yinc                 ;  and step minor axis

AxMajorLoop1:
        loop    AxMajorLoop

AxMajorLoop2:
        jmp     ddaExit

dda3:
        mov     deltay,ax
        mov     yinc,cx

        mov     ax,deltay
        mov     bx,deltax
        cmp     ax,bx
        jl      DxMajor                 ;Vector is x major vector

;       Process an decending Y-major vector.

DyMajor:
        mov     di,dx                   ; set initial running remainder
        mov     dx,ax                   ; if regular linedda call
        or      di,di                   ;       error = deltay/2
        jz      DyM1                    ; else (stretch)
        add     dx,dx                   ;       error = deltay - deltax/2
        sub     dx,bx

DyM1:
        inc     dx
        sar     dx,1

        mov     si,x1                   ;Set starting point
        mov     di,y1
        mov     cx,deltay               ;Set loop count
        jcxz    DyMajorLoop2            ;No points!

DyMajorLoop:
	xor	ax,ax
	mov	es,ax

        save    <cx,dx>
        cCall   fn,<si,di,lpClientData>,NoUnderscore

        add     di,yInc                 ;Step major axis
        sub     dx,deltax               ;Subtract minor axis delta
        jg      DyMajorLoop1            ;Don't step minor axis
        add     dx,deltaY               ;Add back major axis
        add     si,xinc                 ;  and step minor axis

DyMajorLoop1:
        loop    DyMajorLoop

DyMajorLoop2:
        jmp     ddaExit


;       Process an decending X-major vector.

DxMajor:
        mov     di,dx                   ; set initial running remainder
        mov     dx,bx                   ; if regular linedda call
        or      di,di                   ;       error = deltax/2
        je      DxM1                    ; else (stretch)
        add     dx,dx                   ;       error = deltax - deltay/2
        sub     dx,ax

DxM1:
        inc     dx
        sar     dx,1

        mov     si,x1                   ;Set starting point
        mov     di,y1
        mov     cx,deltax               ;Set loop count
        jcxz    DxMajorLoop2            ;No points!

DxMajorLoop:
        save    <cx,dx>
        cCall   fn,<si,di,lpClientData>,NoUnderscore

        add     si,xInc                 ;Step major axis
        sub     dx,deltay               ;Subtract minor axis delt
        jg      DxMajorLoop1            ;Don't step minor axis
        add     dx,deltax               ;Add back major axis
        add     di,yinc                 ;  and step minor axis

DxMajorLoop1:
        loop    DxMajorLoop

DxMajorLoop2:
;       jmp     ddaExit


ddaExit:

assumes ds,DATA
cEnd    lineDDA


sEnd    nres
end

