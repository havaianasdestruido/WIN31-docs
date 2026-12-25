;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp., 1989-1990
;
;   Title:	exew386.inc -
;
;   Version:	1.00
;
;   Date:	30-Oct-1989
;
;   Author:	RAP
;
;------------------------------------------------------------------------------
;
;   Change log:
;
;      DATE	REV		    DESCRIPTION
;   ----------- --- -----------------------------------------------------------
;   30-Oct-1989 RAP
;
;==============================================================================


W32MAGIC   equ '3W'

Win386_Combined_EXE_Header struc
w32_magic	db 2 DUP(?)	    ; Magic Number W32MAGIC
w32_version	dw ?		    ; Win386 DDK version
w32_devices	dd ?		    ; # of devices combined in file
		dd 2 DUP(?)	    ; reserved
Win386_Combined_EXE_Header ends


; After the Win386_Combined_EXE_Header is the directory of device entries.
; Win386_Combined_EXE_Entry describes each device entry.  VMM is always the
; first device listed.

Win386_Combined_EXE_Entry struc
w32_device_name db 8 DUP(' ')	    ; device name padded with spaces
w32_filepos	dd ?		    ; position in file of 32-bit EXE header
w32_hdrsize	dd ?		    ; size of 32-bit EXE header & all load tables
Win386_Combined_EXE_Entry ends


W32_Hdr_Size	equ 400h	    ; room for 63 devices
W32_Max_Devices equ (W32_Hdr_Size - (SIZE Win386_Combined_EXE_Header)) / (SIZE Win386_Combined_EXE_Entry)
