        page    60,132
title	DCUTIL0 - Windows assembly language support routines.

;------------------------------------------------------------------------------
;                                DCUTIL0.ASM                                  ;
;                                                                             ;
;           Copyright (c) 1985 - 1986, Future Soft Engineering, Inc.          ;
;                               Houston, Texas                                ;
;-----------------------------------------------------------------------------;
;  This material is an unpublished work / trade secret which is the property  ;
;  of Future Soft, and subject to a license therefrom. It may not be          ;
;  disclosed reproduced, adapted, merged, translated or used in any manner    ;
;  whatsoever without the prior written consent of Future Soft.               ;
;-----------------------------------------------------------------------------;

memM    EQU     1                       ; select MEDIUM memory model
?PLM    EQU     0                       ; use the 'C' calling convention

.xlist					; Don't list the include.
include cmacros.inc
.list


;externW <fProtectMode>                         ; mbbx 2.01.13: obsolete


createSeg _DCUTIL0,_DCUTIL0,BYTE,PUBLIC,CODE
sBegin _DCUTIL0

assumes CS,_DCUTIL0
assumes DS,DATA


; BOOL testWin386Mode(void);                    ; mbbx 2.01.13: removed...
;
; Description - calls INT 2F function 1600H to determine if we are running
;               under Win/386 [mbb, 02/22/89]
; Returns     - TRUE if INT 2F does not return 0 or 80H

;cProc testWin386Mode, <PUBLIC,FAR>, <es>
;cBegin
;        mov     es,dx                           ; used to break into WDEB386 [mbb]
;
;        mov     ax,1600H
;        int     2FH
;        sub     ah,ah
;        or      al,80H
;        sub     al,80H
;        jz      testWin386Mode_exit
;        mov     ax,1
;testWin386Mode_exit:
;cEnd


; LPSTR NEAR normalizeFarPtr(lpData);           ; mbbx 2.01.13: removed...
; LPSTR    lpData;
;
; Result      - dx:ax contains normalized 32-bit address

;cProc normalizeFarPtr,<PUBLIC,NEAR>
;	parmD	<str>
;cBegin
;	mov	dx,SEG_str
;	mov	ax,OFF_str
;
;       cmp     word ptr [_fProtectMode],0      ; if protect mode...
;       jnz     normalizeFarPtr_exit            ; then done
;
;       push    ax
;	mov	cl,4
;	shr	ax,cl
;	add	dx,ax
;       pop     ax
;	and	ax,000FH
;normalizeFarPtr_exit:
;cEnd


; lmovmem(src, dst, len);               ; mbbx 2.01.13: no protect mode sensitive code...
; LPSTR    src, dst;
; WORD     len;

cProc lmovmem, <PUBLIC,FAR>, <ds,es,si,di>
	parmD	<src,dst>
	parmW	len
cBegin
	pushf				; Save flags for Micosoft 'C'.
	cld				; Clear DIRECTION flag - incrememt SI,DI

        mov     bx,SEG_dst
	mov	di,OFF_dst
;       cCall   normalizeFarPtr, <dst>
;	mov	bx,dx
;	mov	di,ax

	mov	dx,SEG_src
	mov	si,OFF_src
;       cCall   normalizeFarPtr, <src>
;;      mov	ds,dx
;       mov	si,ax

 	mov	cx,len			; Bytes to move (max 64K)
        jcxz    lmovmem_exit		; no bytes to move
;       or      cx,cx
;	jz	lmovmem_exit		; no bytes to move

        ;Determine if moving forward or backward

;       cmp     word ptr [_fProtectMode],0      ; if protect mode...
;       jz      lmovmem_realMode

        cmp     dx,bx                   ; SEG_src - SEG_dst (ds - es)
        jz      lmovmem_equalSegs
        jmp     short lmovmem_ready

lmovmem_equalSegs:
        cmp     si,di                   ; case of equal segments...
        jb      lmovmem_forward
        ja      lmovmem_ready
        jmp     short lmovmem_exit      ; no move needed (lptrs are equal)

