PAGE 58,132
;******************************************************************************
TITLE ini.asm - read and pack the SYSTEM.INI file
;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp., 1988-1990
;
;   Title:	ini.asm - read and pack the SYSTEM.INI file for Win386 device
;			  initialization
;
;   Version:	1.00
;
;   Date:	26-Jul-1988
;
;   Author:	RAP
;
;------------------------------------------------------------------------------
;
;   Change log:
;
;      DATE	REV		    DESCRIPTION
;   ----------- --- -----------------------------------------------------------
;   26-Jul-1988 RAP
;
;==============================================================================
.386p

IFDEF	DBCS
	include	dbcs.inc
ENDIF	; DBCS
	include realseg.inc
	include loader.inc
	include ldebug.inc


;******************************************************************************

CR	equ	13
LF	equ	10
TAB	equ	9


_DATA	SEGMENT

EXTRN	env_seg:WORD
EXTRN	initData:BYTE
EXTRN	argv0:DWORD
EXTRN	argv0_end:WORD
EXTRN	system_ini:BYTE
EXTRN	WinDir_Str:byte
EXTRN	Path_Str:byte
EXTRN	Next_Path:dword
EXTRN	Novell_Flag:byte
EXTRN	Boolean_True_Values:byte
EXTRN	Boolean_False_Values:byte

EXTRN	label_list:WORD

Device_ini_pos_ptr	dw  0		; position pointer for GetDeviceSpec
Start_ini_pos_ptr	dw  0
IniSzByts		dw  0
StrtW386SecOff		dw  0		; Offset of start of [386ENH] section
IniSzBytsFrmStrtW386	dw  0
Device_ini_save_byte	db  0FFh	; termination byte previous value

WIN386_Name	db	"386ENH",0

_DATA	ENDS


_TEXT	SEGMENT

IFDEF	DBCS
EXTRN	Test_DBCS_Lead_Byte:near
ENDIF	; DBCS
ASSUME	CS:_TEXT, DS:DGROUP, ES:DGROUP

;******************************************************************************
;
;   Get_Environment_String
;
;   DESCRIPTION:
;	This service takes a pointer to an ASCIIZ string that is the
;	name of an environment variable and returns a pointer to an
;	ASCIIZ string that is the value of that environment variable.
;	Environment variables are set using the DOS "SET" command and
;	should be of the format "SET <variable name>=<variable value>"
;	with no intervening spaces between the variable name and the
;	equal sign and the variable value. Environment strings are an
;	alternative way of setting parameters for virtual device drivers.
;	In general, these should be used sparingly, as the environment
;	is of limited size. Only use environment strings when the value
;	is a global entity, used by more than one program or device driver.
;	This service is only valid during initialization.
;
;   ENTRY:
;	DS:SI = pointer to ASCIIZ string environment variable name
;
;   EXIT:
;	If carry is set then
;	    Environment string was not found
;	else
;	    ES:DX = pointer to ASCIIZ string value of environment variable
;
;
;   USES:
;	ES, DX, Flags
;
;==============================================================================

PUBLIC Get_Environment_String
Get_Environment_String PROC NEAR

	push	ax
	push	cx
	push	si
	push	di

	mov	di,[env_seg]
	or	di,di
	jz	short GES_Failed
	mov	es,di
	xor	di,di
GES_Env_Str_Loop:
	cmp	BYTE PTR es:[di], 0		; Q: At end of environment?
	je	SHORT GES_Failed		;    Y: Couldn't find string
	call	Compare_Strings 		;    N: Q: Match?
	jc	SHORT GES_Try_Next		;	   N: Try next
	add	di,cx
	cmp	BYTE PTR es:[di], "="		;	   Y: Q: Really match?
	jne	SHORT GES_Try_Next		;		 N: Try next
	lea	dx, [di+1]			;		 Y: Found it!
	clc
	jmp	SHORT GES_Exit

GES_Try_Next:					; Scan until NULL encountered
	xor	ax, ax
	cld
GES_Find_End:
	scasb
	jne	GES_Find_End
	jmp	GES_Env_Str_Loop		; Loop until found or fails

GES_Failed:
	stc
GES_Exit:
	pop	di
	pop	si
	pop	cx
	pop	ax
	ret

Get_Environment_String ENDP

;******************************************************************************
;
;   Compare_Strings
;
;   DESCRIPTION:
;	This procedure compares two strings.  If all of the characters up
;	to the NULL terminator of the first string match the characters
;	of the second string the procedure returns with carry clear,
;	otherwise carry is set.  On exit CX contains the OFFSET of the
;	character that did not match.  Othewise it contains the length of
;	the first string (NOT including the NULL terminator).
;
;   ENTRY:
;	DS:SI = pointer to ASCIIZ string
;	ES:DI = pointer to String (does not have to be null terminated)
;
;   EXIT:
;	Carry clear if strings matched.  CX = Length of first string (SI)
;	else CX = offset of first character that did not match.
;
;   USES:
;	Flags
;
;==============================================================================

PUBLIC Compare_Strings
Compare_Strings PROC NEAR

	push	eax
	push	bx
	push	si
	push	di

	xor	cx, cx
	cld
CS_LoopX:
	lodsb
	test	al, al
	jz	SHORT CS_Match
IFDEF	DBCS
	JmpNotDbcR	CS_NoDbcX
	cmp	al,[di]
	jne	SHORT CS_Failed
	inc	di
	cld
	lodsb
	cmp	al,[di]
	jne	SHORT CS_Failed
	inc	cx
	inc	cx
	jmp	CS_LoopX
CS_NoDbcX:
ENDIF	; DBCS
	call	Force_Upper_Case
	mov	bl, al
	mov	al, BYTE PTR ES:[di]
	inc	di
	call	Force_Upper_Case
	cmp	al, bl
	jne	SHORT CS_Failed
	inc	cx
	jmp	CS_LoopX

CS_Failed:
	stc
	jmp	SHORT CS_ExitX

CS_Match:
	clc
CS_ExitX:
	pop	di
	pop	si
	pop	bx
	pop	eax
	ret

Compare_Strings ENDP


;******************************************************************************
;
;   Force_Upper_Case
;
;   DESCRIPTION:
;	This routine takes an ASCII character in AL and, if it is a lower
;	case letter, converts it to upper case.
;
;   ENTRY:
;	AL = ASCII character
;
;   EXIT:
;	AL = upper case letter or other ASCII character(unchanged)
;
;   USES:
;
;==============================================================================

PUBLIC Force_Upper_Case
Force_Upper_Case PROC NEAR

	cmp	al, "a"
	jb	SHORT FUC_Done
	cmp	al, "z"
	ja	SHORT FUC_Done
	sub	al, "a"-"A"
FUC_Done:
	ret

Force_Upper_Case ENDP


