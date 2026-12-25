        SUBTTL  Header and definitions
        PAGE    55,128
IFNDEF  LANGUAGE

                .ERR
                %OUT "LANGUAGE" must be defined

ELSE

TtlLang 	MACRO	?Lang
		TITLE	Windows 3 Language Driver, &?Lang
                IF1
                %OUT    Windows 3 Language Driver, &?Lang
                ENDIF
		ENDM

		TtlLang %LANGUAGE

; The ENDIF comes at the end of the file

;*******************************************************************
;*								   *
;* Language dependent driver for Windows 3.0			   *
;*								   *
;* Authors:			Anders Pehrsson, Nokia Data	   *
;*				Fernando Garcia-Duarte, Microsoft  *
;* Date of first version:	89-03-01			   *
;*								   *
;* Comment:							   *
;*	   This code is optimized for speed, not size.		   *
;*								   *
;*******************************************************************

; Revision history:
;       89-08-03 FGD    Add WEP()
;       89-06-30 FGD    Add ToUpperBuff and ToLowerBuff
;       89-06-30 FGD    Fix CompareI function (case insensitive compare)
;       89-06-28 FGD    Add CompareI function (case insensitive compare)
;       89-05-10 FGD    Rewrite all the Special Cases handling
;	89-03-29 FGD	Modify the way the tables are defined
;	89-03-27 FGD	Start optimizing speed
;	89-03-02 AP	More comments added
;	89-03-01 AP	First version

?PML	EQU	1
?WIN	=	1
memS	EQU	1

	.XLIST
	.SALL
	.XALL
	.SFCOND
	include cmacros.inc
	.LIST

fUpper		EQU	001H
fLower		EQU	002H
fAlpha		EQU	fUpper + fLower
fNum		EQU	004H
fWeight2	EQU	078H
; Secondary weight, normally 0-7 Upper case, 8-15 Lower case
Weight2_0	EQU	000H
Weight2_1	EQU	008H
Weight2_2	EQU	010H
Weight2_3	EQU	018H
Weight2_4	EQU	020H
Weight2_5	EQU	028H
Weight2_6	EQU	030H
Weight2_7	EQU	038H
Weight2_8	EQU	040H
Weight2_9	EQU	048H
Weight2_10	EQU	050H
Weight2_11	EQU	058H
Weight2_12	EQU	060H
Weight2_13	EQU	068H
Weight2_14	EQU	070H
Weight2_15	EQU	078H

fSpecial	EQU	080H		; Look into SpecialTab also

SpecialStruct   STRUC
Entry           DB      ?
SpecialChr1     DB      ?
SpecialChr2     DB      ?
Replacement     DB      ?
FunctionDef     DW      ?
SpecialStruct	ENDS


	SUBTTL	Languge dependent tables
	PAGE

	sBegin	CODE
	assumes CS,CODE

; The reason for putting the tables in the code segment is to have
; both DS and ES available for the string compare function

IncLang 	MACRO	?Lang
		IF1
			%out Language Module for Windows
			%out Version: &?Lang
		ENDIF

		INCLUDE lang&?Lang.inc
		ENDM

		IncLang %LANGUAGE


;****************************************************************
;*								*
;* Language dependent tables coming from lang$(LAN).inc         *
;*								*
;* The entries on this tables are:                              *
;*        SortWght - Sorting weights for each character.        *
;*                   The value also tells if Letter-NonLetter   *
;*        LowCase  - Lowercase character                        *
;*        UppCase  - Uppercase character                        *
;*        FlagTbl  - Secondary weight plus Flags (Alpha,        *
;*                   Upper, Lower, Number and Special)          *
;*								*
;****************************************************************

; The definitions of Letter and NonLetter are NOT used outside the table generation

Letter          EQU     154
NonLetter	EQU	0


        errnz   <SortWghtEnd - SortWght - 256>
        errnz   <LowCaseEnd - LowCase - 256>
        errnz   <UppCaseEnd - UppCase - 256>
        errnz   <FlagTblEnd - FlagTbl - 256>

