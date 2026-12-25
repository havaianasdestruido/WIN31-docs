;***************************************************************************
;*                                                                         *
;*	DSUNET.ASM  : Microsoft Net detection code is in this module.      *
;*									   *
;* Modified history:							   *
;*  									   *
;* 11/13/91 - added detection for Banyan below version 4.00	(w-johny)  *
;*                                                                         *
;***************************************************************************

memM = 1        ;Medium Model
?WIN = 0        ;No windows prolog / epilog code (std epilog / prolog).
?PLM = 0        ;CPROC calling convention. NOT pascal

include	cmacros.inc	;* must be version 2.09 or higher
include 	hw_asm_c.inc	;* Id values for machines, mice, ect.

N_UNKNOWN_NET       equ  0
N_MS_NET            equ  1
N_NOVELL_NET        equ  2
N_BANYAN_NET        equ  3
N_PCLP_NET          equ  4
N_LANMAN_BASIC      equ  5
N_LANMAN_ENHANCED   equ  6
N_LM_MSNET_BASIC    equ  7
N_LM1X_ENHANCED	    equ  8
N_LANTASTIC_NET	    equ  9
N_UBNET		    equ  10
N_DEBUG		    equ  11

; equates for possible banyan int vectors. -- needed to detect banyan VINES.
banyan_start_vect    equ   180h        ; Start location in vector table.
banyan_end_vect      equ   198h        ; End location in vector table.


IOdelay macro
         jmp       $+2
         jmp       $+2
endm


cPublic	MACRO	n,c,a
	cProc	n,<PUBLIC, c>,<a>
ENDM

sBegin DATA

StaticB  vint,             'BANV'         ; used by banyan net detect code.

sEnd   DATA

externB  <_osmajor>             ;* Defined by the C compiler.
externFP <GetModelBytes>        ;* Function resides in hardtest.asm.

sBegin  CODE
        assumes CS,CODE
        assumes DS,DATA
	assumes SS,DATA


;****************************************************************************
;
; int GetMS_Net_ID( unsigned long *mVer );
;
; Function will try to determine what varsion on MS net is installed.
;
; ENTRY: None.
;
; EXIT: If carry set, function failed to detect any MS redir or Net.
;       If carry is clear, func returns a valid net ID in AX. ie one of
;       the following.
;                         LANMAN_NET
;                         LANMAN_1X
;                         MS_NET
; CALLS: See below.
;
; MC
;
;----------------------------------------------------------------------------
;
; I am going to use the following method to try and detect the various MS
; networks that run under DOS. (Lanman 1.X, Lanman 2.X, MS-NET).
;
; First I can make call int 2Fh/1180h (NetGetUserName) to determine if
; either msnet or lanman is currently installed.
;
; If that call succedes, I can make call int 21h/5f42h to determine what
; verson of the network I'm dealing with.
;
;If you want to discriminate between them, do the following:
;
;      INT 2F/1180 - Determine if MS-NET 1.01/IFSFUNC
;      NetWkstaGetInfo(Level 10) - If MS-NET, returns Invalid_Function,
;                                  If Lanman 1.0, returns ERROR_INVALID_LEVEL
;                                  If Lanman 2.0, returns success (0)
;
; CALLS:
;
; ***   NetGetUserName - get redir name and UID - int 2fh/1180h
; *
; *     ENTRY   es:di = buffer
; *             cx = buffer length
; *
; *     EXIT    cf = 0
; *                cx:bx = UID
; *                es:di = user name
; *             cf = 1
; *                ax = error code
; *                     NERR_BufTooSmall
;
; ***	NetWkstaGetInfo - return WorkStation info structure - int 21h\5f44h
; *
; *	ENTRY	ds:si = servername for remote (Must Be Null)
; *		bx = information level (MBZ)
; *		cx = size of user's buffer
; *		es:di = user's buffer
; *
; *	EXIT	cf = 0
; *		   ax = NERR_Success, user's buffer contains all data
; *		cf = 1
; *		   ax = error code:
; *	USES	ax, bx, cx, dx, bp, si, di, es, ds
; *		WkstaInfoStruc
; *
;
;****************************************************************************
;
; Equates needed as error return values when I make net calls. 

