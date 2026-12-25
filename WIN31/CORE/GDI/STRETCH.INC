;--------------------------------------------------------------
; stack frame with parameters and local variables for 
; the fabled routine, StretchBitBlt.
;
; used in stretchb.asm and stretchs.asm
;--------------------------------------------------------------

; define data structure for source and destination shadow BitBlts
BitBltParms STRUC

bbp_lpDstPD	dd	?	;destination BM descriptor
bbp_DstX	dw	?	;destination X origin
bbp_DstY	dw	?	;destination Y origin
bbp_lpSrcPD	dd	?	;source BM descriptor
bbp_SrcX	dw	?	;source X origin
bbp_SrcY	dw	?	;source Y origin
bbp_SrcXE	dw	?	;source X extent
bbp_SrcYE	dw	?	;wource Y extent
bbp_rop		dd	?	;raster op
bbp_lpBrush	dd	?	;long pointer destination brush
bbp_lpDrwMode	dd	?	;long pointer to destinations draw mode

BitBltParms  ENDS


	
	parmW	hDDC			;destination DC handle
	parmQ	dRect			;destination rectangle
	parmW	hSDC			;source DC handle
	parmQ	sRect			;source rectangle
        parmD	rop			;the rop code

; define the local variables.

; variables to keep source/destination origin and extents

     	localW	SrcX			;source x origin
	localW	SrcY			;source y origin
	localW	SrcXE			;source x extent
	localW	SrcYE			;source y extent
	localW	DstX			;destination x origin
	localW	DstY			;destination y origin
	localW	DstXE			;destination x extent
	localW	DstYE			;destination Y extent

	localW	AmitsCount

; a variable of flag byte with the equates

	localB	OpcodeFlags		;flag about the operations
		
SRC_IS_DEVICE	equ	10000000b	;source is a physical device
DST_IS_DEVICE	equ	01000000b	;destination is a physical device
SRC_IS_COLOR	equ	00100000b	;src is a color map
DST_IS_COLOR	equ	00010000b	;destination is a color map
MIRROR_X	equ	00001000b	;mirror in X while blitting
MIRROR_Y	equ	00000100b	;mirror in Y while blitting
YSHRINK		equ	00000010b	;the map shrinks in Y
OVERLAP		equ	00000001b	;source and destination overlap

	localB	AllocFlags		;to keep track of allocated buffers


MADE_INFOTABLE	equ	00000001b	;DIB info table done
MADE_SSHADOWDC	equ	00000010b	;Shadow DC created for source
MADE_DSHADOWDC  equ	00000100b	;Shadow DC created for destination
MADE_SSHADOWBM	equ	00001000b	;source shadow done
MADE_DSHADOWBM	equ	00010000b	;destination shadow done
MADE_WORK	equ	00100000b	;work buffer allocated

	localW	mode			;stretch blt mode
	localW	ShadowNeeded		;mono shadow ? 1 : 0
	localW	pDDC			;pointer to dest DC block
	localW	pSDC			;pointer to source DC block
	localV	State,%(SIZE RGNSTATE)	;state variable for region walking
	localW	wUsage			;usage flag for Get/SetDIBits

	localW	MonoWorkDC		;a monochrome DC (1 of src or dst)
	localW	MonoWorkX		;X extent of mono work BM
	localW	MonoWorkY		;Y extent of mono work BM
	localW	Mono_i			;mono banding loop variable
	localW	MonoBandSize		;band size in a loop
	localW	LastYTop		;used for region walk
	localW	LastYBottom		;used for region walk

	localD	lpSDevice		;pointer to source device structure
	localD	lpDDevice		;pointer to dest device structure
	localW	hMonoWorkBM		;the monochrome work BM
	localD	lpMonoWorkBM		;pointer to mono work BM structure
	localW	hWorkSpace		;handle to one-src-scan buffer
	localD	lpWorkSpace		;long pointer to above buffer

	localW	DVRoundUP		;round up fact for dest shadow alloc.
	localD	lpDIBInfo		;pointer to DIB info blaock
	localV	DIBInfo,%(SIZE BitmapInfoHeader + (16 * (SIZE RGBQuad)))

	localW	SScanSize		;source DIB scan size
	localW	DScanSize		;destination DIB scan size
	localW	SSadowStartX		;start phase for source shadow

	localW	ShadowDC		;DC for shadow cration
	localW	ShadowWidth		;width of shadow
	localW	ShadowHeight		;height of Shadow
	localW	SShadowBM		;handle of source shadow BM
	localW	SShadowV		;height of source shadow
	localW	DShadowBM		;handle of destination Shadow BM
	localW	DShadowV		;height of destination shadow
	localW	DestV			;corresponding ht of dst shadow
	localW	WorkSSize		;sources portion of work buffer
	localW	WorkDSize		;dst's portion of work buffer
	localW	WorkSize		;total size of work buffer
	localW	WorkSV			;sources part of work buffer
	localW	WorkDV			;destinatios part of work buffer
	localW	hWork			;handle to work buffer
	localW	SDoneV			;no of source scans done
	localW	DDoneV			;no of destinations scans done
	localW	SShadowBatchV		;no of scans in source shadow
	localW	SShadowDC		;a DC for source DC, compatible to SDC
	localW	DShadowDC		;a DC for dst DC, compatible to DDC
	localV	SSBBP,%(SIZE BitBLtParms);BitBlt parms for source shadow BitBlt
	localV	DSBBP,%(SIZE BitBltParms);BitBlt parms for dest shadow BitBlt


	localW	XDDAProc		 ;holds address of XDDA routine
	localW	XErrorTerm		 ;DDA X error
	localW	YErrorTerm		 ;DDA Y error
	localW	TransferPelProc		 ;addr of function to convert 1 pel
	localW	SShadowYStart		 ;attribute for source shadow
	localW	WorkSel			 ;segment of work buffer
	localW	pSSDC			 ;pointer to source shadow DC block
	localW  pDSDC			 ;pointer to dst shadow DC block
	localW	SShadowDoneV		 ;# of scans done in source shadow
	localW	WorkBatchSV		 ;# of src scans in work buffer
	localW	DInc			 ;offset to next dst scan
	localW  ConvertedDV		 ;scans converted by DDA
	localW	WorkDoneV		 ;# of work scans done
	localW	DShadowBatchV		 ;num in destination shadow batch
	localW	ReturnCode		 ;success/error code
	localW	SShadowBMOld		 ;original BM in shadow DC for src
	localW	DShadowBMOld		 ;original BM in shadow DC for dst
	localW	hDIBInfo		 ;handle to allocated INFO block
	localW	DDACount		 ;loop count for DDA
	localW	GDIData			 ;GDI's data segment
