	PAGE	,132
	TITLE	Windows Profiler Interface Routines
;***************************************************************************
;
;   PROFC.ASM
;
;	This file contains the interface routines to call when using the
;	Windows/286 or Windows/386 profiler.  The following user-callable
;	routines are included:
;
;	ProfInsChk()	- Profiler installation check
;	ProfSetup()	- Specify non-default setup (buffer sizes, etc.)
;	ProfSampRate()	- Specify non-default sampling rate
;	ProfStart()	- Start sampling
;	ProfStop()	- Stop sampling
;	ProfClrBuf()	- Clear sample buffer
;	ProfFlush()	- Flush buffers to disk
;	ProfFinish()	- Finish profiling and clean up
;
;***************************************************************************


?PLM = 1			; Pascal/PLM calling conventions
?TF  = 1			; Tight Flag, assume SP okay at proc end
memS = 1			; Small model, BUT uses FAR calls

.xlist
	include cmacros.inc
.list


;***************************************************************************
;			    E Q U A T E S
;***************************************************************************

MPX	equ	2fh		; Multiplex Interrupt #

PRO_ID	equ	45h		; Windows Profiler Multiplex ID

PRO_INSCHK	equ	0	; Installation check subfunction
PRO_SETUP	equ	1	; Setup subfunction
PRO_RATE	equ	2	; Set sampling rate subfunction
PRO_START	equ	3	; Start sampling subfunction
PRO_STOP	equ	4	; Stop sampling subfunction
PRO_CLEAR	equ	5	; Clear CS:IP buffer subfunction
PRO_FLUSH	equ	6	; Flush buffers subfunction
PRO_FINISH	equ	7	; Finished profiling subfunction


;***************************************************************************
;		   I N T E R F A C E   R O U T I N E S
;***************************************************************************

sBegin code
assumes cs,code
assumes ds,data


;-----------------------------------------------------------------------
;
;    ProfInsChk
;
;	Checks if the Windows/286 or /386 profiler is installed.
;
;    Arguments: None
;
;    Returns:	0  if no profiler installed
;		1  if Windows/286 profiler installed
;		2  if Windows/386 profiler installed
;
;    Prototype: int far pascal ProfInsChk(void)
;
;-----------------------------------------------------------------------

cProc	ProfInsChk,<PUBLIC, FAR, NODATA, ATOMIC>,<>
cBegin
	mov	ax,(PRO_ID SHL 8) OR PRO_INSCHK   ; ah = PROF_ID, al = subfunc
	int	MPX

	xor	ah,ah			; al has installed flag
cEnd


;-----------------------------------------------------------------------
;
;    ProfSetup
;
;	Allows non-default buffer size and output limit to be
;	specified.  This call only applies to the Windows/386 profiler,
;	it is ignored by the 286 version.
;
;    Arguments: CSIP_size	- Desired CS:IP buffer size in K bytes
;		CSIP_limit	- CS:IP file output limit in K bytes
;
;    Returns:	Nothing
;
;    Prototype: void far pascal ProfSetup(short,short)
;
;-----------------------------------------------------------------------

cProc	ProfSetup,<PUBLIC, FAR, NODATA, ATOMIC>,<>

ParmW CSIP_size
ParmW CSIP_limit

cBegin
	mov	ax,(PRO_ID SHL 8) OR PRO_SETUP	; setup regs and do it!
	mov	bx,CSIP_size
	mov	cx,CSIP_limit
	int	MPX
cEnd


;-----------------------------------------------------------------------
;
;    ProfSampRate
;
;	Allows non-default sampling rate to be specified.
;
;    Arguments: Rate286 - Sampling rate for use under Windows/286
;		Rate386 - Sampling rate for use under Windows/386
;
;    Returns:	Nothing
;
;    Prototype: void far pascal ProfSampRate(short,short)
;
;-----------------------------------------------------------------------

cProc	ProfSampRate,<PUBLIC, FAR, NODATA, ATOMIC>,<>

ParmW Rate286
ParmW Rate386

cBegin
	mov	ax,(PRO_ID SHL 8) OR PRO_RATE
	mov	bx,Rate286
	mov	cx,Rate386
	int	MPX
cEnd


;-----------------------------------------------------------------------
;
;    ProfStart
;
;	Begins the sampling of program CS:IP values.
;
;    Arguments: None
;
;    Returns:	Nothing
;
;    Prototype: void far pascal ProfStart(void)
;
;-----------------------------------------------------------------------

cProc	ProfStart,<PUBLIC, FAR, NODATA, ATOMIC>,<>

cBegin
	mov	ax,(PRO_ID SHL 8) OR PRO_START
	int	MPX
cEnd


;-----------------------------------------------------------------------
;
;    ProfStop
;
;	Stops the sampling of program CS:IP values.
;
;    Arguments: None
;
;    Returns:	Nothing
;
;    Prototype: void far pascal ProfStop(void)
;
;-----------------------------------------------------------------------

cProc	ProfStop,<PUBLIC, FAR, NODATA, ATOMIC>,<>

cBegin
	mov	ax,(PRO_ID SHL 8) OR PRO_STOP
	int	MPX
cEnd


;-----------------------------------------------------------------------
;
;    ProfClear
;
;	Clears the CS:IP buffer.
;
;    Arguments: None
;
;    Returns:	Nothing
;
;    Prototype: void far pascal ProfClear(void)
;
;-----------------------------------------------------------------------

cProc	ProfClear,<PUBLIC, FAR, NODATA, ATOMIC>,<>

cBegin
	mov	ax,(PRO_ID SHL 8) OR PRO_CLEAR
	int	MPX
cEnd


;-----------------------------------------------------------------------
;
;    ProfFlush
;
;	Flush the contents of the CS:IP and SEG buffers to disk.
;
;    Arguments: None
;
;    Returns:	Nothing
;
;    Prototype: void far pascal ProfFlush(void)
;
;-----------------------------------------------------------------------

cProc	ProfFlush,<PUBLIC, FAR, NODATA, ATOMIC>,<>

cBegin
	mov	ax,(PRO_ID SHL 8) OR PRO_FLUSH
	int	MPX
cEnd


;-----------------------------------------------------------------------
;
;    ProfFinish
;
;	Informs the profiler that the application is finished being
;	profiled.  CS:IP sampling will be stoped, buffers flushed,
;	and buffer space released to the system.
;
;    Arguments: None
;
;    Returns:	Nothing
;
;    Prototype: void far pascal ProfFinish(void)
;
;-----------------------------------------------------------------------

cProc	ProfFinish,<PUBLIC, FAR, NODATA, ATOMIC>,<>

cBegin
	mov	ax,(PRO_ID SHL 8) OR PRO_FINISH
	int	MPX
cEnd


sEnd	CODE
	end