lmovmem_forward:
        add     si,cx                   ; point to last byte of src...
        dec     si
        add     di,cx                   ; point to last byte of dst...
        dec     di
        std				; Set DIRECTION flag - decrement SI,DI

lmovmem_ready:
        mov     ds,dx
        mov     es,bx

	repnz	movsb			; Hardware move memory block

lmovmem_exit:
	popf			        ; Restore flags
cEnd


; WORD lstrlen(str);                            ; mbbx 2.01.13 ...
; LPSTR    str;
;
; Description - calculate the length of a null terminated string (max = 64K)

cProc lstrlen, <PUBLIC,FAR>, <es,di>
	parmD	<str>
cBegin
	mov	es,SEG_str
	mov	di,OFF_str
;       cCall   normalizeFarPtr, <str>
;	mov	es,dx
;	mov	di,ax

	xor	ax,ax			; Looking for that null character
	mov	cx,0FFFFH		; Count characters in string

	pushf			        ; Save flags - we're diddling w/ direction
	cld				; Progress forward
	repnz	scasb			; Hardware counting !
	popf

	mov	ax,0FFFEH
	sub	ax,cx			; The envelope please ...
cEnd


; VOID lstrcpy(dst, src)
; LPSTR    src, dst;

cProc lstrcpy, <PUBLIC,FAR>                     ; mbbx 2.01.13: <ds,es,si,di>
	parmD	<dst,src>
cBegin
	cCall   lstrlen, <src>
	inc	ax
	cCall   lmovmem, <src, dst, ax>
cEnd


; VOID lsetmem(str, value, count);              ; mbbx 2.01.13 ...
; LPSTR    str;
; char     value;
; WORD     count;

cProc lsetmem, <PUBLIC,FAR>, <es,di>            ; mbbx 2.01.13: <ds,es,si,di>
	parmD	<str>
	parmB	<value>
	parmW	<count>
cBegin
        mov	es,SEG_str
        mov	di,OFF_str
;       cCall   normalizeFarPtr, <str>
;	mov	es,dx
;	mov	di,ax

	mov	al,value
	mov	cx,count		; Count characters in string

	pushf			        ; Save flags - we're diddling w/ direction
	cld				; Progress forward
	repnz	stosb			; Hardware stashing !
	popf
cEnd


; int lstrcmp(dst, src);                        ; mbbx 2.01.13 ...
; LPSTR    src, dst;

cProc lstrcmp, <PUBLIC,FAR>, <ds,es,si,di>
	parmD   <str1, str2>
cBegin
        mov	es,SEG_str2
        mov	di,OFF_str2
;       cCall   normalizeFarPtr, <str2>
;	mov	es,dx
;	mov	di,ax

        mov	ds,SEG_str1
        mov	si,OFF_str1
;       cCall   normalizeFarPtr, <str1>
;	mov	ds,dx
;	mov	si,ax

	pushf			        ; Save flags - we're diddling w/ direction
        cld

        sub     ah,ah
lstrcmp_loop:
        lodsb                           ; mov al,ds:[si++]
        scasb                           ; cmp al,es:[di++]
        jnz     lstrcmp_notequal
        cmp     ax,0
        jnz     lstrcmp_loop
        jmp     short lstrcmp_exit

lstrcmp_notequal:
        mov     ax,1
        jnc     lstrcmp_exit
        mov     ax,-1

lstrcmp_exit:
	popf
cEnd


; char *getcwd(*buf)
; char *buf;
;
; Description - Fills the character pointer buf with the current working
;               directory.  Returns a pointer to the filled buffer or NULL
;               if unsuccessful.     Feb. '86

cProc getcwd,<PUBLIC,FAR>,<si>
        parmW   buf