;******************************************************************************
;
;   OpenFile
;
;   DESCRIPTION:
;
;   ENTRY:	    DS:DX points to file name string to open FOR READING
;		    BX points a work buffer for building file names
;		    ES = DS = DGROUP
;
;   EXIT:	    Carry flag clear, if file opened
;		    AX is file handle, if opened
;		    BX points to file name that was actually opened
;
;   USES:	    AX, BX, CX, Flags
;
;   HISTORY:	    code derived from similar routine in LDOPEN.ASM, part of
;		    Windows 2.03 kernel
;
;		    Modified to do standard 3.0 search
;
;==============================================================================

PUBLIC OpenFile
OpenFile PROC NEAR

	push	dx
	push	di
	push	si
    ;
    ; Set NOVELL flag if not set yet
    ;
	cmp	[Novell_Flag],0
	jne	short OFNovellSet
	mov	ax,0DC00h		; Novell Presence call
	int	21h			; Running on Novell?
	inc	[Novell_Flag]		; Assume NOT Novell (flag now 1)
	or	al,al
	jz	short OFNovellSet	; NOT ON NOVELL
	inc	[Novell_Flag]		; Novell (flag now 2)
OFNovellSet:
    ;
    ; Check to see if string has a drive letter or path seps. If
    ;	it does, then do a direct open only (no search)
    ;
	mov	si,dx
IFDEF	DBCS
	mov	al,[si]
	JmpNotDbcR	NoDbc0
	jmp	short IsDbc0
NoDbc0:
ENDIF	; DBCS
	cmp	byte ptr [si+1],':'
	je	opmNoSrch
IFDEF	DBCS
IsDbc0:
ENDIF	; DBCS
	mov	cx,128
	cld
ChkLp1:
	lodsb
	or	al,al
	jz	short DoSrch
	cmp	al,'\'
	je	opmNoSrch
	cmp	al,'/'
	je	opmNoSrch
	loop	ChkLp1
DoSrch:

; We don't use open test for existance, rather we use get
; file attributes.  This is because if we are using Novell
; netware, opening a file causes Novell to execute its
; own path searching logic, but we want our code to do it.
    ;
    ; Look in WINDIR
    ;
	push	es
	push	dx
	mov	si,offset DGROUP:WinDir_Str
	call	Get_Environment_String
	jc	short opmNoWinDirP
	push	es
	push	dx
	push	ds
	mov	di,bx
	pop	es		; ES:DI -> Buffer
	pop	si
	pop	ds		; DS:SI -> WinDir string
	cmp	byte ptr [si],0
	je	short opmNoWinDirP
	cld
CpLp1:
	lodsb
	cmp	al,'/'
	jne	short NoPathSepFix1
	mov	al,'\'
NoPathSepFix1:
	stosb
IFDEF	DBCS
	JmpNotDbcR	NoDbc1
	cld
	lodsb
	stosb
	cmp	byte ptr [si],0
	je	short DirSl1
NoDbc1:
ENDIF	; DBCS
	or	al,al
	jnz	short CpLp1
	dec	di		; Point at NUL
	cmp	byte ptr es:[di-1],':'		; Just a drive letter?
	je	short GotTrlSep1		; Yes, no path sep
	cmp	byte ptr es:[di-1],'\'          ; Already got trailing path sep?
	je	short GotTrlSep1		; Yes
IFDEF	DBCS
DirSl1:
ENDIF	; DBCS
	mov	al,'\'
	stosb
GotTrlSep1:
	push	es
	pop	ds
	pop	dx
	pop	es
	mov	si,dx			; DS:SI -> input name
CpLp2:
	lodsb
	stosb
	or	al,al
	jnz	short CpLp2
	xchg	dx,bx			; DS:DX -> name in buffer
	cmp	[Novell_Flag],2 	; On NOVELL?
	jb	short OFSkipGet1	; No
	mov	ax, 4300h		; Get file attributes
	int	21h			; Does the file exist?
	xchg	dx,bx
	jc	short opmNoWinDir
	xchg	dx,bx			; DS:DX -> name in buffer
OFSkipGet1:
	mov	ax, 3D00h		; open for reading
	int	21h			; go open that baby up.
	xchg	dx,bx
	jnc	opmExit 		; nc means success
	jmp	short opmNoWinDir

opmNoWinDirP:
	pop	dx
	pop	es
opmNoWinDir:
    ;
    ; Look in ARGV[0]
    ;
	push	ds
	mov	di,bx
	lds	si, [argv0]
	cld
CpLp3:
	cmp	si,es:[argv0_end]
	jae	short Cp3Dn
	lodsb
	cmp	al,'/'
	jne	short NoPathSepFix2
	mov	al,'\'
NoPathSepFix2:
	stosb
IFDEF	DBCS
	JmpNotDbcR	NoDbc2
	cld
	lodsb
	stosb
	cmp	byte ptr [si],0
	je	short DirSl2
NoDbc2:
ENDIF	; DBCS
	or	al,al
	jnz	short CpLp3
	dec	di				; Point at NUL
Cp3Dn:
	cmp	byte ptr es:[di-1],':'		; Just a drive letter?
	je	short GotTrlSep2		; Yes, no path sep
	cmp	byte ptr es:[di-1],'\'          ; Already got trailing path sep?
	je	short GotTrlSep2		; Yes
IFDEF	DBCS
DirSl2:
ENDIF	; DBCS
	mov	al,'\'
	stosb
GotTrlSep2:
	pop	ds
	mov	si,dx			; DS:SI -> input name
CpLp4:
	lodsb
	stosb
	or	al,al
	jnz	short CpLp4
	xchg	dx,bx			; DS:DX -> name in buffer
	cmp	[Novell_Flag],2 	; On NOVELL?
	jb	short OFSkipGet2	; No
	mov	ax, 4300h		; Get file attributes
	int	21h			; Does the file exist?
	xchg	dx,bx
	jc	short opmNoArgV0
	xchg	dx,bx			; DS:DX -> name in buffer
OFSkipGet2:
	mov	ax, 3D00h		; open for reading
	int	21h			; go open that baby up.
	xchg	dx,bx
	jnc	opmExit 		; nc means success
opmNoArgV0:
    ;
    ; Look in Current Working Directory
    ;
	mov	di,bx
	mov	si,dx
	mov	ah,19h
	int	21h
	mov	dl,al
	inc	dl
	add	al,'A'
	cld
	stosb
	mov	ax,"\:"
	stosw
	xchg	si,di
	mov	ax,4700h
	int	21h
	xchg	si,di
	mov	dx,si
	jc	short opmNoCWD
	mov	si,di
	cld
CpLp5:
	lodsb
IFDEF	DBCS
	JmpNotDbcR	NoDbc3
	cld
	lodsb
	cmp	byte ptr [si],0
	jne	short NoDbc3
	mov	di,si
	jmp	short DirSl3
NoDbc3:
ENDIF	; DBCS
	or	al,al
	jnz	CpLp5
	mov	di,si
	dec	di				; Point at NUL
	cmp	byte ptr [di-1],':'		; Just a drive letter?
	je	short GotTrlSep3		; Yes, no path sep
	cmp	byte ptr [di-1],'\'             ; Already got trailing path sep?
	je	short GotTrlSep3		; Yes
