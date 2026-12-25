;
; O P T I M I Z E   S I Z E S - for block sizes in mouse.inc not defined here
;
; These numbers must be the same as the numbers where the symbol is really 
; 

	OpSizeStBlock7	equ	05bh
	OpSizeStBlock8	=	0120h

	OpQuickInitLength equ	026h	; defined in mousvars.asm
	OpVHRPutLength	equ	01Fh
	OpSRLength	equ	84h

	OpEricssonLength1 =	029h
	OpEricssonLength2 =	03Ch
	OpEricssonLength3 =	06Ah
	OpEricssonLength4 =	07Ah

	OpSIZE_ActiveArrays equ	0144h

	OpPatchLength	=	112

ifdef	HISTORICAL
	OpPatchLength	=	OpPatchLength + 2
endif	; HISTORICAL

ifdef	LCD
	OpPatchLength	=	OpPatchLength + 2
endif	; LCD

	OpPatchLength2	=	22

ifdef	Arabic
	OpAraPatchLength =	54*2*2 + 2
endif	; Arabic

;
; The following is for efficiency.  If the values change (program will
;	not assemble), temporarily define the offending symbol(s) public,
;	and check the map listing for the new value.
;

OptimizeSizeStBlock6 equ 2
OptimizeSizeStBlock7 equ 5bh
OptimizeSizeStBlock8 equ 120h

OptimizeChipIntLen =	0EEh
OptimizeBusIntLen =	0F4h
OptimizeSerIntLen =	1B3h
OptimizeIBMIntLen =	284h

if	HP
OptimizeHPIntLen =	241h
OptimizeHP_HDW_SVC_OFFSET = 209h
endif	; HP

if	AMSTRAD
OptimizeAmstradIntLen =	116h
endif	; AMSTRAD

if	HP
OptimizeHPIntLen =	OptimizeHPIntLen - 1Ah
OptimizeHP_HDW_SVC_OFFSET	=	OptimizeHP_HDW_SVC_OFFSET - 6
endif	; HP

if	AMSTRAD
OptimizeAmstradIntLen =	OptimizeAmstradIntLen - 2Eh
endif	; AMSTRAD

ifdef	Arabic
OptimizeChipIntLen =	OptimizeChipIntLen + 12h
OptimizeBusIntLen =	OptimizeBusIntLen + 12h
OptimizeSerIntLen =	OptimizeSerIntLen + 12h
OptimizeIBMIntLen =	OptimizeIBMIntLen + 12h
endif	; Arabic

ifdef	V820
OptimizeChipIntLen =	OptimizeChipIntLen + 3Fh
OptimizeBusIntLen =	OptimizeBusIntLen + 31h
OptimizeSerIntLen =	OptimizeSerIntLen + 2Bh
OptimizeIBMIntLen =	OptimizeIBMIntLen + 32h
endif	; V820

if	HP
MaxIntSize	equ	OptimizeIBMIntLen	; Currently IBM is largest
else	; NOT HP
MaxIntSize	equ	OptimizeIBMIntLen	; Currently IBM is largest
endif	; NOT HP

if	comdrv

OptimizeSizeOfStubs = 347h ; This number should = "SizeOfStubs" in INIT.LST

if	AMSTRAD
OptimizeSizeOfStubs	=	OptimizeSizeOfStubs + 54H
ifdef	V820
OptimizeSizeOfStubs	=	OptimizeSizeOfStubs - 7
endif	; V820
endif	; AMSTRAD

ifdef	LCD
OptimizeSizeOfStubs	=	OptimizeSizeOfStubs + 40H
endif	; LCD

ifdef	HP_KBLock
OptimizeSizeOfStubs	=	OptimizeSizeOfStubs + 10H
endif	; HP_KBLock

ifdef	Arabic
OptimizeSizeOfStubs	=	OptimizeSizeOfStubs + 22H
ifdef	V820
OptimizeSizeOfStubs	=	OptimizeSizeOfStubs + 05H
endif	; V820
endif	; Arabic

ifdef	V820
OptimizeSizeOfStubs	=	OptimizeSizeOfStubs - 2CH
endif	; V820

ifdef	V830
OptimizeSizeOfStubs	=	OptimizeSizeOfStubs + 11H
endif	; V830

endif	; comdrv
