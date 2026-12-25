;*
;*	dbcs.inc :  DBCS support



;********** JmpNotDbc **********
;*	entry: al = first character
;*	* jump to label if not first byte of D.B. character
;*	* Trashes nothing except flags

JmpNotDbc MACRO label
	push	eax
	and	eax,0ffh
	VMMCall	Test_DBCS_Lead_Byte
	pop	eax
	jb	short label
ENDM

JmpNotDbcR MACRO label
	push	ax
	and	ax,0ffh
	call	Test_DBCS_Lead_Byte
	pop	ax
	jb	short label
ENDM