IFDEF	DBCS
DirSl3:
ENDIF
	mov	al,'\'
	stosb
GotTrlSep3:
	mov	si,dx			; DS:SI -> input name
CpLp6:
	lodsb
	stosb
	or	al,al
	jnz	short CpLp6
	xchg	dx,bx			; DS:DX -> name in buffer
	cmp	[Novell_Flag],2 	; On NOVELL?
	jb	short OFSkipGet3	; No
	mov	ax, 4300h		; Get file attributes
	int	21h			; Does the file exist?
	xchg	dx,bx
	jc	short opmNoCWD
	xchg	dx,bx			; DS:DX -> name in buffer
OFSkipGet3:
	mov	ax, 3D00h		; open for reading
	int	21h			; go open that baby up.
	xchg	dx,bx
	jnc	opmExit 		; nc means success
opmNoCWD:
    ;
    ; Look in the path
    ;
	push	dx
	mov	si,offset DGROUP:Path_Str
	call	Get_Environment_String
	push	es
	push	dx
	push	ds
	pop	es		; ES:BX -> Buffer
	pop	word ptr es:[Next_Path]
	pop	word ptr es:[Next_Path.2]
	pop	dx
IFDEF	DBCS
	jc	opmNoPath
ELSE	; DBCS
	jc	short opmNoPath
ENDIF	; DBCS
NextPath:
	mov	di,bx		; ES:DI -> Buffer
	lds	si,es:[Next_Path]
	cmp	byte ptr [si],0
IFDEF	DBCS
	je	opmNoPath
ELSE	; DBCS
	je	short opmNoPath
ENDIF	; DBCS
	cmp	byte ptr [si],09
IFDEF	DBCS
	je	opmNoPath
ELSE	; DBCS
	je	short opmNoPath
ENDIF	; DBCS
	cmp	byte ptr [si],' '
IFDEF	DBCS
	je	opmNoPath
ELSE	; DBCS
	je	short opmNoPath
ENDIF	; DBCS
	cld
CpLp7:
	lodsb
	cmp	al,'/'
	jne	short NoPathSepFix3
	mov	al,'\'
NoPathSepFix3:
	stosb
IFDEF	DBCS
	JmpNotDbcR	NoDbc4
	cld
	lodsb
	stosb
	cmp	byte ptr [si],';'
	jne	@F
	inc	si
	jmp	short DirSl4
@@:
	cmp	byte ptr [si],0
	je	short DirSl4
NoDbc4:
ENDIF	; DBCS
	cmp	al,';'
	je	short EndPath
	or	al,al
	jnz	short CpLp7
	dec	si		; Back up to NUL in path so next loop terminates
EndPath:
	mov	word ptr es:[Next_Path],si
	dec	di				; Point at NUL or ';'
	cmp	byte ptr es:[di-1],':'		; Just a drive letter?
	je	short GotTrlSep4		; Yes, no path sep
	cmp	byte ptr es:[di-1],'\'          ; Already got trailing path sep?
	je	short GotTrlSep4		; Yes
IFDEF	DBCS
DirSl4:
	mov	word ptr es:[Next_Path],si
ENDIF	; DBCS
	mov	al,'\'
	stosb
GotTrlSep4:
	push	es
	pop	ds
	mov	si,dx			; DS:SI -> input name
CpLp8:
	lodsb
	stosb
	or	al,al
	jnz	short CpLp8
	xchg	dx,bx			; DS:DX -> name in buffer
	cmp	[Novell_Flag],2 	; On NOVELL?
	jb	short OFSkipGet4	; No
	mov	ax, 4300h		; Get file attributes
	int	21h			; Does the file exist?
	xchg	dx,bx
IFDEF	DBCS
	jc	NextPath
ELSE	; DBCS
	jc	short NextPath
ENDIF	; DBCS
	xchg	dx,bx			; DS:DX -> name in buffer
OFSkipGet4:
	mov	ax, 3D00h		; open for reading
	int	21h			; go open that baby up.
	xchg	dx,bx
	jnc	short opmExit		; nc means success
IFDEF	DBCS
	jmp	NextPath
ELSE	; DBCS
	jmp	short NextPath
ENDIF	; DBCS

opmNoPath:
	push	es
	pop	ds

; In all of the above searching we didn't use open test for existance
; because if we are using Novell netware, opening a file causes Novell
; to execute its own path searching logic. We will now just try an OPEN.
; In non-Novell cases this will be a no-op because we will try opening
; something we have already tried, but in the NOVELL case this will get the
; NOVELL path searched for us.
	cmp	[Novell_Flag],2 	; On NOVELL?
	jb	short opmExit		; NO, carry set if jump
opmNoSrch:
	mov	di,bx
	mov	si,dx
	cld
CpLpF:
	lodsb
	stosb
	or	al,al
	jnz	short CpLpF

	mov	ax, 3D00h		; open (or create)
	int	21h			; Try it
					; Carry clear - NOVELL must have found it...

opmExit:
	pop	si
	pop	di
	pop	dx
	ret

OpenFile ENDP


;******************************************************************************
;
;   Read_INI
;
;   DESCRIPTION:    read and pack the SYSTEM.INI file for Win386 device
;		    initialization
;
;   ENTRY:	    bx points to buffer area where INI can be read into
;		    ds, es -> segment of buffer = DGROUP
;
;   EXIT:	    bx points to first byte of packed version
;		    di points to byte after last byte
;		    Carry set, if error, AX is DOS error code (extended)
;
;   USES:	    flags, ax, cx, dx, si, di
;
;==============================================================================

PUBLIC Read_INI
Read_INI PROC NEAR

	push	bx			; save original location
	cld
	mov	di, bx			; save buffer pointer
	mov	dx, OFFSET DGROUP:system_ini ; open image for reading
	call	OpenFile
	jnc	short file_opened
	xor	ax, ax
	stosw				; [di++] = ax	(2 null bytes)
	stosb				; to indicate 1 empty line
	push	bp
	push	es
	push	ds
	mov	ax,5900h
	int	21h
	pop	ds
	pop	es
	pop	bp
	pop	bx			; original location
	stc
	ret

file_opened:
	pusha
	push	ds
	push	es
	push	bx			; Buffer containing SYSTEM.INI name
	mov	si,offset DGROUP:WinDir_Str
	call	Get_Environment_String
	jc	short UseSYSTEMString
	push	es
	push	dx
	push	ds
	mov	di, OFFSET DGROUP:initData.ini_path
	pop	es		; ES:DI -> Buffer
	pop	si
	pop	ds		; DS:SI -> WinDir string
	cmp	byte ptr [si],0
	je	short UseSYSTEMString
	call	Validate_InitDir
	pop	bx
	pop	es
	pop	ds
	jmp	short parse_ini

UseSYSTEMString:
	pop	bx
	pop	es
	pop	ds
IFDEF	DBCS
	mov	di, bx			; ES:DI -> SYSTEM.INI name
	xor	si, si
ForwLp:
	mov	al, es:[di]
	or	al, al
	jz	short FLpDone
	inc	di
	JmpNotDbcR	FLp01
	inc	di
	jmp	short ForwLp
