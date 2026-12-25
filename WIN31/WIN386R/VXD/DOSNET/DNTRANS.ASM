PAGE	58,132
;******************************************************************************
TITLE	DNTRANS - Messages for DOSNET device
;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp. 1986-1990
;
;   Module:   DNTRANS - Messages for DOSNET device
;
;   Version:  1.00
;
;   Date:     Jan 31, 1989
;
;   Author:   ARR
;
;******************************************************************************
;
;   CHANGE LOG:
;     DATE     VERSION	   Description
;   --------  --------	  --------------------------------------------------
;   01/31/89  1.00	  Original
;
;******************************************************************************

	.386p

	INCLUDE VMM.Inc
	INCLUDE Debug.Inc

VxD_DATA_SEG

VxD_DATA_ENDS

VxD_IDATA_SEG
	public	DNINIIgnoreFSC

BeginDoc
;
; SYSTEM.INI strings
;
; Used to cause enable or disable WM_FILESYSCHANGE from old apps.
;   The default is TRUE (send WM_FILESYSCHANGE from old apps).
;
; WARNING: THIS INI STRING IS USED ALSO BY THE DOSMGR DEVICE. Do not
;	   change one without changing the other!
;
DNINIIgnoreFSC	db	"FILESYSCHANGE",0

EndDoc

VxD_IDATA_ENDS

	END
