        Title   Get Stuff From The DC
        %out    getstuff
	page	,132
;----------------------------Module-Header------------------------------;
; Module Name: getstuff.asm
;
; Get stuff from the display context.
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
        include gdiobj.inc
        include gditype.inc
        include gdidc.inc
        include gpfix.inc
        .list

sBegin  code
assumes cs,code
assumes ds,data

;--------------------------Public-Routine-------------------------------;
; short FAR PASCAL GetCurLogFont(HDC)
; HDC hDC;
;
; Get the current logical font. Return it in AX.  
;
; this is added for USER guys.
;
; Warnings:
;
; Effects:
;
; History:
;  Tue 20-Jan-1987 10:36:17	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;
cProc	GetCurLogFont,<FAR,PUBLIC,EXPORTED>

	ParmW	hDC

cBegin
	mov	bx,hDC
	LMHtoP	bx
	mov	ax,[bx].hLFont
cEnd

;--------------------------Public-Routine-------------------------------;
; short FAR PASCAL GetClipRgn(HDC)
; HDC hDC;
;
; Get the current clip region. Return it in AX.
;
; Warnings:
;
; Effects:
;
; History:
;  Tue 20-Jan-1987 10:36:17	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc   GetClipRgn,<FAR,PUBLIC,EXPORTED>

;       parmw   hDC

cBegin  nogen

        mov     cl,hClipRgn             ;--> what we want
	jmpnext

cEnd    nogen

;--------------------------Public-Routine-------------------------------;
; short FAR PASCAL GetROP2(HDC)
; HDC hDC;
;
; Get current ROP2 value and return it in AX.
;
; Warnings:
;
; Effects:
;
; History:
;  Tue 20-Jan-1987 10:36:17	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProcVDO GetROP2,<FAR,PUBLIC,LOADDS>

;        parmw   hDC

cBegin  <nogen>

        mov     cl,phDrwMode.Rop2       ;--> what we want
        jmpnext

cEnd    <nogen>

;--------------------------Public-Routine-------------------------------;
; short FAR PASCAL GetTextAlign(HDC)
; HDC hDC;
;
; Get text alignment value and return it in AX.
;
; Warnings:
;
; Effects:
;
; History:
;  Tue 20-Jan-1987 10:36:17	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProcVDO GetTextAlign,<FAR,PUBLIC,LOADDS>

;        parmw   hDC

cBegin  <nogen>

        mov     cl,dcTextAlign          ;--> what we want
        jmpnext

cEnd    <nogen>

;--------------------------Public-Routine-------------------------------;
; short FAR PASCAL GetPolyFillMode(HDC)
; HDC hDC;
;
; Get current PolyFillMode and return it in AX.
;
; Warnings:
;
; Effects:
;
; History:
;  Tue 20-Jan-1987 10:36:17	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProcVDO GetPolyFillMode,<FAR,PUBLIC,LOADDS>

;        parmw   hDC

cBegin  <nogen>

        mov     cl,PolyFillMode         ;--> what we want
        jmpnext

cEnd    <nogen>

;--------------------------Public-Routine-------------------------------;
; short FAR PASCAL GetStrecthBltMode(HDC)
; HDC hDC;
;
; Concise paragraph describing function and arguments
; much like spec entry.
;
; Warnings:
;
; Effects:
;
; History:
;  Tue 20-Jan-1987 10:36:17	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProcVDO GetStretchBltMode,<FAR,PUBLIC,LOADDS>

;        parmw   hDC

cBegin  <nogen>

        mov     cl,StretchBltMode       ;--> what we want
        jmpnext

cEnd    <nogen>

;--------------------------Public-Routine-------------------------------;
; short FAR PASCAL GetMapMode(HDC)
; HDC hDC;
;
; Get current MapMode and return it in AX.
;
; Warnings:
;
; Effects:
;
; History:
;  Tue 20-Jan-1987 10:36:17	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProcVDO GetMapMode,<FAR,PUBLIC,LOADDS>

;        parmw   hDC

cBegin  <nogen>

        mov     cl,MapMode              ;--> what we want
        jmpnext