FLp01:
	cmp	al, ':'
	je	short FLp02
	cmp	al, '\'
	je	short FLp02
	cmp	al, '/'
	je	short FLp02
	jmp	short ForwLp
FLp02:
	mov	si, di
	jmp	short ForwLp
FLpDone:
	or	si, si
	jz	short SetNul
	mov	di, si
ELSE	; DBCS
	mov	di, bx			; ES:DI -> SYSTEM.INI name
	xor	cx,cx
	dec	cx
	xor	al,al
	cld
	repne	scasb
BackLp:
	cmp	di,bx
	jbe	short SetNul
	cmp	byte ptr [di-1],':'
	je	short SetNul
	cmp	byte ptr [di-1],'\'
	je	short SetNul
	cmp	byte ptr [di-1],'/'
	je	short SetNul
	dec	di
	jmp	short BackLp
ENDIF	; DBCS

SetNul:
	xor	al,al
	stosb
	mov	si, bx			; DS:SI -> SYSTEM.INI directory
	mov	di, OFFSET DGROUP:initData.ini_path ; ES:DI -> Buffer
	call	Validate_InitDir
parse_ini:
	popa
	mov	si, ax			; save the file handle
	mov	ah, 3Fh
	mov	bx, si
	mov	cx, 0FFFFh		; guess extremely high
	mov	dx, di
	int	21h
	jnc	short PcntOK
	xor	ax,ax			; Count = 0
PcntOK:
	mov	cx, ax			; number of bytes read

	mov	ah, 3Eh 		; close file
	mov	bx, si
	int	21h

	mov	si, di			; start of buffer
	add	di, cx			; create packed version after
					; the original version in case the
					; packing actually gets longer
					; (it is possible, if there are no
					;  comments!!!)
	push	di			; push location of completed version
scan_before:
	or	cx, cx			; to far for jcxz ins!!!
	jz	scan_done
	lodsb				; al = [si++]
	dec	cx
check:
	cmp	al, 26			;Q: Ctrl-Z  (EOF)?
	je	short scan_done 	;  Y: exit
	cmp	al, ' ' 		;Q: space?
	je	short scan_before	;  Y: skip
	cmp	al, TAB 		;Q: TAB?
	je	short scan_before	;  Y: skip
	cmp	al, ';' 		;Q: comment line?
	je	short skip_comment	;  Y: skip comment line
	cmp	al, CR			;Q: CR?
	je	short scan_before	;  Y: skip
	cmp	al, LF			;Q: LF?
	je	short scan_before	;  Y: skip

copy:	stosb				; [di++] = al
	xor	dx, dx			; before '=' found
	jcxz	short partial_line
	lodsb				; al = [si++]
	dec	cx
	cmp	al, 26			;Q: Ctrl-Z  (EOF)?
	je	short partial_line	;  Y: exit
	cmp	al, '=' 		;Q: equal found?
	je	short equal_char	;  Y: handle it
	cmp	al, CR			;Q: eol?
	jne	copy			;  N: loop and copy

eol:	call	Drop_White_Space	; remove white space at end of line
	xor	al, al			;  Y: flag end
	stosb				; [di++] = NUL
	or	dx, dx			;Q: after '='?
	jnz	short after_eq		;  Y:
	stosb				;  N: store an extra NUL
					;     one for dummy '=' & one for EOL
after_eq:
	jcxz	short scan_done
	lodsb				; al = [si++]
	dec	cx
	cmp	al, LF			;Q: LF?
	je	short scan_before	;  Y: skip
	jmp	short check		;  N: start checking with this char

equal_char:
	inc	dx			; an '=' has been found
	call	Drop_White_Space	; remove white space before '='
	xor	al, al
	stosb				; [di++] = NUL

scan_after:
	jcxz	short partial_line
	lodsb				; al = [si++]
	dec	cx
	cmp	al, ' ' 		;Q: space?
	je	short scan_after	;  Y: skip
	cmp	al, TAB 		;Q: TAB?
	je	short scan_after	;  Y: skip
copy_after:
	cmp	al, 26			;Q: Ctrl-Z  (EOF)?
	je	short partial_line	;  Y: exit
	cmp	al, CR			;Q: CR?
	je	short eol		;  Y: skip
	stosb				; [di++] = al
	jcxz	short partial_line
	lodsb				; al = [si++]
	dec	cx
	jmp	short copy_after

skip_comment:
	jcxz	short scan_done
	lodsb				; al = [si++]
	dec	cx
	cmp	al, 26			;Q: Ctrl-Z  (EOF)?
	je	short scan_done 	;  Y: exit
	cmp	al, CR			;Q: CR?
	jne	short skip_comment	;  N: skip
	jcxz	short scan_done
	lodsb				; al = [si++]
	dec	cx
	cmp	al, LF			;Q: LF?
	je	scan_before		;  Y: skip
	jmp	check			;  N: start checking with this char

partial_line:
	call	Drop_White_Space	; remove white space at end of line
	xor	al, al			; flag end of line
	stosb				; [di++] = NUL
	or	dx, dx			;Q: after '='?
	jnz	short scan_done 	;  Y:
	stosb				;  N: store an extra NUL;
					;     one for dummy '=' & one for EOL
scan_done:
	mov	ax, di			; byte after end of packed version
	pop	si			; start of packed version
	pop	bx			; original location
	mov	[Start_ini_pos_ptr], bx
	mov	di, bx
	sub	ax, si			; ax = # of bytes
	mov	[IniSzByts],ax
	inc	[IniSzByts]		; Trailing NUL added below
	mov	cx, ax
	and	cx, 3			;Q: extra bytes beyond dword multiple?
	jcxz	short no_extra		;   N:
	rep	movsb			;   Y: copy extra
no_extra:
	mov	cx, ax
	shr	cx, 2			; # of dwords to copy
	rep	movsd			; copy packed version to correct loc
	xor	al, al			; Clears carry
	stosb				; store final termination NUL
	ret

Read_INI ENDP

;******************************************************************************
;
;   Validate_InitDir
;
;   DESCRIPTION:    Validate that directory string is well formed
;
;   ENTRY:	    DS:SI -> proposed string
;		    ES:DI -> Buffer
;
;   EXIT:	    ES:DI contains WFP string of input DS:SI '\',0 terminated
;
;   USES:	    flags, ax, dx, si, di
;
;==============================================================================

PUBLIC Validate_InitDir
Validate_InitDir proc near

IFDEF	DBCS
	mov	al,[si]
	JmpNotDbcR	NoDbc50
	jmp	short IsDbc1
NoDbc50:
ENDIF	; DBCS
	cmp	byte ptr [si+1],':'
	je	short GotDrv
IFDEF	DBCS
IsDbc1:
ENDIF	; DBCS
	mov	ah,19h
	int	21h
	add	al,'A'
	mov	ah,':'
	cld
	stosw
	jmp	short FinishDrv

GotDrv:
	cld
	movsw