cBegin
        mov     bx,buf
        push    bx
        mov     ah,19h
        int     21h		        ; Get the currently logged drive.
        pop     bx
        mov     dl,al
        inc     dl
        add     al,'A'			; Make drive designation ASCII.
        mov     [bx],al
        inc     bx
        mov     al,':'
        mov     [bx],al			; Insert ':' in directory string.
        inc     bx
        mov     al,'\'
        mov     [bx],al			; Insert '\' after ':' in string.
        inc     bx
        push    bx
        mov     si,bx
        mov     ah,47h
        int     21h			; now get the directory name
        pop     bx
        mov     ax,0
        jc      getcwd_exit

        cmp     byte ptr [bx],0
        jz      getcwd_done

getcwd_next:
        cmp     byte ptr [bx],0
        jz      getcwd_found
        inc     bx
        jmp     short getcwd_next

getcwd_found:
        mov     al,'\'
        mov     [bx],al
        inc     bx
        sub     al,al
        mov     [bx],al

getcwd_done:
        mov     ax,buf
getcwd_exit:
cEnd


; BOOL setdrive(drive)
; char drive;
;
; Description - select the specified drive as the default drive.
; Arguments   - drive:  character value for the default drive.
; Returns     - TRUE if specified drive is valid.

cProc setdrive, <PUBLIC,FAR>
	parmB	drive
cBegin
	mov	ah,0Eh
	mov	dl,drive
	sub	dl,'A'
	int	21h			; Set the default drive.
	mov	ah,19h
	int	21h			; Get the NEW default drive.
	mov	dl,drive
	sub	dl,'A'
	cmp	al,dl
	jnz	setdrive_err		; Drive not set.
	mov	ax,1
	jmp short setdrive_exit
setdrive_err:
	mov	ax,0			; Return FALSE if unsuccessful.
setdrive_exit:
cEnd


; BOOL fileExist(fileName)
; BYTE *fileName;
;
; Description - Returns true if the file exists else false.
; Arguments   - Short pointer to file name in the data segment.
; Returns     - TRUE if specified file exists.

cProc fileExist,<PUBLIC,FAR>
        parmW   fileName
cBegin
        mov     dx,fileName
        mov     ax,4300h                ; get attributes
        int     21h
        mov     ax,1
        jnc     FileExists1
        dec     ax
FileExists1:
cEnd


; WORD setFileMode(filename, attribute)         ; mbbx 2.00 ...
; BYTE  *filename;
; WORD  attribute;
;
; Description - set (or simply read) the attribute for the specified file.
; Arguments   - filename:  character string for the specified file.
;             - attribute: word value for new file attribute; -1 to retrieve.
; Returns     - the file attribute if successful; else ERROR.

cProc setFileMode, <PUBLIC, FAR>
	parmW	filename
	parmW	attribute
cBegin
	mov	ax,4300H
	mov	dx,filename
        mov     cx,attribute

        cmp     cx,-1
        jz      setFileMode_readOnly
        mov     al,01H
setFileMode_readOnly:

	int	21h			; Set (or read) the file attribute.
	mov	ax,cx
	jnc	setFileMode_exit
	mov	ax,-1			; Return ERROR if unsuccessful.
setFileMode_exit:
cEnd


; LPDTA getDTA()                                                /* mbb */

cProc getDTA, <PUBLIC, FAR>, <es>       ; mbbx 2.00 ...
cBegin
        mov     ah,2FH
        int     21H                     ; Get DTA
        mov     dx,es
        mov     ax,bx
cEnd


; setDTA(lpDTA)                                                 /* mbb */
; LPDTA  lpDTA;

cProc setDTA, <PUBLIC, FAR>, <ds>       ; mbbx 2.00 ...
        parmD   lpDTA
cBegin
        mov     ah,1AH
	mov	ds,SEG_lpDTA
        mov	dx,OFF_lpDTA
        int     21H                     ; Set DTA
cEnd


; BOOL getDirFirst(filename, attribute, buffer, extra)          /* mbb */
; LPSTR  filename;
; WORD   attribute;
; LPSTR  buffer;
; LPDTA  *extra;

