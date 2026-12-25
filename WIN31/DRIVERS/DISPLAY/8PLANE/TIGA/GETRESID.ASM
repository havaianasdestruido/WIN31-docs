;------------------------------------------------------------------------;
;  MS-Windows Driver      Copyright (c) 1988,1991 Texas Instruments, Inc ;
;------------------------------------------------------------------------;
;  FILE: GETRESID.ASM                                                    ;
;                                                                        ;
;  This module contains functions associated with multiple resources     ;
;  supported in a single driver. The following routines are defined      ;
;  here:                                                                 ;
;                                                                        ;
;  GetDriverResourceID() - Map resource ID                               ;
;                                                                        ;
;------------------------------------------------------------------------;
;  01/29/91 - Stub written - J.G.Littleton                               ;
;  03/06/91 - perform the mapping of resources - J.Ort                   ;
;  03/08/91 - Cleanup/Name changes - JGL                                 ;
;  03/15/91 - map config id by psize and not res - J. Ort                ;
;  04/02/91 - removed int1 - JGL                                         ;
;  04/05/91 - Win 3.1 change to map fonts by profile string - J.ORT      ;
;  05/03/91 - Config res. mapped by font type - J. Ort                   ;
;  05/09/91 - New font mapping - J. Ort                                  ;
;  09/26/91 - Added trace entry/break conditionals - JGL                 ;
;------------------------------------------------------------------------;
break_wdeb386   equ     0
;
OCR_ICOCUR      equ     32647
.xlist
    include cmacros.inc
    include debug.inc
    include externs.inc
.list

sBegin      Code
assumes     cs,Code
assumes     ds,Data

;------------------------------------------------------------------------;
;  GetDriverResourceID() - This function is called by Windows before an  ;
;  Icon, Cursor, bitmap, or OEMBIN resource is loaded from the display   ;
;  driver. This gives us a chance to map the given resource ID onto      ;
;  another resource ID and return it.                                    ;
;                                                                        ;
;  Parameters:                                                           ;
;      iResID - INT Id of the requested resource                         ;
;   lpResType - LPSTR Pointer to the requested resource type. If the     ;
;               HIWORD is NULL, then the LOWORD contins the resource ID. ;
;                                                                        ;
;  Return Value:                                                         ;
;       The return value indicates a resource ID which is the result of  ;
;       the mapping done by this function.                               ;
;                                                                        ;
;  Discussion:                                                           ;
;       - This function is exported with an ordinal reference of 450     ;
;       - If no mapping is done, the value passed in 'iResID' must       ;
;         be returned.                                                   ;
;       - The type of the resource returned by this function must be     ;
;         the same type as that passed to it.                            ;
;                                                                        ;
;------------------------------------------------------------------------;
cProc   GetDriverResourceID,<FAR,PUBLIC,WIN,PASCAL>,<si,di>
        parmW   iResID
        parmD   lpResType
cBegin
if      trace_entries
        push    ax
        mov     ax,0e00h+techar_getresid
        int     10h
        pop     ax
endif
if      break_wdeb386
        int     1
endif
        mov     al,ePSize               ;move in bpp
        cmp     al, 1                   ;see if monochrome
        je      ismono                  ;set up monochrome resources
        mov	ax,iResID
	cmp	ax,1
	je	configmap
        cmp     ax,3
        je      hiclr
        cmp     ax,2
        je      notmono
        cmp     ax,OCR_ICOCUR
        jle     hiclr
notmono:
        xor     ax,ax
        mov     ax,eFontSize
        or      ax,ax
        jz      hiclr
        mov     ax, iResID
        cmp     ax,2
        jle     lrspec
        sub     ax, 1000
        jmp     idexit
lrspec: add     ax,10
        jmp     idexit
ismono:
        mov     ax, iResID
        cmp     ax,2
        jle     mnspec
        cmp     ax,OCR_ICOCUR
        jle     hiclr
        sub     ax, 2000
        jmp     idexit
mnspec: add     ax,20
        jmp     idexit
configmap:
	mov	al,ePSize
	cmp	al,4
	jg	hiconf
	mov	ax,eFontSize
        or      ax,ax
        jz      hi16clr
        mov     ax, iResID
	add	ax,10
	jmp	idexit
hi16clr:
        mov     ax, iResID
	add	ax,40
	jmp	idexit
hiconf: 
	mov	ax,eFontSize
        or      ax,ax
	jz	hiclr
        mov     ax, iResID
	add	ax,30
	jmp	idexit
hiclr:
        mov     ax,iResID
idexit:
        xor     dx,dx
if      trace_entries
        push    ax
        mov     ax,0e00h+techar_exit
        int     10h
        pop     ax
endif
cEnd
sEnd    Code
end