FinishDrv:
	cmp	byte ptr [si],'\'
	je	short GotRoot
	cmp	byte ptr [si],'/'
	je	short GotRoot
	mov	al,'\'
	stosb
	push	ds
	push	si
	push	es
	pop	ds
	mov	si,di
	mov	dl,byte ptr [si-3]
	and	dl,NOT 20h
	sub	dl,'A'-1
	mov	byte ptr [si],0
	mov	ax,4700h
	int	21h
	jnc	short SkipEnd
	mov	byte ptr [si],0
SkipEnd:
	lodsb
IFDEF	DBCS
	JmpNotDbcR	NoDbc5
	cld
	lodsb
	cmp	byte ptr [si],0
	jne	NoDbc5
	mov	di,si
	jmp	short DirSl5
NoDbc5:
ENDIF	; DBCS
	or	al,al
	jnz	short SkipEnd
	mov	di,si
	dec	di
	cmp	byte ptr es:[di-1],'\'
	je	short GotTrlSep10
IFDEF	DBCS
DirSl5:
ENDIF	; DBCS
	mov	al,'\'
	stosb
GotTrlSep10:
	pop	si
	pop	ds
GotRoot:
	cld
	lodsb
	cmp	al,'/'
	jne	short NoPathSepFix10
	mov	al,'\'
NoPathSepFix10:
	cmp	al,'\'
	jne	short NoPathSepFix11
	cmp	byte ptr es:[di-1],'\'
	jne	short NoPathSepFix11
CpLp11:
	lodsb
	cmp	al,'/'
	jne	short NoPathSepFix11
	mov	al,'\'
NoPathSepFix11:
	stosb
IFDEF	DBCS
	JmpNotDbcR	NoDbc6
	cld
	lodsb
	stosb
	cmp	byte ptr [si],0
	je	short DirSl6
NoDbc6:
ENDIF	; DBCS
	or	al,al
	jnz	short CpLp11
	dec	di		; Point at NUL
	cmp	byte ptr es:[di-1],'\'          ; Already got trailing path sep?
	je	short GotTrlSep11		; Yes
IFDEF	DBCS
DirSl6:
ENDIF	; DBCS
	mov	al,'\'
	stosb
GotTrlSep11:
	ret

Validate_InitDir ENDP

;******************************************************************************
;
;   Drop_White_Space
;
;   DESCRIPTION:
;
;   ENTRY:
;
;   EXIT:
;
;   USES:
;
;==============================================================================

PUBLIC Drop_White_Space
Drop_White_Space PROC NEAR

dws_lp: dec	di			; back up to last char stored
	mov	al, [di]		; load it
	cmp	al, ' ' 		;Q: space?
	je	short dws_lp		;  Y: backup again
	cmp	al, TAB 		;Q: TAB?
	je	short dws_lp		;  Y: backup again

	inc	di			; inc to location for next char
	ret
Drop_White_Space ENDP


;******************************************************************************
;
;   Get_Profile_String
;
;   DESCRIPTION:
;	This service will search the initialization file for a specified
;	entry and return a pointer to a string.  DO NOT MODIFY THE STRING
;	IN PLACE.  The pointer returned points into the intialization file
;	data area.  If you need to modify the string you must first copy it
;	and then modify it.
;	This service is only valid during initialization.
;
;   ENTRY:
;	DS:DX = Pointer to default string (optional)
;	DS:SI = Pointer to program name string or 0 for Win386
;	DS:DI = Pointer to key name string
;
;   EXIT:
;	If carry clear
;	    DS:DX = Pointer to ASCIIZ string from System.Ini
;	else
;	    DX is unchanged
;
;   USES:
;	Flags, may change EDX
;
;==============================================================================
PUBLIC	Get_Profile_String
Get_Profile_String PROC NEAR

	push	si
	push	bx
	push	eax
	mov	al,0FFh
	xchg	al, [Device_ini_save_byte] ; Set/get original termination char
	inc	al
	jz	short No_Dev_Rest
	dec	al
	mov	bx, [Device_ini_pos_ptr]
	mov	[bx], al		; replace nul at end of last device spec
No_Dev_Rest:
	test	si, si
	jnz	SHORT GPS_Have_Name
	mov	ax,[IniSzBytsFrmStrtW386]
	mov	si,[StrtW386SecOff]
	test	si, si
	jnz	SHORT GPS_Loop
	mov	si, offset DGROUP:WIN386_Name
	call	Find_Prog_Name_Str
	jc	SHORT GPS_Not_Found
	mov	[StrtW386SecOff],si
	mov	[IniSzBytsFrmStrtW386],ax
	jmp	short GPS_Loop

GPS_Have_Name:
	call	Find_Prog_Name_Str
	jc	SHORT GPS_Not_Found
GPS_Loop:
	call	Scan_Past_Null
	jc	SHORT GPS_Not_Found
	call	Scan_Past_Null
	jc	SHORT GPS_Not_Found
GPS_Test_Key_Name:
	cmp	BYTE PTR [si], "["		; Q: At new program section head
	je	SHORT GPS_Not_Found		;    Y: Didn't find it!
	call	Compare_Strings 		; Q: Strings match?
	jc	GPS_Loop			;    N: Keep looking
	mov	bx,di
	add	bx,cx
	cmp	BYTE PTR [bx], 0		;    Y: Q: Full string match?
	jne	GPS_Loop			;	   N: Keep looking
	call	Scan_Past_Null			; SI = Result string
	mov	dx,si
	clc
GPS_Done:
	pop	eax
	pop	bx
	pop	si
	ret

GPS_Not_Found:
	stc
	jmp	short GPS_Done

Get_Profile_String ENDP

;******************************************************************************
;
;   Get_Next_Profile_String
;
;   DESCRIPTION:
;	This service, given a pointer to a profile string, will return
;	a pointer to the next profile string with the key name provided.
;	It is used by devices which have multiple entries with the same
;	key name. First use Get_Profile_String to get the first entry
;	with a given key name and then use this service to get subsequent
;	entries. Do not modify the string returned.
;	This service is only valid during initialization.
;
;   ENTRY:
;	DS:DX = Pointer returned from previous Get_(Next)_Profile_String
;	DS:DI = Pointer to key name string
;
;   EXIT:
;	If carry clear then
;	    DS:DX = NEXT string from System.Ini
;	else
;	    No more matching entries found
;
;   USES:
;	DX, Flags
;
;==============================================================================

PUBLIC Get_Next_Profile_String
Get_Next_Profile_String PROC NEAR

	push	si
	push	bx
	push	eax
	mov	si,dx
	mov	ax,dx
	sub	ax,[Start_ini_pos_ptr]
	neg	ax
	add	ax,[IniSzByts]
	call	Scan_Past_Null
	jc	SHORT GPS_Not_Found
	jmp	GPS_Test_Key_Name

Get_Next_Profile_String ENDP