cProc getDirFirst, <PUBLIC,FAR>, <ds,es>
        parmD   filename
        parmW   attribute
        parmD   buffer
        parmW   extra
cBegin
        mov	ah,4EH
	mov	ds,SEG_filename
        mov	dx,OFF_filename
        mov     cx,attribute
        int     21H                     ; Find First Matching File
        jc	getDirFirst_err

        mov     ah,2FH
        int     21H                     ; Get DTA
        mov     dx,bx

        mov     bx,extra
        cmp     bx,0
        jz      getDirFirst_param1
        mov     [bx+2],es
        mov     [bx],dx
getDirFirst_param1:
        add     dx,21+1+2+2+4
        cCall   lstrcpy, <buffer,dx,es> ; Copy resulting filename to buffer

        mov	ax,1
        jmp     short getDirFirst_exit

getDirFirst_err:
        mov	ax,0			; Return FALSE if unsuccessful.
getDirFirst_exit:
cEnd


; BOOL  getDirNext(buffer, extra)                               /* mbb */
; LPSTR  buffer;
; LPDTA  *extra;

cProc getDirNext, <PUBLIC,FAR>, <es>
        parmD   buffer
        parmW   extra
cBegin
        mov	ah,4FH
        int     21H                     ; Find Next Matching File
        jc	getDirNext_err

        mov     ah,2FH
        int     21H                     ; Get DTA
        mov     dx,bx

        mov     bx,extra
        cmp     bx,0
        jz      getDirNext_param1
        mov     [bx+2],es
        mov     [bx],dx
getDirNext_param1:
        add     dx,21+1+2+2+4
        cCall   lstrcpy, <buffer,dx,es> ; Copy resulting filename to buffer

        mov	ax,1
        jmp     short getDirNext_exit

getDirNext_err:
        mov	ax,0			; Return FALSE if unsuccessful.
getDirNext_exit:
cEnd


; BOOL getDiskSpace(drive, total, free)                         /* mbb */
; BYTE  drive;
; LONG  *total;
; LONG  *free;

cProc getDiskSpace, <PUBLIC,FAR>
        parmB   drive
        parmW   total
        parmW   free
cBegin
        mov	ah,36H
	mov	dl,drive                ; (0 = default)
        int     21H                     ; Get Disk Free Space
        cmp     ax,-1
        jz      getDiskSpace_err1       ; Invalid drive specified

        push    bx                      ; Save free clusters
        push    dx                      ; Save total clusters
        mul     cx                      ; dx:ax = ax * cx (bytes/cluster)
        cmp     dx,0                    ; Make certain dx can be ignored!
        jnz     getDiskSpace_err2

        pop     cx                      ; Total clusters
        push    ax                      ; Save bytes/cluster (ignore dx)
        mov     bx,total
        cmp     bx,0
        jz      getDiskSpace_param1
        mul     cx                      ; dx:ax = ax * cx (total bytes)
        mov     [bx+2],dx
        mov     [bx],ax
getDiskSpace_param1:

        pop     ax                      ; Bytes/cluster
        pop     cx                      ; Free clusters
        mov     bx,free
        cmp     bx,0
        jz      getDiskSpace_param2
        mul     cx                      ; dx:ax = ax * cx (free bytes)
        mov     [bx+2],dx
        mov     [bx],ax
getDiskSpace_param2:

        mov	ax,1
        jmp     short getDiskSpace_exit

getDiskSpace_err2:
        pop     dx
        pop     bx
getDiskSpace_err1:
        mov	ax,0			; Return FALSE if unsuccessful.
getDiskSpace_exit:
cEnd


; WORD lwrite (handle, buffer, count)           ; mbbx 2.01.13: removed...
; int      handle;
; LPSTR    buffer;
; unsigned count;
;
; Description - Write count bytes from buffer to file handle.
; Arguments   - See above.
; Returns     - Number of bytes written to file.

