
        page    ,132
        title   access - determine file accessibility
;***
;access.asm - determine file accessibility
;
;       Copyright (c) 1987-1988, Microsoft Corporation.  All rights reserved.
;
;Purpose:
;       defines access() - determine if file is accessible
;
;Revision History:
;
;*******************************************************************************

include version.inc
.xlist
include cmacros.inc
include msdos.inc
include errno.inc               ; errno.h  equiv.
.list


extrn   __dosret0:near

sBegin  code

        assumes cs,code
        assumes ds,data

page
;***
;int access(path,amode) - determine if file is accessible
;
;Purpose:
;       Determines if specified file exists and can be accessed with
;       given mode.
;
;Entry:
;       char *path -    path mame of file
;       int amode -     access mode (0 = exists only, 2 = write, 4 = read,
;                       6 = read/write)
;
;Exit:
;       returns 0 if successful
;       returns -1 and sets errno if unsuccessful
;
;Uses:
;
;Exceptions:
;
;*******************************************************************************

extrn DOS3Call : far     ; Win 3.0 interface to dos calls, supported by WLO

cProc   _laccess,<PUBLIC>,<>

        parmdp  path
        parmw   amode

cBegin

if      sizeD
        push    ds
        lds     dx,path         ; get path name
else
        mov     dx,path         ; get path name
endif

        mov     ax,DOS_filemode shl 8 + 0 ; get attributes
        ;;callos
        cCall   DOS3Call

if      sizeD
        pop     ds
endif

        jc      accessret       ; no file/path

        test    byte ptr (amode),2 ; write permission requested?
        jz      accessret       ;   no - indicate found file

        test    cl,A_ro         ; check for read-only file attr
        jz      accessret       ;   no - indicate found file

        mov     ax,EACCES shl 8 + 0 ; set up access error
        stc

accessret:
        jmp     __dosret0       ; return 0 if no error

cEnd    nogen


        ;************************************************************;
        ;                                                            ;
        ;         Function 59H: Get Extended Error Information       ;
        ;                                                            ;
        ;         WORD WExtendedError(qwErr,qbClass,qbAction,qbLocus);
        ;             QW qwErr;                                      ;
        ;             QB qbClass, qbAction, qbLocus;                 ;
        ;                                                            ;
        ;         Return value is same as *qwErr.                    ;
        ;                                                            ;
        ;************************************************************;
; from the MS-DOS encyclopedia

cProc   WExtendedError,PUBLIC,<ds,si,di>
parmDP  perr
parmDP  pclass
parmDP  paction
parmDP  plocus
cBegin
        push    ds              ; Save DS.
        xor     bx,bx
        mov     ah,59h          ; Set function code.
        ;;int     21h             ; Request error info from MS-DOS.
        cCall   DOS3Call
        pop     ds              ; Restore DS.
	lds	si,perr		; loadDP  ds,si,perr   ;Get pointer to err.
        mov     [si],ax         ; Store err.
	lds	si, pclass	; loadDP  ds,si,pclass ;Get pointer to class.
        mov     [si],bh         ; Store class.
	lds	si,paction	; loadDP  ds,si,paction;Get pointer to action.
        mov     [si],bl         ; Store action.
        lds	si,plocus	;loadDP  ds,si,plocus  ; Get pointer to locus.
        mov     [si],ch         ; Store locus.
cEnd

sEnd
        end