IFDEF   SPECIALCHR
SpecialTabLen   EQU     SpecialEnd - SpecialTab
ENDIF

	SUBTTL	Language independent data
	PAGE

;****************************************************************
;*								*
;* Table to dipatch to requested function			*
;*								*
;****************************************************************

LabelCP DispatchTab
	DW	codeOFFSET Version
	DW	codeOFFSET Compare
	DW	codeOFFSET ToUpper
	DW	codeOFFSET ToLower
        DW      codeOFFSET ToUpperBuff
        DW      codeOFFSET ToLowerBuff
	DW	codeOFFSET IsAlpha
	DW	codeOFFSET IsAlphaNum
	DW	codeOFFSET IsUpper
	DW	codeOFFSET IsLower
LabelCP DispatchTabEnd
DispatchTabLen	EQU	(DispatchTabEnd-DispatchTab)/(TYPE DispatchTab)

	SUBTTL	Public Procedures
	PAGE

;****************************************************************
;*								*
;*								*
;* This is the only entry point in the Language driver DLL	*
;* This entry point must be EXPORTED in .DEF file with an	*
;* Ordinal number 1.						*
;*								*
;* PUBLIC Procedures						*
;*      int FAR PASCAL Dispatch (message, wParam, lParam)       *
;*              WORD message            /* function number */   *
;*		WORD wParam		/* char or length */	*
;*		DWORD lParam		/* string pointer or	*
;*					   pointer to string	*
;*					   array */		*
;*								*
;*	Value of message:      Function to be called:		*
;*	-----------------      ----------------------		*
;*		0		Version 			*
;*		1		Compare 			*
;*              2               ToUpper                         *
;*              3               ToLower                         *
;*              4               ToUpperBuff                     *
;*              5               ToLowerBuff                     *
;*              6               IsAlpha                         *
;*              7               IsAlphaNum                      *
;*              8               IsUpper                         *
;*              9               IsLower                         *
;*								*
;*								*
;****************************************************************

;****************************************************************
;*								*
;* Dispatch							*
;*								*
;* Registers unmodified:					*
;*	DS, SI, DI, BP						*
;* Registers modified:						*
;*	BX (and others depending on sub-function)		*
;*								*
;****************************************************************

cProc	Dispatch,<FAR,PUBLIC>,<si,di>
	ParmW	message
	ParmW	wParam
	ParmD	lParam

        LocalB  Weight1a ; Secondary weight of original char from first string
        LocalB  Weight2a ; Secondary weight of original char from second string
IFDEF SPECIALCHR
        LocalB  ScndChrFlag     ; Flag to know if there is a second chr to consider
ENDIF ; SPECIALCHR

cBegin	Dispatch

	mov	bx,message		; Function number
	cmp	bx,DispatchTabLen
	jae	DispatchExit		; Invalid

	shl	bx,1
	errnz	<(TYPE DispatchTab)-2>
	call	DispatchTab[bx]

DispatchExit:				; AX contains return value
	cEnd	Dispatch


;****************************************************************
;*								*
;* WEP()                                                        *
;*								*
;*                                                              *
;*                                                              *
;*                                                              *
;*                                                              *
;*								*
;****************************************************************

cProc   WEP,<FAR,PUBLIC>
;;      ParmW   wParam       ;;Is this OK?

cBegin  nogen

        ret 2

cEnd    nogen


	SUBTTL	Local Procedures
	PAGE

;****************************************************************
;*								*
;*								*
;* Return version number in AX					*
;*								*
;*  wParam and lParam are not used;				*
;*								*
;* Registers modified:						*
;*	AX			Returned version number 	*
;*								*
;****************************************************************

Version PROC	NEAR
	mov	ax,0100H		; ????
	ret
Version ENDP