NERR_BufTooSmall         = 2123  ; The API return buffer is too small.
NERR_NetNotStarted       = 2102  ; NETWKSTA.SYS workstation not installed.

ERROR_INVALID_PARAMETER  = 87
ERROR_INVALID_LEVEL      = 124   ; unimplemented level for info
ERROR_INSSUF_BUFF        = 0EAh  ; Insufficent buffer size.

UIDbuf_Size              = 64d
WS_Inf_Struc_Size        = 82d

NO_REDIR                 = 0

cPublic GetMS_Net_ID <FAR>,<ES,DS,SI,DI>
parmW	pVer
localV  UIDbuf,       UIDbuf_Size
localV  WS_Inf_Struc, WS_Inf_Struc_Size
cBegin  GetMS_Net_ID

; First, lets see if we have an MS net redir installed.

        lea  di,UIDbuf            ; es:di points to buffer.
        push ss
        pop  es
        mov  cx,UIDbuf_Size       ; cx - buffer size
        mov  ax,1180h             ; function 1180h
        int  2fh                  ; Call redir
        jnc  Redir_present
        cmp  ax,NERR_BufTooSmall
        je   Redir_present
        stc                       ; Indicate redir not installed.
        mov  ax,NO_REDIR          ; Indicate no redir installed.
        jmp  short Get_Net_Done

Redir_present:
;
;Some MS redir -- get version number now
;
	mov	ax,5f30h	; get version number in ax
	int	21h
	jnc	got_ver

	mov  ax,0b800h           ; Int 2fh/bf80h func, check for PCLP redir
	int  2fh
	cmp  al,0ffh             ; AL = ffh means PCLP is installed.
	jne   no_PCLP
	mov	ax,N_PCLP_NET
	jmp	short get_net_done
no_PCLP:
	mov	ax,N_MS_NET	;assume MSNET if carry on this call
	jmp	short get_net_done
got_ver:
	mov	dx,ax
	mov	ax,N_LM_MSNET_BASIC
	cmp	dx,104
	je	get_net_done	;MSNET 1.1 or LanMan 1.1 Basic

	mov	ax,N_LM1X_ENHANCED
	cmp	dx,150
	je	get_net_done	;LanMan 1.X Enhanced

	cmp	dx,200
	jb	get_net_done	;LanMan 1.X Enhanced

	cmp	dx,200
	jae	Lm20		;LanMan 2.x

	mov	ax,N_DEBUG
	jmp	short get_net_done
;
;Must be LanMan 2.x. Need to see if it is basic or enhanced
;
Lm20:
        xor  si,si                ; server name NULL for NetWkstaGetInfo call
        mov  bx,10d               ; Info level 10d.
        lea  di,WS_Inf_Struc      ; es:di - pointer to buffer for info struc
        push ss
        pop  es
        mov  cx,WS_Inf_Struc_Size ; cx - size of struc buffer.
        mov  ax,5f44h             ; function number.
	push dx			  ; save the content of version number
        int  21h                  ; call redir.
	pop  dx			  ; restore the content of version number
        jnc  lanman_2X            ; Carry set = call not suppoeted.

	mov	ax,N_LANMAN_BASIC
	clc
	jmp	short get_net_done

lanman_2X:
        mov  ax,N_LANMAN_ENHANCED
        clc                       ; setup for success, indicate lanman 2.X

Get_Net_Done:
	mov  bx,pVer		  ; set version number in parameter
	mov  word ptr [bx],dx	  ; which was passed by address
	mov  word ptr [bx+2],0

cEnd    GetMS_Net_ID


;**************************************************************************
; ADDENDUM: New information about ifsfuck. As it turns out, there is
; no reliable way to detect the presence of ifsfuck since it looks
; very, very much like a redirector. Therefore, our only choice here
; is to check for DOS 4 or above and if we find this we will have to
; forgo the lanman detection. Sorry.
;**************************************************************************



