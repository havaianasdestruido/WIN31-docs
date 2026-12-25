;--------------------------------------------------------------------
;
; UPDI.inc - Constants for the Universal Pointing Device Interface
;
;--------------------------------------------------------------------
    
UPDIChipAddr	= 0

; External Registers
;
UPDIAddrPtr	= UPDIChipAddr 
	UPDITest	= 01000000b
	UPDIReset	= 10000000b
	
UPDIDataReg	= UPDIChipAddr + 1

UPDIId		= UPDIChipAddr + 2
	UPDICode	= 0DEh
	
UPDITest	= UPDIChipAddr + 3
	UPDIExtTimer	= 00001000b 

; Internal Registers
;
UPDIMouseStat	= 00000000b  
	UPDIStatB3	= 00000001b
	UPDIStatB2	= 00000010b
	UPDIStatB1	= 00000100b
	UPDIDeltaB3	= 00001000b
	UPDIDeltaB2	= 00010000b
	UPDIDeltaB1	= 00100000b
	UPDIMovement	= 01000000b
	UPDIPacket	= 10000000b
UPDIData1	= 00000001b
UPDIData2	= 00000010b
UPDIData3	= 00000011b
UPDIData4	= 00000100b
UPDIInterStat	= 00000101b
UPDIInterCntl	= 00000110b
UPDIMode	= 00000111b
	UPDIHz0		= 00000000b
	UPDIHz30	= 00000001b
	UPDIHz50	= 00000010b
	UPDIHz100	= 00000011b
	UPDIHz200	= 00000100b
	UPDIDataIE	= 00001000b
	UPDITimerIE	= 00010000b
	UPDIHold	= 00100000b
	UPDIQuadrature	= 00000000b
	UPDIMSX		= 01000000b
	UPDIAbsoulute	= 10000000b
	UPDIDirect	= 11000000b