;****************************************************************
;*								*
;*								*
;* Compare string function  (both case sensitive & insensitive) *
;*								*
;*  wParam : 0 = case sensitive; 1 = case insensitive           *
;*  lParam : Long ptr to an array of two LPSTRs (Str1 and Str2) *
;*								*
;* Registers modified:						*
;*	AX			Return value (-1, 0, or 1)	*
;*	BX, CX, DX, SI, DI, ES	Work registers			*
;*								*
;****************************************************************

Compare PROC	NEAR
	push	ds
	les	di,lParam		; A pointer to an array of two pointers
	lds	si,es:[di]
	les	di,es:[di + 4]

        xor     ax,ax
	mov	Weight1a,al
	mov	Weight2a,al

IFDEF SPECIALCHR
        mov     ScndChrFlag,al
ENDIF ; SPECIALCHR

; Register usage in loop:
;
;	DS:SI		Pointer to character in first string
;	ES:DI		Pointer to character in second string
;	AL		Character, or wheight of dito, in first string
;	AH		Character, or wheight of dito, in second string
;	BX		Used for look-up
;	CL		Saved character of first string
;	CH		Saved character of second string
;	DL		Flags of character in first string
;	DH		Flags of character in second string

LoopC1:
	mov	al,ds:[si]
	mov	ah,es:[di]

        or      al,al
	jnz	@F
	jmp	CompareRetEnd		; End of first string
@@:
        or      ah,ah
	jnz	@F
	jmp	CompareRetEnd		; End of second string
					;	(but not of first)
@@:

IFDEF SPECIALCHR
        cmp     ScndChrFlag,0
        jz      OutScndChr
        test    ScndChrFlag,1
        jz      TryOthFlag
        mov     al,cl
TryOthFlag:
        test    ScndChrFlag,2
        jz      ClearFlag
        mov     ah,ch
ClearFlag:
        mov     ScndChrFlag,0
OutScndChr:
ENDIF ; SPECIALCHR


; Get the weight and flags of the characters
; Also, check if case sensitive or not.

        xor     bx,bx
        cmp     wParam,0        ; Check if case insensitive (wParam != 0)
        jz      NoCaseIns
	mov	bl,al
        mov     al,LowCase[bx]          ; Convert both chrs to lowcase.
        mov     bl,ah                   ; The rest is the same
        mov     ah,Lowcase[bx]

NoCaseIns:

        mov     cx,ax                   ; Save for special cases

;	First string
        mov     bl,al
        mov     al,SortWght[bx]
        mov     dl,FlagTbl[bx]

;	Second string
	mov	bl,ah
        mov     ah,SortWght[bx]
        mov     dh,FlagTbl[bx]


; Now AL and AH contains the sorting weight of the characters (not the
;	characters themself)


IFDEF   SPECIALCHR
;**********************************
; Begin special case check
;**********************************

; We now might have a special case. Check for it

IFDEF DEBUG
        int     3
ENDIF ; DEBUG

        test    dx,(fSpecial SHL 8) + fSpecial
	jnz	@F
	jmp	NotSpecAtAll
@@:

;       At least one of the characters is special case


;	First string
Spec1:
	test	dl,fSpecial
        jz      Spec2
        xor     bx,bx

LoopSpec1:
        cmp     cl,SpecialTab[bx].Entry
	jne	NotThis1
        xor     cl,cl                     ;Make this zero to indicate 1st str.
        jmp     SpecialTab[bx].FunctionDef

NotThis1:
	add	bx,TYPE SpecialStruct
	cmp	bx,SpecialTabLen
	jb	LoopSpec1

; Not in table, check second string

;       Second string
Spec2:

        test    dh,fSpecial
        jz      NotSpec2
        xor     bx,bx

LoopSpec2:
        cmp     ch,SpecialTab[bx].Entry
        jne     NotThis2
        jmp     SpecialTab[bx].FunctionDef

NotThis2:
	add	bx,TYPE SpecialStruct
	cmp	bx,SpecialTabLen
        jb      LoopSpec2

; Not in table, then get out of here
NotSpec2:
        jmp     NotSpecAtAll


IFDEF COMPRESS1
;
;