cEnd    <nogen>

;--------------------------Public-Routine-------------------------------;
; short FAR PASCAL GetBkMode(HDC)
; HDC hDC;
;
; Get current background mode and return it in AX.
;
; Warnings:
;
; Effects:
;
; History:
;  Tue 20-Jan-1987 10:36:17	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProcVDO GetBkMode,<FAR,PUBLIC,LOADDS>

;        parmw   hDC

cBegin  <nogen>

        mov     cl,phDrwMode.bkMode     ;--> what we want
        jmpnext

cEnd    <nogen>

;--------------------------Public-Routine-------------------------------;
; short FAR PASCAL GetRelAbs(HDC)
; HDC hDC;
;
; Get current relative/absolute mode and return it in AX.
;
; Warnings:
;
; Effects:
;
; History:
;  Tue 20-Jan-1987 10:36:17	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc   GetRelAbs,<FAR,PUBLIC>

;        parmw   hDC

cBegin  <nogen>

        mov     cl,RelAbsMode           ;--> what we want
        jmpnext

cEnd    <nogen>

;--------------------------Public-Routine-------------------------------;
; DWORD FAR PASCAL GetWindowOrg(HDC)
; HDC hDC;
;
; Get current window origin and return WindowX in AX and WindowY in DX.
;
; Warnings:
;
; Effects:
;
; History:
;  Tue 20-Jan-1987 10:36:17	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProcVDO GetWindowOrg,<FAR,PUBLIC,LOADDS>

;        parmw   hDC

cBegin  <nogen>

        mov     cl,WindowOrgX          ;--> what we want
        jmpnext

        errnz   WindowOrgY-WindowOrgX-2

cEnd    <nogen>

;--------------------------Public-Routine-------------------------------;
; DWORD FAR PASCAL GetViewPortOrg(HDC)
; HDC hDC;
;
; Get current viewport origin and return Current ViewportX in AX
; and Current ViewportY in DX.
;
; Warnings:
;
; Effects:
;
; History:
;  Tue 20-Jan-1987 10:36:17	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProcVDO GetViewportOrg,<FAR,PUBLIC,LOADDS>

;        parmw   hDC

cBegin  <nogen>

        mov     cl,UserVptOrgX          ;--> what we want
        jmpnext

        errnz   UserVptOrgY-UserVptOrgX-2

cEnd    <nogen>

;--------------------------Public-Routine-------------------------------;
; DWORD FAR PASCAL GetWindowExt(HDC)
; HDC hDC;
;
; Get current window extents and return X extent in AX and
; Y extent in DX.
;
; Warnings:
;
; Effects:
;
; History:
;  Tue 20-Jan-1987 10:36:17	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProcVDO GetWindowExt,<FAR,PUBLIC,LOADDS>

;        parmw   hDC

cBegin  <nogen>

        mov     cl,WindowExtX           ;--> what we want
        jmpnext

        errnz   WindowExtY-WindowExtX-2

cEnd    <nogen>

;--------------------------Public-Routine-------------------------------;
; DWORD FAR PASCAL GetViewportExt(HDC)
; HDC hDC;
;
; Get current viewport extents and return X extent in AX and
; Y extent in DX.
;
; Warnings:
;
; Effects:
;
; History:
;  Tue 20-Jan-1987 10:36:17	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProcVDO GetViewportExt,<FAR,PUBLIC,LOADDS>

;        parmw   hDC

cBegin  <nogen>

        mov     cl,ViewportExtX           ;--> what we want
        jmpnext

        errnz   ViewportExtY-ViewportExtX-2

cEnd    <nogen>

;--------------------------Public-Routine-------------------------------;
; DWORD FAR PASCAL GetDCOrg(HDC)
; HDC hDC;
;
; Get current DC origin and return Current DCOrgX in AX and
; Current DCOrgY in DX.
;
; Warnings:
;
; Effects:
;
; History:
;  Tue 20-Jan-1987 10:36:17	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProcVDO GetDCOrg,<FAR,PUBLIC,LOADDS>