;cProc lwrite, <PUBLIC,FAR>, <ds>
;	parmW	handle
;	parmD	buffer
;	parmW	count
;
;cBegin
;	mov	ah,40h
;	mov	bx,handle
;	mov	ds,SEG_buffer
;	mov	dx,OFF_buffer
;	mov	cx,count
;
;	int	21h
;
;	jnc	lwrite_exit
;	mov	ax,-1			; return ERROR if unsuccessful.
;lwrite_exit:
;cEnd


; WORD lread (handle, buffer, count)            ; mbbx 2.01.13: removed...
; int      handle;
; LPSTR    buffer;
; unsigned count;
;
; Description - Read count bytes from file handle to buffer.
; Arguments   - See above.
; Returns     - Number of bytes read from file.

;cProc lread, <PUBLIC,FAR>, <ds>
;	parmW	handle
;	parmD	buffer
;	parmW	count
;
;cBegin
;	mov	ah,3Fh
;	mov	bx,handle
;	mov	ds,SEG_buffer
;	mov	dx,OFF_buffer
;	mov	cx,count
;
;	int	21h
;
;	jnc	lread_exit
;	mov	ax,-1			; return ERROR if unsuccessful.
;lread_exit:
;cEnd


;   readDateTime (&timeStructure);
;   DOSTIME  timeStructure;
;
;   struct DOSTIME {
;                     int  hour;
;                     int  minute;
;                     int  second;
;                     int  dayOfWeek;        /* 0 = Sunday ... 6 = Saturday  */
;                     int  mm;               /* Month (1 - 12)               */
;                     int  dd;               /* Day   (1 - 31)               */
;                     int  yy;               /* Year  (1980 - 2099)          */
;                   }  timeStructure;
;
;   Description - This fucntion sets the each of the integer structure elements:
;                 with the current MS-DOS system time and date.
;                 05-May-'86   scf

HROFF		equ	0
MINOFF		equ	2
SECOFF		equ	4
DAYOFWEEKOFF	equ	6
MMOFF		equ	8
DDOFF		equ	10
YYOFF		equ	12

cProc readDateTime, <PUBLIC,FAR>, <si,di>
        parmW	timePtr
cBegin
        xor     ax,ax
        mov     bx,timePtr
        mov     word ptr [bx+HROFF],ax
        mov     word ptr [bx+MINOFF],ax
        mov     word ptr [bx+SECOFF],ax
        mov     word ptr [bx+DAYOFWEEKOFF],ax
        mov     word ptr [bx+MMOFF],ax
        mov     word ptr [bx+DDOFF],ax

        mov     ah,2AH
        int     21H                     ; Get System Date
        mov     bx,timePtr
        mov     byte ptr [bx+DAYOFWEEKOFF],al
        mov     word ptr [bx+YYOFF],cx
        mov     byte ptr [bx+MMOFF],dh
        mov     byte ptr [bx+DDOFF],dl

        mov     ah,2CH
        int     21H                     ; Get System Time
        mov     bx,timePtr
        mov     byte ptr [bx+HROFF],ch
        mov     byte ptr [bx+MINOFF],cl
        mov     byte ptr [bx+SECOFF],dh
cEnd


; BOOL setDateTime(&timeStructure)
; DOSTIME  *timeStructure;

cProc setDateTime, <PUBLIC,FAR>, <si,di>
	parmW	timePtr
cBegin
        mov     ah,2BH
        mov     bx,timePtr
        mov     cx,word ptr [bx+YYOFF]
        mov     dh,byte ptr [bx+MMOFF]
        mov     dl,byte ptr [bx+DDOFF]
        int     21H                     ; Set System Date
        push    ax

        mov     ah,2DH
        mov     bx,timePtr
        mov     ch,byte ptr [bx+HROFF]
        mov     cl,byte ptr [bx+MINOFF]
        mov     dh,byte ptr [bx+SECOFF]
        sub     dl,dl
        int     21H                     ; Set System Time

        pop     cx
        or      ax,cx
        mov     ah,0FFH
        inc     ax
