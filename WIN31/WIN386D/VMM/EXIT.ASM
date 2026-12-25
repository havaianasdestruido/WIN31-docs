PAGE 58,132
;******************************************************************************
TITLE exit.asm -
;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp., 1988-1990
;
;   Title:	exit.asm -
;
;   Version:	1.00
;
;   Date:	20-Jul-1988
;
;   Author:	RAP
;
;------------------------------------------------------------------------------
;
;   Change log:
;
;      DATE	REV		    DESCRIPTION
;   ----------- --- -----------------------------------------------------------
;   20-Jul-1988 RAP
;
;==============================================================================
.lfcond 				; list false conditionals
.386p


;******************************************************************************
;	D E F I N E S
;******************************************************************************
	include vmmsys.inc
	include debug.inc


;******************************************************************************
;	D A T A
;******************************************************************************


;******************************************************************************
;	E X T E R N A L   R E F E R E N C E S
;******************************************************************************
VMM_DATA_SEG

Extrn	loaderData:dword
Extrn	VMM_PD_Base:dword

VMM_DATA_ENDS

VMM_CODE_SEG
VMM_CODE_ENDS


;******************************************************************************

VMM_CODE_SEG

;******************************************************************************
;
;   Return_To_RM
;
;   DESCRIPTION:    copies loaderData & ExitCode back to lower memory and jumps
;		    to ExitCode to return to real mode
;
;   WARNING WARNING DANGER DANGER! This can be called by _InitializeMemoryManger
;	This means ANYTHING and EVERYTHING is invalid BE CAREFUL ABOUT
;	ASSUMPTIONS IN HERE.
;
;   ENTRY:
;
;   EXIT:	    jumps to "ExitCode" routine in lower memory
;
;   USES:
;
;==============================================================================

BeginProc Return_To_RM, PUBLIC

	Begin_Touch_1st_Meg		    ; Make sure OK to touch 1st Mb

	mov	esi, [loaderData]
	mov	ebx, esi
	les	edi, [esi.exit_pos]	    ; es:edi points to correct location
					    ; for loaderData & ExitCode
					    ; ds:esi points to upper memory copy
	movzx	ecx, [esi.exit_size]	    ; # of bytes to copy
	shr	ecx, 2			    ; # of dwords
	cld
	rep	movsd			    ; copy upper memory copy back to
					    ; original position

	jmp	fword ptr [ebx.exit_code]   ; now far jump to ExitCode
EndProc Return_To_RM

VMM_CODE_ENDS


END