;******************************************************************************
;
;   Get_Profile_Boolean
;
;   DESCRIPTION:
;	This service returns the value of a Boolean profile entry from the
;	System.Ini file in EAX. If the profile string is not found then EAX
;	will not be modified. Profile entries are of the form:
;	    [ProgramName]
;	    KeyName=<value>
;	That is, Program Name is delineated by square brackets and KeyName
;	is followed by an equal sign. Neither name should have any spaces
;	or non printable characters. The value following the equal sign can
;	be in a number of formats. Boolean is "Yes", "No", "Y", "N", "True",
;	"False", "On", "Off", "1" or "0"(foreign versions of WIN386 may add
;	other language equivalents to the above). Logical TRUE returns -1 and
;	logical FALSE returns 0.
;	This service is only valid during initialization.
;
;   ENTRY:
;	EAX = Default value
;	DS:SI = Pointer to program name string or 0 for Win386
;	DS:DI = Pointer to key name string
;
;   EXIT:
;	If carry set
;	    Entry not found or invalid boolean value
;	    EAX = Default value
;	else If value string was null, zero flag is set and
;		EAX = Default value
;	    else
;		EAX = 0 if FALSE, 0FFFFFFFFh if TRUE System.Ini entry value
;
;   USES:
;	Flags
;
;==============================================================================
PUBLIC	Get_Profile_Boolean
Get_Profile_Boolean PROC NEAR

	push	edx
	push	si

	call	Get_Profile_String
	jc	SHORT GPB_Exit
	mov	si,dx
	cmp	BYTE PTR [si],0
	jz	SHORT GPB_Exit
	call	Convert_Boolean_String
GPB_Exit:
	pop	si
	pop	edx
	ret

Get_Profile_Boolean ENDP

;******************************************************************************
;
;   Convert_Boolean_String
;
;   DESCRIPTION:
;	This procedure will attempt to determine if the string pointed to by
;	SI is true or false.  There are many valid values for true and false.
;	A short list of valid values for true are:
;	    True, Yes, On, 1
;	For false:
;	    False, No, Off, 0
;	This list may grow to include other words such as "oui" and "ya".
;
;   ENTRY:
;	DS:SI = Pointer to ASCIIZ string to convert to boolean
;
;   EXIT:
;	If carry clear then
;	    EAX = 0 if FALSE, 0FFFFFFFFh if TRUE, zero flag NOT set
;	else
;	    String was not a valid boolean (EAX not changed)
;
;   USES:
;	Flags, AX
;
;==============================================================================

Convert_Boolean_String PROC NEAR

	push	di

	mov	di, offset DGROUP:Boolean_True_Values ; DI -> Table of "TRUE" strings
	call	CBS_Find_String 		; Q: Is it in this table
	jc	SHORT CBS_Try_False		;    N: Try false values
	xor	eax,eax
	dec	eax				;    Y: Return -1
CBS_ExitReset:
	or	si,si				; Reset zero, clear carry
CBS_Exit:
	pop	di				;	Found entry
	ret

CBS_Try_False:
	mov	di, offset DGROUP:Boolean_False_Values; DI -> Table of "FALSE" strs
	call	CBS_Find_String 		; Q: Is it in this table
	jc	SHORT CBS_Exit			;    N: Return default value
	xor	eax, eax			;    Y: Return 0
	jmp	short CBS_ExitReset

Convert_Boolean_String ENDP

CBS_Find_String PROC NEAR

	push	bx
	push	cx
	push	si
	push	es
	push	ds
	pop	es
CBS_FS_Loop:
	cmp	BYTE PTR [di], 0
	je	SHORT CBS_FS_Not_Found
	call	Compare_Strings
	jc	SHORT CBS_FS_Try_Next
	mov	bx,di
	add	bx,cx
	cmp	BYTE PTR [bx], 0		;    Y: Q: Full string match?
	je	SHORT CBS_FS_Found_String
CBS_FS_Try_Next:
	inc	di
	cmp	BYTE PTR [di], 0
	jne	short CBS_FS_Try_Next
	inc	di
	jmp	short CBS_FS_Loop

CBS_FS_Not_Found:
	stc
	jmp	SHORT CBS_FS_Exit

CBS_FS_Found_String:
	clc

CBS_FS_Exit:
	pop	es
	pop	si
	pop	cx
	pop	bx
	ret

CBS_Find_String ENDP

;******************************************************************************
;
;   Get_Profile_Decimal_Int
;
;   DESCRIPTION:
;	This service returns the value of a decimal profile entry from the
;	System.Ini file in EAX.  If the profile string is not found then EAX
;	will not be modified.  Profile entries are of the form:
;
;	    [ProgramName]
;	    KeyName=<value>
;
;	That is, ProgramName is delineated by square brackets and KeyName
;	is followed by an equal sign.  Neither name should have any spaces
;	or non printable characters.  The value following the equal sign must
;	be a decimal value.  It can optionally begin with a plus (+) or minus
;	(-) and must contain all decimal digits with no embedded spaces or
;	decimal points.
;
;   ENTRY:
;	EAX = Default value (optional)
;	DS:SI = Pointer to program name string or 0 for Win386
;	DS:DI = Pointer to key name string
;
;   EXIT:
;	If carry is set
;	    Entry was NOT found
;	    EAX = Default value (value passed to this procedure)
;	else If value string was null, zero flag is set and
;		EAX = Default value
;	    else
;		EAX = Value of System.Ini entry
;
;   USES:
;	Flags,EAX
;
;==============================================================================
PUBLIC Get_Profile_Decimal_Int
Get_Profile_Decimal_Int PROC NEAR

	push	edx
	push	si

	call	Get_Profile_String		; Q: Is this entry in file?
	jc	SHORT GPDI_Exit 		;   N: Return with carry set
	mov	si,dx
	cmp	BYTE PTR [si],0 		;   Y: Q: null value?
	jz	SHORT GPDI_Exit 		;	Y: Exit, ZF=1
	call	Convert_Decimal_String		;	N: Convert to decimal
	or	si,si				;	and return successfully
GPDI_Exit:
	pop	si
	pop	edx
	ret

Get_Profile_Decimal_Int ENDP

;******************************************************************************
;
;   Convert_Decimal_String
;
;   DESCRIPTION:
;	This service will convert a string that contains a decimal value
;	and returns the value in EAX.  It also returns a pointer to the
;	character which terminated the decimal integer value.  This is
;	useful for parsing entries such as:
;
;	    FOO=100,300
;
;	since the 100 would be returned with SI pointing to the ",".  The
;	pointer could be incremented one byte and then this service called
;	again to evaluate the second number.  Values that begin with a
;	minus will evaluate to negative numbers.  Positive values may
;	optionally begin with a plus sign.
;
;	Note that a null string or a string that does not contain a valid
;	decimal integer will return 0 and SI will not be advanced since the
;	first character of the string terminated the analysis.
;
;	This service is only valid during initialization.
;
;   ENTRY:
;	DS:SI = Pointer to ASCIIZ string to convert to integer
;
;   EXIT:
;	EAX = Value of decimal string
;	DS:SI = Pointer to terminating character (non-valid decimal char)
;
;   USES:
;	EAX, SI, Flags
;
;==============================================================================