cEnd


;   BOOL getFileDate (&timeStructure, fileHandle);
;   DOSTIME  timeStructure;
;
;   struct DOSTIME {
;                     int  hour;
;                     int  minute;
;                     int  second;
;                     int  dayOfWeek;        /* 0 = Sunday ... 6 = Saturday  */
;                     int  mm;               /* Month (1 - 12)               */
;                     int  dd;               /* Day   (1 - 31)               */
;                     int  yy;               /* Year  (1980 - 2099)          */
;                   }  timeStructure;
;
;   Description - This fucntion sets the each of the integer structure elements in
;                 DOSTIME with the file's date and time of last modification.
;                 Returns TRUE if successful.    22-May-'86   scf
;

DONTCARE        equ	0ffh

cProc getFileDate,<PUBLIC,FAR>,<si,di>
	parmW	timePtr
	parmW	fileHandle

cBegin
	mov	ah,57h			; MS-DOS get file time & date function
	mov	al,00h
	mov	bx,fileHandle
	int	21h
	jc	get_exit_error
	push	dx			; Bit encrypted date
	push	cx			; Bit encrypted time
	mov	bx,timePtr
	mov	ax,cx
	mov	cl,11			; Unravel time 1st of all
	shr	ax,cl
	mov	[bx + HROFF],ax
	pop	ax			; Reload a copy of the time
	push	ax
	mov	cl,5
	shr	ax,cl
	and	ax,3fh
	mov	[bx + MINOFF],ax
	pop	ax			; Reload a copy of the time
	and	ax,1fh
	sal	ax,1			; DOS tracks only even seconds !
	mov	[bx + SECOFF],ax
	mov	[bx + DAYOFWEEKOFF],word ptr DONTCARE
	pop	ax			; Get a copy of the encrypted date
	push	ax
	mov	cl,5
	shr	ax,cl
	and	ax,0fh
	mov	[bx + MMOFF],ax
	pop	ax
	push	ax
	and	ax,1fh
	mov	[bx + DDOFF],ax
	pop	ax
	mov	cl,8
	shr	ax,cl
	shr	ax,1
	add	ax,1980			; A very good year ...
	mov	[bx + YYOFF],ax
get_exit_noError:
	mov	ax,1
	jmp	short	get_exit
get_exit_error:
	xor	ax,ax
get_exit:
cEnd


;   BOOL setFileDate (&timeStructure, fileHandle);
;   DOSTIME  timeStructure;
;
;   struct DOSTIME {
;                     int  hour;
;                     int  minute;
;                     int  second;
;                     int  dayOfWeek;        /* 0 = Sunday ... 6 = Saturday  */
;                     int  mm;               /* Month (1 - 12)               */
;                     int  dd;               /* Day   (1 - 31)               */
;                     int  yy;               /* Year  (1980 - 2099)          */
;                   }  timeStructure;
;
;   Description - This fucntion sets the DOS file the time and date as found in the
;                 DOSTIME data structure.  Returns TRUE if successful.
;                 28-May-'86   scf
;

cProc setFileDate,<PUBLIC,FAR>,<si,di>
	parmW	timePtr
	parmW	fileHandle

cBegin
	mov	bx,timePtr
	mov	dx,[bx+SECOFF]
	shr	dx,1			; Seconds to nearest 2 seconds
	mov	ax,[bx+MINOFF]
	mov	cl,5
	shl	ax,cl
	or	dx,ax
	mov	ax,[bx+HROFF]
	mov	cl,11
	shl	ax,cl
	or	dx,ax
	push	dx			; Time now on stack
	mov	dx,[bx+DDOFF]
	mov	ax,[bx+MMOFF]
	mov	cl,5
	shl	ax,cl
	or	dx,ax
	mov	ax,[bx+YYOFF]
	sub	ax,1980			; A very good year ...
	mov	cl,8
	shl	ax,cl
	shl	ax,1
	or	dx,ax
	pop	cx
	mov	ah,57h
	mov	al,1			; Set
	mov	bx,fileHandle
	int	21h			; Set the date & time
	jc	set_exit_error
