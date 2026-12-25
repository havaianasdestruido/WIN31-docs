;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp. 1986-1990
;
;   Title:    BANINST.INC - Includes for instance stuff via NOVELL API
;
;   Module:
;
;   Version:  0.00
;
;   Date:     12/18/89
;
;   Author:   ARR
;
;******************************************************************************
;
;   Change log:
;
;     DATE    REVISION			DESCRIPTION
;   --------  --------	-------------------------------------------------------
;   12/18/89  0.00
;
;******************************************************************************

;------------------------------------------------------------------------------
;
;			Novell Instance Data Structure
;
;------------------------------------------------------------------------------

MAXINSTITEMS	EQU	16

Novell_Inst_struc struc
NovellSeg	    DW	    ?
NovellOff	    DW	    ?
NovellSz	    DW	    ?
Novell_Inst_struc ends
