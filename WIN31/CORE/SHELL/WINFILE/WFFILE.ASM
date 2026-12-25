;****************************************************************************
;*									    *
;*  WFFILE.ASM -							    *
;*									    *
;*	File Copy Utility Routines					    *
;*									    *
;****************************************************************************

include cmacros.inc
include windows.inc

externFP DOS3Call

;*--------------------------------------------------------------------------*

createSeg _%SEGNAME, %SEGNAME, WORD, PUBLIC, CODE

sBegin %SEGNAME

assumes cs,%SEGNAME
assumes ds,DATA


;*--------------------------------------------------------------------------*
;*									    *
;*  IsSerialDevice() -							    *
;*									    *
;*--------------------------------------------------------------------------*

; Determines if a handle is a serial or block device file

cProc IsSerialDevice,  <PUBLIC,NEAR>

parmW	hFile

cBegin
	    mov     ax,4400h	    ; IOCTL
	    mov     bx,hFile	    ; Get Device Information about handle
	    cCall   DOS3Call
	    jnc     ISDNoErr
	    sub     ax,ax	    ; If error, assume false
ISDNoErr:
	    and     ax,0080h	    ; Extract the character/block bit
cEnd



;*--------------------------------------------------------------------------*
;*									    *
;*  MKDir() -								    *
;*									    *
;*--------------------------------------------------------------------------*

;   Creates a subdirectory

cProc MKDir, <FAR, PUBLIC>

parmW	pName

cBegin
	    mov     dx,pName
	    mov     ah,39h
	    cCall   DOS3Call
	    jc	    md_exit
	    sub     ax,ax		; Return 0 for success
md_exit:
cEnd


;*--------------------------------------------------------------------------*
;*									    *
;*  RMDir() -								    *
;*									    *
;*--------------------------------------------------------------------------*

;   Removes a subdirectory

cProc RMDir, <FAR, PUBLIC>

parmW	pName

cBegin
	    mov     dx,pName
	    mov     ah,3Ah
	    cCall   DOS3Call
	    jc	    rd_exit
	    sub     ax,ax
rd_exit:
cEnd

sEnd

end