CompressA:
        or      cl,cl
        jnz     TryC1Str2
        mov     cl,ds:[si+1]
        cmp     cl,SpecialTab[bx].SpecialChr1
        jz      Cprs1Str1
        cmp     cl,SpecialTab[bx].SpecialChr2
        jnz     EndCprs1S1
Cprs1Str1:
        mov     cl,SpecialTab[bx].Replacement
        mov     ScndChrFlag,1
        jmp     SHORT Spec2

TryC1Str2:
        mov     ch,es:[di+1]
        cmp     ch,SpecialTab[bx].SpecialChr1
        jz      Cprs1Str2
        cmp     ch,SpecialTab[bx].SpecialChr2
        jnz     EndCprs1S2
Cprs1Str2:
        mov     ch,SpecialTab[bx].Replacement
        add     ScndChrFlag,2

EndCprs1S2:
        jmp     NotSpecAtAll

EndCprs1S1:
        or      cl,1
        jmp     Spec2



ENDIF ; COMPRESS1


IFDEF COMPRESS2
;
;

CompressB:
        or      cl,cl
        jnz     TryC2Str2
        mov     cl,ds:[si+1]
        or      cl,cl
        jz      EndC2S1
        cmp     cl,SpecialTab[bx].SpecialChr1
        jz      Cprs2Str1
        cmp     cl,SpecialTab[bx].SpecialChr2
        jnz     EndC2S1
Cprs2Str1:
        inc     si
        mov     al,SpecialTab[bx].Replacement
        xor     bx,bx
        mov     bl,al
        mov     al,SortWght[bx]
        mov     dl,FlagTbl[bx]
EndC2S1:
        or      cl,1
        jmp     Spec2

TryC2Str2:
        mov     ch,es:[di+1]
        or      ch,ch
        jz      EndCprs2
        cmp     ch,SpecialTab[bx].SpecialChr1
        jz      Cprs2Str2
        cmp     ch,SpecialTab[bx].SpecialChr2
        jnz     EndCprs2
Cprs2Str2:
        inc     di
        mov     ah,SpecialTab[bx].Replacement
        xor     bx,bx
        mov     bl,ah
        mov     ah,SortWght[bx]
        mov     dh,FlagTbl[bx]

EndCprs2:
        jmp     NotSpecAtAll



ENDIF ; COMPRESS2


IFDEF EXPAND1
;
;

ExpandA:
        or      cl,cl
        jnz     TryE1Str2
        mov     cl,SpecialTab[bx].SpecialChr2
        mov     ScndChrFlag,1
        dec     si
        mov     al,SpecialTab[bx].SpecialChr1
        xor     bx,bx
        mov     bl,al
        mov     al,SortWght[bx]
        mov     dl,FlagTbl[bx]
        jmp     Spec2

TryE1Str2:
        mov     ch,SpecialTab[bx].SpecialChr2
        add     ScndChrFlag,2
        dec     di
        mov     ah,SpecialTab[bx].SpecialChr1
        xor     bx,bx
        mov     bl,ah
        mov     ah,SortWght[bx]
        mov     dh,FlagTbl[bx]

EndExp1:
;       jmp     SHORT NotSpecAtAll     ;Carefull. If you add other
                                       ;module then this jmp has to
                                       ;be enabled.

ENDIF ; EXPAND1



NotSpecAtAll:

;**********************************
; End special case check
;**********************************

ENDIF   ; IFDEF SPECIALCHR


; Now we got something to compare

	cmp	al,ah
	ja	CompareRetGT
	jb	CompareRetLT

; Equal
; IF secondary weights not same
;	AND no unequal secondary weights earlier
; THEN
;	save secondary weights

	and	dx,(fWeight2 SHL 8) + fWeight2
	cmp	dl,dh
	je	@F
	cmp	Weight1a,0
	jne	@F
	cmp	Weight2a,0
	jne	@F
	mov	Weight1a,dl
	mov	Weight2a,dh
@@:
; Equal so far, check next characters

	inc	si
	inc	di
	jmp	LoopC1