;***************************************************************************
;*
;* IFSFUNC installation check.
;*
;* int IFSFUNC_Present()
;*
;* ENTRY: None.
;*
;* EXIT: Booleen
;*       AX Set   = IFSFUNC is installed.
;*       AX Clear = IFSFINC is Not installed.
;*
;***************************************************************************
cPublic IFSFUNC_Present <FAR>,<ES,DS,SI,DI>
cBegin  IFSFUNC_Present

        cmp  _osmajor,4             ; If DosVer < 4 we can't have ifsfunc
        jb   no_ifsfunc
        ;
        ; On IBM Ascot machines that have the boot from ROM dos 4 we need to
        ; avoid making this call because it will cause the machine to hang.
        ; We can detect the Ascot machines via their unique machine id bytes.
        ;
        cCall GetModelBytes         ; Model byte in AH, Sub-model byte in AL
        cmp  ah,0fch                ; Q: Do we have an Ascot model byte ?
        jne  Non_Ascot              ;  N: Do IFSfunc presence check.
        cmp  al,0bh                 ; Q: Do we have an Ascot sub-model byte ?
        jne  Non_Ascot              ;  N: Do IFSfunc presence check.
        stc                         ;  Y: Return IFSFunc present !
        mov  ax,1		    ;        thus return TRUE
        jmp  short ifs_check_done

Non_Ascot:

        cmp  ah,0f8h                ; Q: Do we have a PS/1 model byte ?
        jne  Non_PS1                ;  N: Do IFSfunc presence check.
        cmp  al,30h                 ; Q: Do we have a PS/1 sub-model byte ?
        jne  Non_PS1                ;  N: Do IFSfunc presence check.
        stc                         ;  Y: Return IFSFunc present !
        mov  ax,1		    ;         thus return TRUE
        jmp  short ifs_check_done

Non_PS1:

        xor  ax,ax                  ; Dosver >= 4 so lets check for ifsfunc
        mov  es,ax
        mov  ax,1130h               ; Func 1130h Get IFSFunc Code segment.
        int  2fh
        mov  ax,es                  ; Segment returned in ES.
        cmp  ax,0                   ; Q:  Is IFSFunc installed ?
        je   no_ifsfunc             ;  N: Indicate no by clearing carry.
        stc                         ;  Y: Set carry to indicate yes.
        jmp  short ifs_check_done

no_ifsfunc:
        xor  ax,ax		    ; ifs not present -> return FALSE
        clc

ifs_check_done:

cEnd    IFSFUNC_Present


;*************************************************************************
; returns whether a Banyan VINES exist or not
;-------------------------------------------------------------------------
cPublic banyan_chk <FAR>,<ES,DS,SI,DI>
	parmW	pVer
cBegin

	mov	ax,0d701h
	mov	bx,0
	int	2fh
	or	ax,ax		;carry is clear
	jnz	may_be_old_ban	;ax = 0 if workstation VINES software is enable
				;ax != 0 probably before  <= version 3.1
				;bx = interrupt number being used (60-66)

	push	ds		; then use the interrupt number in bx to find
	push	es		; the version number with function D7000h
	push	bp
	mov	bp,sp
	sub	sp,4
	mov	dx,sp
	push	ss
	pop	ds		;ds:dx is ptr to ulong
	xor	ax,ax
	mov	es,ax
	shl	bx,1
	shl	bx,1
	mov	ax,0700h
	pushf
	call	dword ptr es:[bx]
	mov	bx,dx
	mov	cx,ds:[bx+2]
	mov	dx,ds:[bx]
	mov	sp,bp
	pop	bp
	pop	es
	pop	ds
	or	ax,ax
	jnz	no_ban		;carry clear -- not present

        mov 	ax,N_BANYAN_NET ; return value of 4 indicates banyan.
	stc			;indicate Banyan present
	jmp	short banyan_done

may_be_old_ban: ;---------------------------------------------------------
;
; determine if the banyan network is installed. You will not beleive the
; assnine method used to do this but here it is:
;
; for each interrupt from 60h-66h:
;
; if the interrupt vector is nonzero, 
;    and the four bytes immediately preceding the point pointed to
;    by the interrupt vector contain the string "VINT", then this
;    is the interrupt used for Banyan VINES, and VINES is installed
;    and running.
;
; Vector table is located in first 1kb of low mem so ...
;
; Int's 60h - 66h utilize vectors (Int# * 4) 180h - 198h. I'll just look
; into the vector table for non zero entrys and if I find them I'll check
; for the string at the four bytes preceding the location pointed to by the
; vector.
;
;-------------------------------------------------------------------------

         mov ax, banyan_start_vect   ; Initilize bx to banyan vector.

