PAGE 58,132
;******************************************************************************
TITLE BDTEXT.ASM -- BlockDev Text and System.Ini Strings
;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp., 1990
;
;   Title:	BDTEXT.ASM -- BlockDev Text and System.Ini Strings
;
;   Version:	3.10
;
;   Date:	23-Aug-1990
;
;   Author:	RAL
;
;------------------------------------------------------------------------------
;
;   Change log:
;
;      DATE	REV		    DESCRIPTION
;   ----------- --- -----------------------------------------------------------
;   23-Aug-1990 RAL Original -- Replaces VHDTEXT.ASM
;
;==============================================================================

	.386


	PUBLIC	BD_VHIRQ_String
	PUBLIC	BD_DMA_Buff_String

	.XLIST
	INCLUDE VMM.Inc
	.LIST


VxD_IDATA_SEG

BeginMsg
;------------------------------------------------------------------------------
;
;   This system.ini flag is used to turn off the IRQ virtualization of the
;   BlockDev.  It is on by default for all non-MCA machines.  Some hard
;   disks are not comptaible with the feature and so this switch was put in
;   to allow it to be turned off.  In version 3.10, this string may also
;   be used to force interrupt virtualization on.
;
;------------------------------------------------------------------------------

BD_VHIRQ_String LABEL BYTE
	db	"VirtualHDIRQ", 0


;------------------------------------------------------------------------------
;
;   This system.ini flag is used to force the automatic DMA buffer allocation
;   done by BlockDev to a specific size.  If this entry is set to 0 then
;   the BlockDev VxD will not request any DMA buffer.  Otherwise, the value
;   specifies the number of K bytes (in decimal) to reserve for the DMA
;   buffer.  On AT architecture machines, the default is 0.  On microchanel
;   machines, or machines that report that the disk is using DMA channel 3,
;   the default is 64 unless SmartDrv is double buffering disk I/O in which
;   case the default is 0.
;
;------------------------------------------------------------------------------

BD_DMA_Buff_String LABEL BYTE
	db	"HardDiskDMABuffer", 0

EndMsg

VxD_IDATA_ENDS

	END