; One or both of the strings has ended
; Check which (or both). It is assumed that all characters (except NUL) has
;	a non zero sorting weight

CompareRetEnd:
	cmp	al,0
	ja	CompareRetGT
	cmp	ah,0
	ja	CompareRetLT

; Equal, compare secondary weights also
	mov	al,Weight1a
	cmp	al,Weight2a
	ja	CompareRetGT
	jb	CompareRetLT
CompareRetEQ:
        xor     ax,ax
	jmp	SHORT CompareRet
CompareRetLT:
	mov	ax,-1
	jmp	SHORT CompareRet
CompareRetGT:
	mov	ax,1
;	jmp	SHORT CompareRet
CompareRet:
	pop	ds
	ret
Compare ENDP

	PAGE
;****************************************************************
;*								*
;*								*
;* Convert string to upper case 				*
;*								*
;*  wParam : Unused                                             *
;*  lParam : LPSTR to the string to be converted,               *
;*           null-terminated, or single character               *
;*           with high order word equal to zero.                *
;*								*
;*								*
;*  Returns in AX the count of characters converted		*
;*								*
;* Registers modified:						*
;*      AX, BX, CX, SI, ES, DI          Work registers          *
;*								*
;****************************************************************

ToUpper PROC	NEAR
	les	si,lParam		; Far pointer to string

        xor     bx,bx

        mov     cx,es
        jcxz    SingleUpp               ; Check if single chr
        inc     cx                      ; Take care of te case of sign propagation
        jz      SingleUpp

        cld
        mov     di,si

LoopToU:                                ; Uppercase the whole string
        lods    byte ptr es:[si]
        mov     bl,al
        mov     al,UppCase[bx]
        stosb
        or      al,al
        jnz     LoopToU

        mov     dx,es
        mov     ax,word ptr lParam      ; dx:ax points to original string
        ret

SingleUpp:                              ; Uppercase a single character
        mov     ax,si
        mov     bl,al
        mov     al,UppCase[bx]
        xor     dx,dx                   ; dx = 0;  ax = uppercase chr.
        ret

ToUpper ENDP

	PAGE
;****************************************************************
;*								*
;*								*
;* Convert string to lower case                                 *
;*								*
;*  wParam : Unused                                             *
;*  lParam : LPSTR to the string to be converted,               *
;*           null-terminated, or single character               *
;*           with high order word equal to zero.                *
;*								*
;*								*
;*  Returns in AX the count of characters converted		*
;*								*
;* Registers modified:						*
;*      AX, BX, CX, SI, ES, DI          Work registers          *
;*								*
;****************************************************************

ToLower PROC    NEAR
	les	si,lParam		; Far pointer to string

        xor     bx,bx

        mov     cx,es
        jcxz    SingleLow               ; Check if single chr
        inc     cx                      ; Take care of te case of sign propagation
        jz      SingleLow

        cld
        mov     di,si

LoopToL:                                ; Lowercase the whole string
        lods    byte ptr es:[si]
        mov     bl,al
        mov     al,LowCase[bx]
        stosb
        or      al,al
        jnz     LoopToL

        mov     dx,es
        mov     ax,word ptr lParam      ; dx:ax points to original string
        ret

SingleLow:                              ; Lowercase a single character
        mov     ax,si
        mov     bl,al
        mov     al,LowCase[bx]
        xor     dx,dx                   ; dx = 0;  ax = lowercase chr.
        ret

ToLower ENDP

	PAGE
;****************************************************************
;*								*
;*								*
;* Convert buffer to upper case                                 *
;*								*
;*  wParam : Count of characters to be converted. if zero,      *
;*           the length is 64K (65,536).                        *
;*  lParam : LPSTR to the string to be converted;		*
;*								*
;*  Returns in AX the count of characters converted		*
;*								*
;* Registers modified:						*
;*	AX, BX, CX, SI, ES		Work registers		*
;*								*
;****************************************************************