;        parmw   hDC

cBegin  <nogen>

        mov     cl,DCOrgX               ;--> what we want
        jmpnext

        errnz   DCOrgY-DCOrgX-2

cEnd    <nogen>

;--------------------------Public-Routine-------------------------------;
; DWORD FAR PASCAL GetCurrentPosition(HDC)
; HDC hDC;
;
; Get current logical position and return the X coordinate in AX
; and the Y coordinate in DX.
;
; Warnings:
;
; Effects:
;
; History:
;  Tue 20-Jan-1987 10:36:17	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProcVDO GetCurrentPosition,<FAR,PUBLIC,LOADDS>

;        parmw   hDC

cBegin  <nogen>

        mov     cl,LCurPosX             ;--> what we want
        jmpnext
        errnz   LCurPosY-LCurPosX-2

cEnd    <nogen>

;--------------------------Public-Routine-------------------------------;
; DWORD FAR PASCAL GetBrushOrg(HDC)
; HDC hDC;
;
; Get current brush origin and return Current BrushOrgX in AX
; and Current BrushOrgY in DX.
;
; Warnings:
;
; Effects:
;
; History:
;  Tue 20-Jan-1987 10:36:17	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProcVDO GetBrushOrg,<FAR,PUBLIC,LOADDS>

;        parmw   hDC

cBegin  <nogen>

        mov     cl,BrushOrgX               ;--> what we want
        jmpnext

        errnz   BrushOrgY-BrushOrgX-2

cEnd    <nogen>

;--------------------------Public-Routine-------------------------------;
; DWORD FAR PASCAL GetBkColor(HDC)
; HDC hDC;
;
; Return the logical background color in DX:AX.
;
; Warnings:
;
; Effects:
;
; History:
;  Tue 20-Jan-1987 10:36:17	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProcVDO GetBkColor,<FAR,PUBLIC,LOADDS>

;        parmw   hDC

cBegin  nogen

        mov     cl,phDrwMode.LBkColor   ;--> what we want
        jmpnext

cEnd    nogen

;--------------------------Public-Routine-------------------------------;
; DWORD FAR PASCAL GetTextColor(HDC)
; HDC hDC;
;
; Get logical text color and return it in DX:AX.
;
; Warnings:
;
; Effects:
;
; History:
;  Tue 20-Jan-1987 10:36:17	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProcVDO GetTextColor,<FAR,PUBLIC,LOADDS>

;        parmw   hDC

cBegin  nogen

        mov     cl,phDrwMode.LTextColor ;--> what we want

        jmpnext stop                    ;End fall through chain
        errn$   GSV                     ;Must follow

cEnd    nogen

;--------------------------Public-Routine-------------------------------;
; DWORD FAR PASCAL GSV(HDC)
; HDC hDC;
;
; The double word at the given offset is returned to the caller.
; Note that if the caller is expecting a word instead of a double
; word, then he'll be ignoring dx anyway, so all word returns can
; just grab the following word and stuff it into dx without any
; problem.
;
; Warnings:
;
; Effects:
;
; History:
;  Tue 20-Jan-1987 10:36:17	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc	GSV,<FAR,PUBLIC,LOADDS>
        parmw   hDC
cBegin
beg_fault_trap  gsv_trap
        mov     bx,hDC
        LMHtoP  bx

        mov     ax,[bx].ilObjType       ;Validate the DC handle
        and     ax,NOT OBJ_FLAGS
        cmp     ax,OBJ_DC
        jb      error_exitGSV
        cmp     ax,OBJ_METADC
        ja      error_exitGSV

	VNotifyPtr? bx,hDC

        xor     ch,ch                   ;Add offset to desired word
        add     bx,cx
        mov     ax,word ptr [bx]        ;Get least significant part
        mov     dx,word ptr 2[bx]       ;Get most  significant part
exitGSV:
end_fault_trap

cEnd

gsv_trap:
        fault_fix_stack
error_exitGSV:
        xor     ax,ax                   ; return 0L
        cwd
        jmp     exitGSV

sEnd    code
end
