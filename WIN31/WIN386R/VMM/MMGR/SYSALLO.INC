;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp., 1988-1990
;
;   Title:	sysallo.inc -
;
;   Version:	1.00
;
;   Date:	19-Jul-1988
;
;   Author:	ARR
;
;------------------------------------------------------------------------------
;
;   Change log:
;
;      DATE	REV		    DESCRIPTION
;   ----------- --- -----------------------------------------------------------
;   19-Jul-1988 ARR Original
;
;==============================================================================

;
; This is the number of LDT selectors we reserve at the start of the LDT
;   for the ALDTSpecSel selectors
;
RES_SPEC_LDT_SELS EQU	16

;
; The maximum number of "Low memory areas" we support
;
MAXLOWREGIONS	equ	32
MAXROUNDREGIONS equ	32

MaxAGVDAInstH	equ	8	; Maximum number of instance structure
				;   handles for _Allocate_Global_V86_Data_Area
NumInstBlock	equ	32	; Number of instance structures to allocate at
				;   a time off the heap

;
; This structure defines the "Low memory areas" that can be used for space
;   in Allocate_Global_V86_Data_Area. These areas are composed of free DOS
;   memory blocks below First_V86_Page. A pointer to a list of these areas
;   is passed to _Initialize_Memory_Manger and it is processed into the
;   list at GVDALowList.
;
; NOTE: As space is allocated from these regions, LRStrtLin is increased
;	and LRCnt is decreased by the size of the allocation.
;
LowRegion_Struc struc
LRStrtLin	dd	?		; Linear adress of start of region
LRCnt		dd	?		; Size of region in bytes
LowRegion_Struc ends

;
; This structure defines odds and ends created during
;   Allocate_Global_V86_Data_Area. These areas are the result of round up
;   due to requested alignment. This allows these areas to possibly be used
;   on a subsequent Allocate_Global_V86_Data_Area call.
;
; NOTE: As space is allocated from these regions, RSStrtLin is increased
;	and RSCnt is decreased by the size of the allocation. If RSCnt
;	== 0, the structure is "free" and can be used to define a new
;	region.
;
Rounding_Struc	struc
RSStrtLin	dd	?		; Linear adress of start of region
RSCnt		dd	?		; Size of region in bytes
Rounding_Struc	ends

;
; This structure is used to describe the memory areas managed via
;   _Assign_Device_V86_Pages. The DevVMPages array is an array of
;   110h of these indexed by page number.
;
Dev_VM_Page_Struc struc
Dev_VM_Flags		db	?	; Flags
Dev_VM_Page_Struc ends

;
; Flag bits of Dev_VM_Flags
;
Dev_VM_ROMPage		equ	00000001b
Dev_VM_ROMPageBit	equ	0	; Page has Physical ROM in it
Dev_VM_RAMPage		equ	00000010b
Dev_VM_RAMPageBit	equ	1	; Page has Physical RAM in it
Dev_VM_VideoPage	equ	00000100b
Dev_VM_VideoPageBit	equ	2	; Page is a video region page
Dev_VM_WrapPage 	equ	00001000b
Dev_VM_WrapPageBit	equ	3	; Page is a page >= 100h
Dev_VM_DevGlbl		equ	00010000b
Dev_VM_DevGlblBit	equ	4	; Page is a global device page
Dev_VM_DevPerVMPage	equ	00100000b
Dev_VM_DevPerVMPageBit	equ	5	; Page is a per VM device page
Dev_VM_SYSPage		equ	01000000b
Dev_VM_SYSPageBit	equ	6	; Page is allocated to MMGR

;
; Masks for who ownes pages
;
Dev_VM_AllocedToDevGlob equ	Dev_VM_DevGlbl
Dev_VM_AllocedToDevLoc	equ	Dev_VM_DevPerVMPage
Dev_VM_AllocedToMMGR	equ	Dev_VM_SYSPage

Dev_VM_AllocedGlobal	equ	Dev_VM_AllocedToMMGR + Dev_VM_AllocedToDevGlob
Dev_VM_AllocedToDev	equ	Dev_VM_AllocedToDevGlob + Dev_VM_AllocedToDevLoc

;
; Macro for converting Linear Page number into a pointer into the
;   DevVMPages array entry for that page
;
.erre	(SIZE Dev_VM_Page_Struc) EQ 1
PageToDVMPPtr MACRO Page_Register,Scratch_Register
	add	Page_Register,offset32 DevVMPages
	ENDM