ToUpperBuff     PROC    NEAR
        les     si,lParam
        mov     cx,wParam

        xor     bx,bx
LoopToUBuf:
        mov     bl,es:[si]
        mov     al,UppCase[bx]
        mov     es:[si],al
        inc     si
        loop    LoopToUBuf

        mov     ax,wParam
        ret

ToUpperBuff     ENDP

	PAGE
;****************************************************************
;*								*
;*								*
;* Convert buffer to lower case                                 *
;*								*
;*  wParam : Count of characters to be converted. if zero,      *
;*           the length is 64K (65,536).                        *
;*  lParam : LPSTR to the string to be converted;		*
;*								*
;*  Returns in AX the count of characters converted		*
;*								*
;* Registers modified:						*
;*	AX, BX, CX, SI, ES		Work registers		*
;*								*
;****************************************************************

ToLowerBuff     PROC    NEAR
        les     si,lParam
        mov     cx,wParam

        xor     bx,bx
LoopToLBuf:
        mov     bl,es:[si]
        mov     al,LowCase[bx]
        mov     es:[si],al
        inc     si
        loop    LoopToLBuf

        mov     ax,wParam
        ret

ToLowerBuff     ENDP

	PAGE
;****************************************************************
;*								*
;* Local procedure to check Flags				*
;*	upon entry AH is assumed to contain flags to check for	*
;*      return TRUE (1) or FALSE (0)                            *
;*								*
;* Registers modified:						*
;*	AX		Return value				*
;*	BX		Work register				*
;*								*
;****************************************************************

IsSomething	PROC	NEAR
	mov	bx,wParam		; Character to check
	mov	bh,0
        mov     al,FlagTbl[bx]
	and	al,ah

        jz      IsFalse         ; jump if FALSE
        mov     ax,1
        ret
IsFalse:
        xor     ax,ax
	ret
IsSomething	ENDP

	PAGE
;****************************************************************
;*								*
;*								*
;* Check if character is Alpha (letter) 			*
;*								*
;*  wParam : LOBYTE contains the character to be checked	*
;*  lParam : Unused						*
;*								*
;*   Returns in AX, TRUE or FALSE.				*
;*								*
;* Registers used:						*
;*	See procedure IsSomething				*
;*								*
;****************************************************************

IsAlpha PROC	NEAR
	mov	ah,fAlpha
	call	IsSomething
	ret
IsAlpha ENDP

;****************************************************************
;*								*
;*								*
;* Check if character is Alpha (letter or digit)		*
;*								*
;*  wParam : LOBYTE contains the character to be checked	*
;*  lParam : Unused						*
;*								*
;*  Returns in AX, TRUE or FALSE				*
;*								*
;* Registers used:						*
;*	See procedure IsSomething				*
;*								*
;****************************************************************

IsAlphaNum	PROC	NEAR
	mov	ah,fAlpha + fNum
	call	IsSomething
	ret
IsAlphaNum	ENDP

	PAGE
;****************************************************************
;*								*
;*								*
;* Check if character is Upper case letter			*
;*								*
;*  wParam : LOBYTE contains the character to be checked	*
;*  lParam : Unused						*
;*								*
;*  Returns in AX, TRUE or FALSE				*
;*								*
;* Registers used:						*
;*	See procedure IsSomething				*
;*								*
;****************************************************************

IsUpper PROC	NEAR
	mov	ah,fUpper
	call	IsSomething
	ret
IsUpper ENDP

;****************************************************************
;*								*
;*								*
;* Check if character is Lower case letter			*
;*								*
;*  wParam : LOBYTE contains the character to be checked	*
;*  lParam : Unused						*
;*								*
;*  Returns in AX, TRUE or FALSE				*
;*								*
;* Registers used:						*
;*	See procedure IsSomething				*
;*								*
;****************************************************************

IsLower PROC	NEAR
	mov	ah,fLower
	call	IsSomething
	ret
IsLower ENDP



	sEnd	CODE

ENDIF   ;LANGUAGE


	END