Convert_Decimal_String PROC NEAR

	mov	al, BYTE PTR [si]
	cmp	al, "-"
	jne	SHORT CDS_Not_Negative
	inc	si
	call	Convert_Dec_No_Sign
	neg	eax
	ret

CDS_Not_Negative:
	cmp	al, "+"
	jne	SHORT Convert_Dec_No_Sign
	inc	si
IF2
.erre ($-Convert_Dec_No_Sign) EQ 0
ENDIF
;******************************************************************************
;
;   Convert_Dec_No_Sign
;
;   DESCRIPTION:
;	This PROCEDURE (it is not a service) converts a decimal string
;	but will not evaluate negative numbers.  Both Convert_Decimal_String
;	and Convert_Fixed_Point_String call this procedure to evaluate
;	strings.  It is up to the caller to negate the value if it should
;	be negative.
;
;   ENTRY:
;	DS:SI = Pointer to ASCIIZ string to convert to integer
;
;   EXIT:
;	EAX = Value of decimal string
;	DS:SI = Pointer to terminating character (non-valid decimal char)
;
;   USES:
;	EAX, SI, Flags
;
;==============================================================================

Convert_Dec_No_Sign PROC NEAR

	push	edx
	push	ecx
	xor	eax, eax			; Result = 0
CDS_Loop:
	movzx	ecx, BYTE PTR [si]		; ECX = Next char in string
	sub	cl, '0' 			; ECX = 0-9
	jc	SHORT CDS_Exit			; If carry then not a digit
	cmp	cl, 9				; Q: Greater than 9?
	ja	SHORT CDS_Exit			;    Y: Not a digit
	shl	eax, 1
	mov	edx, eax			; EDX = EAX * 2
	shl	eax, 2				; EAX = EAX * 8
	add	eax, edx			; (EAX*8) + (EAX*2) = EAX*10
	add	eax, ecx			; Put digit in place
	inc	si				; Increment string pointer
	jmp	short CDS_Loop			; And continue evaluation

CDS_Exit:
	pop	ecx
	pop	edx
	ret

Convert_Dec_No_Sign ENDP
Convert_Decimal_String ENDP

;******************************************************************************
;
;   Get_Profile_Hex_Int
;
;   DESCRIPTION:
;	This service returns the value of a hexadecimal number
;	profile entry from the System.Ini file in EAX. If the profile string
;	is not found then EAX will not be modified. Profile entries are
;	of the form:
;	    [ProgramName]
;	    KeyName=<value>
;	That is, Program Name is delineated by square brackets and KeyName
;	is followed by an equal sign. Neither name should have any spaces
;	or non printable characters. The value following the equal sign can
;	be in a number of formats. Hexadecimal is zero or more hexadecimal
;	digits(0-9, A-F) followed by a terminating character or a small or
;	capital letter 'h'. The 'h' has no effect on the value. If the value
;	following the equal sign is not a valid hexadecimal number, EAX is
;	unchanged.
;
;   ENTRY:
;	EAX = Default value (optional)
;	DS:SI = Pointer to program name string or 0 for Win386
;	DS:DI = Pointer to key name string
;
;   EXIT:
;	If carry is set
;	    Entry was NOT found
;	    EAX = Default value (value passed to this procedure)
;	else If value string was null, zero flag is set and
;		EAX = Default value
;	    else
;		EAX = Value of System.Ini entry
;
;   USES:
;	Flags,EAX
;
;==============================================================================
PUBLIC Get_Profile_Hex_Int
Get_Profile_Hex_Int PROC NEAR

	push	edx
	push	si

	call	Get_Profile_String		; Q: Found entry?
	jc	SHORT GPHI_Exit 		;   N: Exit, CF = 1
	mov	si,dx
	cmp	BYTE PTR [si],0 		;   Y: Q: null value?
	jz	SHORT GPHI_Exit 		;   N: Exit, CF = 1
	call	Convert_Hex_String		;	N: Convert string
	or	si,si				;	and return successfully
GPHI_Exit:
	pop	si
	pop	edx
	ret

Get_Profile_Hex_Int ENDP

;******************************************************************************
;
;   Convert_Hex_String
;
;   DESCRIPTION:
;	This service converts the string pointed to by DS:SI to Hexadecimal.
;	Hexadecimal is zero or more hexadecimal digits(0-9, A-F) followed
;	by a terminating character or a small or capital letter 'h'. The 'h'
;	has no effect on the value. SI is left pointing to the next byte
;	after the 'h' or if the 'h' is not present, after the last valid
;	hexadecimal digit. Use Get_Profile_String to set up SI to point
;	to the string to be parsed.
;
;   ENTRY:
;	DS:SI -> ASCIIZ string to convert to integer
;
;   EXIT:
;	EAX = Value of hexadecimal string
;	DS:SI advanced to terminating character (non-valid hex char)
;
;   USES:
;	Flags
;
;==============================================================================

Convert_Hex_String PROC NEAR

	push	ecx
	xor	ecx, ecx
CHS_Loop:
	movzx	eax, BYTE PTR [si]
	call	Force_Upper_Case
	sub	al, '0'
	jl	SHORT CHS_Exit
	cmp	al, 9
	jbe	SHORT CHS_Valid_Digit
	sub	al, 'A'-'0'
	jl	SHORT CHS_Exit
	cmp	al, 'F'-'A'
	ja	SHORT CHS_Exit
CHS_Valid_Char:
	add	al, 0Ah
CHS_Valid_Digit:
	shl	ecx, 4
	add	ecx, eax
	inc	si
	jmp	CHS_Loop

CHS_Exit:
	cmp	al,'H'-'A'		    ; Inc SI past 'H' if it exists
	jne	SHORT CHS_Not_H
	inc	si
CHS_Not_H:
	mov	eax, ecx
	pop	ecx
	ret

Convert_Hex_String ENDP

;******************************************************************************
;
;   Set_Ugly_TSR_Name
;
;   DESCRIPTION:
;	This service sets the name of an "ugly" TSR (one that will prevent
;	a DOS app. from running) to the name pointed to by DS:SI
;
;   ENTRY:
;	DS:SI = Pointer to the 8-byte name of the ugly TSR
;
;   EXIT:
;
;   USES:
;
;==============================================================================

PUBLIC Set_Ugly_TSR_Name
Set_Ugly_TSR_Name PROC NEAR

	push	di
	push	si
	push	es

	mov	di, SEG DGROUP:initData.UglyTSRName
	mov	es, di
	mov	di, OFFSET DGROUP:initData.UglyTSRName
	cld
	movsd
	movsd

	pop	es
	pop	si
	pop	di
	ret
Set_Ugly_TSR_Name ENDP


;******************************************************************************
;
;   Find_Prog_Name_Str
;
;   DESCRIPTION:
;
;   ENTRY:
;	SI = Pointer to program name string to find
;
;   EXIT:
;	If carry then
;	    Could not find a program section
;	else
;	    SI point to Program name string
;	    AX = Number of characters remaining
;
;   USES:
;	AX, SI, Flags
;
;==============================================================================