next_vect:
         mov bx, ax                  ; look at the next vector.
         mov cx, 0
         mov es, cx                  ; load es with zero, ie vector table seg
         cmp es:word ptr [bx], 0     ; Q:   is the offset non zero ?
         jne short look_string       ;   Y: then look for the string.
                                     ;   N: look at segment for non zero.
         cmp es:word ptr [bx+2], 0   ; Q:   is the segnems non zero ?
         jne short look_string       ;   Y: look for the string.
                                     ;   N: check next vector.
next_test:
         add ax, 4                   ; increment BX to point to next vector.
         cmp ax, banyan_end_vect     ; Q:   are we finished ?
         je  short no_ban            ;   Y: were done.
         jmp short next_vect         ;   N: check next vector.

look_string:

         les di, dword ptr es:[bx]   ; load far pointer into es:di from vect.
         sub di, 4                   ; string is 4 bytes preceding where vect
         xor ch, ch
         mov cl, 4                   ; CX = # characters to compare
         mov si, dataOFFSET vint     ; DS:[SI] = 1st char of string
         cld                         ; Be sure to auto-increment
         repe cmpsb                  ; Q: Do strings match
         jne  short next_test        ;   N:  Then do next test.
         mov  ax,N_BANYAN_NET        ;   Y:  return banyan installed.
	 mov  dx,0
	 mov  cx,0
         jmp  short banyan_done      ; return to caller.

;----------------------------------------------------------------------------

no_ban:
	mov	ax,0
	mov	dx,0
	mov 	cx,0

banyan_done:
	mov	bx,pVer
	mov	word ptr [bx],dx	;return long version number
	mov	word ptr [bx+2],cx

cEnd	banyan_chk




;****************************************************************************
;
; GetIPXVersion
;
; Returns version of current Novell IPX or zero
;
;
;----------------------------------------------------------------------------
cPublic GetIPXVersion <FAR>,<ES,DS,SI,DI>
cBegin
      mov   ax,7A00h
      int   2Fh
      cbw
      or    ax,ax                   ; Q: IPX interface installed?
      jz    SHORT GIV_Exit          ;  N: Return version 0
      mov   ax,7AFFh
      mov   cx,'Ne'
      mov   dx,'tW'
      mov   bx,0001h
      sub   si,si
      int   2Fh
      mov   ax,si                   ; AX = IPX Version
GIV_Exit:
cEnd    GetIPXVersion

;****************************************************************************
;
; Is10NetInstalled
;
; Tell whether TCS 10 Net is installed
;
;
;----------------------------------------------------------------------------
cPublic Is10NetInstalled <FAR>,<ES,DS,SI,DI>
cBegin
      mov       ax,3561h

NetLoop:
      
      push      ax
      int       21h
      pop       ax

      cmp       es:WORD PTR -4[bx],'OF'
      jne       NextVector

      cmp       es:WORD PTR -2[bx],'1X'
      jne       NextVector

      stc
      jmp short Found10NetVector

NextVector:

      cmp       al,7Fh
      je        No10Net

      inc       ax
      jmp short NetLoop

No10Net:

      clc
      mov 	ax,0
      jmp	short TC_Net_done

Found10NetVector:

      mov	ax,1

TC_Net_done:

cEnd	Is10NetInstalled 


;***************************************************************************
;*
;* ArcnetCardPresent - Detects the presence of an Arcnet Card
;*
;* ENTRY: None.
;*
;* EXIT: Boolean
;*       AX = 1 , Arcnet Card Probably present
;*       AX = 0 , Arcnet Card Probably NOT Present
;*
;***************************************************************************
cPublic ArcnetCardPresent <FAR,PUBLIC>,<SI,DX>
localV  InputBytes, 4d
localV  ACP_First, 1d
cBegin  ArcnetCardPresent

      ; Read a BYTE from four different 16-bit I/O addresses that have
      ; the same lower 10 bits (2E0h).  2E0h is the address of the Status
      ; register for the Arcnet Cards that tend to be reset easily
      ; (a Read or write to I/O addresses 2E8, 2E9, 2EA, OR 2EB).
      ; Store the BYTE in InputBytes
      ;
      mov   dx, 56E0h
      IOdelay
      in    al, dx
      mov   InputBytes, al

      mov   dx, 0AAE0h
      IOdelay
      in    al, dx
      mov   InputBytes+1, al

      mov   dx, 0E2E0h
      IOdelay
      in    al, dx
      mov   InputBytes+2, al

      mov   dx, 1EE0h
      IOdelay
      in    al, dx
      mov   InputBytes+3, al

      xor   si, si                  ; Clear the loop counter

