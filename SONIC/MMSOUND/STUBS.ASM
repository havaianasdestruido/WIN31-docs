;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;
;
;   STUBS.ASM
;
;   Copyright (c) Microsoft Corporation 1990. All rights reserved.
;
;   Level 1 sound driver stubs for functions not supported.
;
;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;

	.286

	?PLM=1  ; pascal call convention
	?WIN=0  ; Windows prolog/epilog code

	.xlist
	include cmacros.inc
	.list

;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;
;
;   Local data segment
;
;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;

S_SERDVNA	equ	-1	;Device not available
S_SEROFM	equ	-2	;Out of memory
S_SERMACT	equ	-3	;Music active
S_SERQFUL	equ	-4	;Queue full
S_SERBDNT	equ	-5	;Invalid note
S_SERDLN	equ	-6	;Invalid note length
S_SERDCC	equ	-7	;Invalid note count
S_SERDTP	equ	-8	;Invalid tempo
S_SERDVL	equ	-9	;Invalid volume
S_SERDMD	equ	-10	;Invalid mode
S_SERDSH	equ	-11	;Invalid shape
S_SERDPT	equ	-12	;Invalid pitch
S_SERDFQ	equ	-13	;Invalid frequency
S_SERDDR	equ	-14	;Invalid duration
S_SERDSR	equ	-15	;Invalid source
S_SERDST	equ	-16	;Invalid state

;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;
;
;   Code segment
;
;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;

	sBegin CODE

	assumes cs, CODE
	assumes ds, DATA

iThresholdEvent	dw	0

;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;
;
;       Public exported functions
;
;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;

;@doc INTERNAL MMSOUND
;
;@func void | Enable | Enable function called by USER when the Windows
;OEM layer is activated.
;
;@rdesc None
cProc	Enable <FAR,PUBLIC>
cBegin <nogen>
	ret
cEnd <nogen>

;@doc INTERNAL MMSOUND
;
;@func void | Disable | Disable function called by USER when the Windows
;OEM layer is de-activated. 
;
;@rdesc None
cProc	Disable <FAR,PUBLIC>
cBegin <nogen>
	ret
cEnd <nogen>

cProc	OpenSound <FAR,PUBLIC>
cBegin <nogen>
	mov ax, S_SERDVNA
	ret
cEnd <nogen>

cProc	CloseSound <FAR,PUBLIC>
cBegin <nogen>
	ret
cEnd <nogen>

cProc	SetVoiceQueueSize <FAR,PUBLIC>
;	parmW	nVoice
;	parmW	nBytes
cBegin <nogen>
	mov ax, S_SERMACT
	ret 4
cEnd <nogen>

cProc	SetVoiceNote <FAR,PUBLIC>
;	parmW	nVoice
;	parmW	nValue
;	parmW	nLen
;	parmW	nCdots
cBegin <nogen>
	mov ax, S_SERQFUL
	ret 8
cEnd <nogen>

cProc	SetVoiceAccent <FAR,PUBLIC>
;	parmW	nVoice
;	parmW	nTempo
;	parmW	nVol
;	parmW	nMode
;	parmW	nPitch
cBegin <nogen>
	mov ax, S_SERQFUL
	ret 10
cEnd <nogen>

cProc	SetVoiceEnvelope <FAR,PUBLIC>
;	parmW	nVoice
;	parmW	nShape
;	parmW	nRepeat
cBegin <nogen>
	mov ax, S_SERQFUL
	ret 6
cEnd <nogen>

cProc	SetSoundNoise <FAR,PUBLIC>
;	parmW	nSource
;	parmW	nDuration
cBegin <nogen>
	mov ax, S_SERDSR
	ret 4
cEnd <nogen>

cProc	SetVoiceSound <FAR,PUBLIC>
;	parmW	nVoice
;	parmD	nFrequency
;	parmW	nDuration
cBegin <nogen>
	mov ax, S_SERQFUL
	ret 8
cEnd <nogen>

cProc	StartSound <FAR,PUBLIC>
cBegin <nogen>
	xor ax, ax
	ret
cEnd <nogen>

cProc	StopSound <FAR,PUBLIC>
cBegin <nogen>
	xor ax, ax
	ret
cEnd <nogen>

cProc	WaitSoundState <FAR,PUBLIC>
;	parmW	nState
cBegin <nogen>
	mov ax, S_SERDST
	ret 2
cEnd <nogen>

cProc	SyncAllVoices <FAR,PUBLIC>
cBegin <nogen>
	mov ax, S_SERQFUL
	ret
cEnd <nogen>

cProc	CountVoiceNotes <FAR,PUBLIC>
;	parmW	nVoice
cBegin <nogen>
	xor ax, ax
	ret 2
cEnd <nogen>

cProc	GetThresholdEvent <FAR,PUBLIC>
cBegin <nogen>
	mov dx, cs
	mov ax, CodeOFFSET iThresholdEvent
	ret
cEnd <nogen>

cProc	GetThresholdStatus <FAR,PUBLIC>
cBegin <nogen>
	xor ax, ax
	ret
cEnd <nogen>

cProc	SetVoiceThreshold <FAR,PUBLIC>
;	parmW	nVoice
;	parmW	nNotes
cBegin <nogen>
	mov ax, 1
	ret 4
cEnd <nogen>

cProc	MyOpenSound <FAR,PUBLIC>
cBegin <nogen>
	mov ax, S_SERDVNA	;play device in use
	ret
cEnd <nogen>

	sEnd CODE

	end