set_exit_noError:
	mov	ax,1
	jmp	short	set_exit
set_exit_error:
	xor	ax,ax
set_exit:
cEnd


;   swapBytes (ptrLong);
;   long      *ptrLong;
;
;   Description - Converts intel int (back ass words in memory) into
;                 motorola int format.
;                 28-May-'86   scf
;
;
cProc swapBytes,<PUBLIC,FAR>
	parmW	<ptrInt>

cBegin
	mov	bx,ptrInt
	mov	ax,[bx]
	xchg	ah,al
	mov	[bx],ax
cEnd


;   swapWords (ptrLong);
;   long      *ptrLong;
;
;   Description - Converts intel long ints (back ass words in memory) into
;                 motorola long int format.
;                 24-May-'86   scf

cProc swapWords,<PUBLIC,FAR>
	parmW	<ptrLong>

cBegin
	mov	bx,ptrLong
	mov	dx,[bx]
	mov	ax,[bx+2]
	xchg	ah,al
	xchg	dh,dl
	mov	[bx],ax
	mov	[bx+2],dx
cEnd


; WORD getRandom(bRange)
; BYTE   bRange;
;
; Description - Generate a random number based on the system clock.
; Arguments   - bRange specifies the range within which the returned value
;               will fall (maximum range = 255).
; Returns     - Random number in the range 0..bRange-1.

staticB  randomMinus2,0
staticB  randomMinus1,0

cProc getRandom,<PUBLIC,FAR>
        parmB   bRange
cBegin
	mov	ah,2Ch
	int	21h   			; MS-DOS TIME function

;        mov     al,60
;        mul     cl
;        add     al,dh
;        xor     ah,ah                   ; al = ((60 * min) + sec) MOD 256

;        mov     al,randomMinus2
;        shr     al,1
;        add     al,randomMinus1
;        mov     randomMinus2,al
;        shr     al,1
;        add     al,dh
;        mov     randomMinus1,al

        mov     dl,randomMinus2
        mov     al,dl
        shl     al,1
        shl     al,1
        xor     dl,al                   ; dl = g(-2)*4 XOR g(-2)
        mov     al,randomMinus1
        mov     randomMinus2,al
        mov     ah,7
        mul     ah                      ; al = g(-1)*7
        add     al,dl
        add     al,dh                   ; dh = g(0) [seconds]
        mov     randomMinus1,al

        xor     ah,ah
        mov     dl,bRange
        div     dl                      ; divide by bRange
        mov     al,ah
        xor     ah,ah                   ; result is the REMAINDER!
cEnd


; VOID pushAppStackLong(lParam);                ; mbbx 2.00.03: DLL support...
; LONG  lParam;

cProc pushAppStackLong,<PUBLIC,FAR>
	parmD   <lParam>
cBegin
        pop     ds
        pop     bp

        mov     bx,sp
        mov     ax,word ptr [bx]
        mov     dx,word ptr [bx+2]
        push    dx
        push    ax

        push    bp
        mov     bp,sp
        push    ds
cEnd


; VOID popAppStackData(wArgBytes);              ; mbbx 2.00.03: DLL support...
; WORD  wArgBytes;

cProc popAppStackData,<PUBLIC,FAR>
	parmW   <wArgBytes>
cBegin
        mov     cx,wArgBytes

        pop     ds
        pop     bp

        mov     bx,sp
        mov     ax,word ptr [bx]
        mov     dx,word ptr [bx+2]

        add     sp,cx

        mov     bx,sp
        mov     word ptr [bx+2],dx
        mov     word ptr [bx],ax

        push    bp
        mov     bp,sp
        push    ds
cEnd


sEnd    _DCUTIL0
end


