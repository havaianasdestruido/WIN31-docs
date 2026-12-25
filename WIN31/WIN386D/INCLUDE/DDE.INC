
; DDE window messages */

WM_DDE_FIRST	    equ 	03E0H
WM_DDE_INITIATE     equ 	(WM_DDE_FIRST)
WM_DDE_TERMINATE    equ 	(WM_DDE_FIRST+1)
WM_DDE_ADVISE	    equ 	(WM_DDE_FIRST+2)
WM_DDE_UNADVISE     equ 	(WM_DDE_FIRST+3)
WM_DDE_ACK	    equ 	(WM_DDE_FIRST+4)
WM_DDE_DATA	    equ 	(WM_DDE_FIRST+5)
WM_DDE_REQUEST	    equ 	(WM_DDE_FIRST+6)
WM_DDE_POKE	    equ 	(WM_DDE_FIRST+7)
WM_DDE_EXECUTE	    equ 	(WM_DDE_FIRST+8)
WM_DDE_LAST	    equ 	(WM_DDE_FIRST+8)

;----------------------------------------------------------------------------
;|	 DDEACK structure
;|
;|	 bits of wStatus (LOWORD(lParam)) in WM_DDE_ACK message
;|	 sent in response to a WM_DDE_DATA, WM_DDE_REQUEST, WM_DDE_POKE,
;|	 WM_DDE_ADVISE, or WM_DDE_UNADVISE message.
;|
;----------------------------------------------------------------------------

ACKWSbAppReturnCode	equ	0000000011111111b
ACKWSRsvd		equ	0011111100000000b
ACKWSfBusy		equ	0100000000000000b
ACKWSfAck		equ	1000000000000000b


;----------------------------------------------------------------------------
;|	 DDEADVISE structure
;|
;|	 WM_DDE_ADVISE parameter structure for hOptions (LOWORD(lParam))
;|
;----------------------------------------------------------------------------

DDEADVISE struc

    DDEADVFlags 	dw	?
    DDEADVFormat	dw	?

DDEADVISE ends

;
; Bits of DDEADVFlags
;
ADVFfDeferUpd		equ	0100000000000000b
ADVFfAckReq		equ	1000000000000000b

;----------------------------------------------------------------------------
;|	 DDEDATA structure
;|
;|	 WM_DDE_DATA parameter structure for hData (LOWORD(lParam)).
;|	 The actual size of this structure depends on the size of
;|	 the Value array.
;|
;----------------------------------------------------------------------------

DDEDATA struc

    DDEDFlags	dw	?
    DDEDFormat	dw	?
    DDEDdata	db	?	; Start of the data speced by DDEDFormat

DDEDATA ends

;
; Bits of DDEDFlags
;
DDEDFfResponse		equ	0001000000000000b
DDEDFfRelease		equ	0010000000000000b
DDEDFfAckReq		equ	1000000000000000b

;-----------------------------------------------------------------------------
;|	 DDEPOKE structure
;|
;|	 WM_DDE_POKE parameter structure for hData (LOWORD(lParam)).
;|	 The actual size of this structure depends on the size of
;|	 the Value array.
;|
;----------------------------------------------------------------------------

DDEPOKE struc

    DDEPFlags	dw	?
    DDEPFormat	dw	?
    DDEPData	db	?	; Start of the data speced by DDEPFormat

DDEPOKE ends

;
; Bits of DDEPFlags
;
DDEPFfRelease		equ	0010000000000000b