PUBLIC Find_Prog_Name_Str
Find_Prog_Name_Str PROC NEAR

	push	cx
	push	di
	push	dx
	mov	dx,si
	mov	si,[Start_ini_pos_ptr]
	mov	ax,[IniSzByts]
FPNS_Loop:
	cmp	BYTE PTR [si], "["
	je	SHORT FPNS_Test_It
FPNS_Not_It:
	call	Scan_Past_Null
	jc	SHORT FPNS_Error
	call	Scan_Past_Null
	jnc	short FPNS_Loop
FPNS_Error:
	stc
	jmp	SHORT FPNS_Exit

FPNS_Test_It:
	mov	di,si
	inc	di
	mov	si,dx
	call	Compare_Strings
	mov	si,di
	jc	short FPNS_Not_It
	add	di,cx
	cmp	BYTE PTR [di], "]"
	jne	FPNS_Not_It
	clc
FPNS_Exit:
	pop	dx
	pop	di
	pop	cx
	ret

Find_Prog_Name_Str ENDP

;******************************************************************************
;
;   Scan_Past_Null
;
;   DESCRIPTION:
;	Increment SI until reach zero at end of string
;
;   ENTRY:
;	SI = pointer to ASCIIZ string(not at zero at end of string)
;	AX = max count to end of string(in case not zero terminated)
;
;   EXIT:
;	SI = pointer to byte after zero byte at end of string
;	AX = AX on entry minus bytes scanned
;	Carry set if reached end, else carry clear
;
;   USES:
;	AX, SI, Flags
;
;==============================================================================

PUBLIC Scan_Past_Null
Scan_Past_Null PROC NEAR

	or	ax,ax
	stc
	jz	SHORT SPN_Done
SPNCont:
	inc	si
	dec	ax
	stc
	jz	SHORT SPN_Done
	cmp	BYTE PTR [si-1], 0
	jne	short SPNCont
SPN_Done:
	ret

Scan_Past_Null ENDP

;******************************************************************************
;
;   GetDeviceSpec
;
;   DESCRIPTION:
;
;   ENTRY:
;
;   EXIT:	    IF Carry clear THEN
;		      device found
;		      DS:DX points to start of name string
;		    ELSE
;		      no other device spec found
;
;   USES:	    AX, flags
;
;==============================================================================

PUBLIC GetDeviceSpec
GetDeviceSpec PROC NEAR

	push	cx
	push	si
	push	di
	cld
	mov	si, [Device_ini_pos_ptr]
	or	si, si
	jnz	short Dev_Cont
	mov	ax, [IniSzBytsFrmStrtW386]
	mov	si, [StrtW386SecOff]
	or	si, si
	jnz	short Dev_Start_Skip
	mov	si, offset DGROUP:WIN386_Name
	call	Find_Prog_Name_Str
	jc	SHORT gds_failed
	mov	[StrtW386SecOff],si
	mov	[IniSzBytsFrmStrtW386],ax
Dev_Start_Skip:
	call	Scan_Past_Null
	jc	SHORT gds_failed
	call	Scan_Past_Null
	jc	SHORT gds_failed
	jmp	short start_check

Dev_Cont:
	mov	al,0FFh
	xchg	al, [Device_ini_save_byte] ; Set/get original termination char
	inc	al
	jz	short skip_blanks
	dec	al
	mov	[si], al		; replace nul at end of last device spec
skip_blanks:
	lodsb
	or	al, al			;Q: end of entry?
	jz	short start_check	;   Y:
	cmp	al, ' ' 		; skip white space
	jbe	skip_blanks
	cmp	al, ',' 		;Q: separator for additional device specs?
	je	short chk_next		;   Y:
	xor	al, al			;   N: some other separator, so scan
	mov	cx, 0FFFFh		;      to nul for end of entry
	mov	di, si
	repne	scasb
	mov	si, di
	jmp	short start_check	;      look for another entry

chk_next:
	lodsb
	or	al, al			;Q: end of entry?
	jz	short start_check	;   Y: ignore dangling ","
	cmp	al, ' '
	jbe	chk_next		; skip white space
	cmp	al, ',' 		;Q: repeated comma?
	je	chk_next		;   Y: ignore it
	dec	si			; back to first char of device name
	jmp	short find_end		; setup for return

start_check:
	mov	dx, si
	lodsb

	or	al, al			;Q: end of buffer?
	jz	short gds_failed	;   Y:
	cmp	al, '[' 		;Q: start of a section?
	jne	short check_for_device	;   N:
gds_failed:
	stc
gds_Done:
	pop	di
	pop	si
	pop	cx
	ret

;
; look for "device=", or aliases  (i.e. "display=", "keyboard=", ...)
;
check_for_device:
	lea	di, [label_list]
chk_label:
	mov	si, dx
	call	CmpStr
	je	short found_dev_str
	add	di, 2
	cmp	word ptr [di], 0
	jne	chk_label
	mov	di, dx
	xor	al, al
	mov	cx, 0FFFFh
	repne	scasb			; search for 1st NUL
	repne	scasb			; search for 2nd NUL
	mov	si, di
	jmp	start_check

found_dev_str:
	cmp	[si], al		;Q: empty string?
	jne	short find_end		;   N:
	inc	si			;   Y: inc to start of next entry
	jmp	start_check		;      continue checking
find_end:
	mov	dx, si			; dx points to start of name

find_end_lp:
	lodsb
	or	al, al			;Q: end of entry?
	jz	SHORT end_fnd		;   Y:
	cmp	al, ' '
	jbe	SHORT end_fnd
	cmp	al, ',' 		;Q: separator for multi-device entry?
	jne	find_end_lp		;   N:
end_fnd:
	dec	si
	mov	[Device_ini_pos_ptr], si
	mov	[Device_ini_save_byte], al  ; save original termination char
	mov	byte ptr [si], 0	; nul-terminate device name
	clc
	jmp	short gds_Done

GetDeviceSpec ENDP

;******************************************************************************
;
;   CmpStr
;
;   DESCRIPTION:    Compare 2 strings
;
;   ENTRY:	    DS:SI points to INI string
;		    DS:DI points to offset of string to compare
;
;   EXIT:	    Z flag set, if strings are equal
;			AL = 0
;
;   USES:	    AL, SI
;
;==============================================================================
PUBLIC CmpStr
CmpStr PROC NEAR
	push	di
	mov	di, [di]
CS_loop:
	call	NextChar
	cmp	al, [di]
	jne	short CS_exit
	inc	di
IFDEF	DBCS
	JmpNotDbcR	CS_NoDbc
	cld
	lodsb
	cmp	al,[di]
	jne	short CS_exit
	inc	di
	jmp	short CS_loop
CS_NoDbc:
ENDIF	; DBCS
	or	al, al
	jnz	short CS_loop
CS_exit:
	pop	di
	ret
CmpStr ENDP

PUBLIC	NextChar
NextChar PROC NEAR
	lodsb
	call	Force_Upper_Case
	ret
NextChar ENDP

_TEXT	ENDS
END