ACP_Loop:
      mov   al, [InputBytes+si]     ; Read a byte from table

      cmp   al, 0FFh                ; If it is FF or E0 (low Byte of I/O
      je    NoArcNet                ;  address we will assume that we read
                                    ;  air.
      cmp   al, 0E0h
      je    NoArcNet

      and   al, 78h                 ; bits 6 through 3 (0XXX X000) should
                                    ;  be constant

      cmp   si, 0h                  ; Is it first byte read ?
      je    ACP_First_Pass

      cmp   ACP_First, al           ; is it equal to the first Byte read
      jne   NoArcNet

      inc   si                      ; point to next byte in table
      cmp   si, 4d                  ; have we done all four bytes
      je    ArcNetFound             ; Yes, we have found an Arcnet Card

      jmp   ACP_Loop

ACP_First_Pass:
      mov   ACP_First, al           
      inc   si                      ; point to next byte in table
      jmp   ACP_Loop
      

ArcNetFound:
      mov   ax, 1                   ; return TRUE
      jmp   short ACP_End

NoArcNet:
      xor   ax, ax                  ; return FALSE

ACP_End:
cEnd    ArcnetCardPresent

; ========================================================
; FindString( char *Buffer, char *String, unsigned BufferSize );
;
; Quickly searches for a string in a buffer of any type of
; data. The search is case sensitive.
; 
; Buffer  - The buffer to search
; String  - The zero terminated string to search for
; Count   - The length of the buffer in bytes
; ========================================================

cProc FindString, <FAR,PUBLIC>, <DS,DI,SI>

    parmD Buffer
    parmD String
    parmW Count

cBegin

	cld  
	mov	CX,Count	; Put length of buffer in CX
	or	CX,CX		; Make sure length > 0
	jnz	LoadStrings
	jmp	SHORT NoMatch

LoadStrings:
	lds	SI,String	; Pointer to string in DS:SI
	les	DI,Buffer	; Pointer to buffer in ES:DI
	lodsb			; Put first character of string in AL  
	or	AL,AL		; Check for zero length string
	jnz	FindChar
	jmp	SHORT NoMatch
FindChar:
	repne	scasb		; Try to match the first char in the string
	jcxz	NoMatch		; If CX==0 no matches were found
	push	AX		; Save setup of the scan so it can be
	push	DI		; continued if this is not a matching string
	push	SI
	push	CX
CmpString:
	lodsb			; Get next char in the string
	or	AL,AL		; See if EOL marker
	jnz	CheckForMatch	; If not EOL compare the character
	pop	CX		; If EOL we found a matching string
	pop	SI		; So restore the register and break the loop
	pop	DI
	pop	AX
	jmp	SHORT FoundMatch
CheckForMatch:
	cmp	AL,ES:[DI]	; Cmp next char from str. with next in buffer
	jne	RestoreRegs	; If not equal go back to checking first char
	inc	DI		; Else point to next char in the buffer
	dec	CX		; and dec count
	jz	RestoreRegs	; If CX==0 were at the end of the buffer
	jmp	SHORT CmpString	; Else cmp the next chars
RestoreRegs:
	pop	CX		; Restore register setup used by char scan
	pop	SI
	pop	DI
	pop	AX
	jmp	SHORT FindChar	; Go back to checking for first char match
FoundMatch:
	xor	AX,AX			; Signal OK  (ie: match found)
	jmp	SHORT FindStringReturn	; Jmp to procedure return
NoMatch:
	mov	AX,-1		; Signal no match was found
FindStringReturn:

cEnd FindString

sEnd    CODE

END
