;***************************************************************************
;*                                                                         *
;*	DSUSFTST.INC  : Include file for TSR testing. To be included also  *
;*			by callers of fnGetArenas			   *
;*                                                                         *
;***************************************************************************

;****
; Modified:
;
; 7-Jun-91  FJ	 Added this file, so DMREAL.ASM can include it
;****


ARENAINFO       STRUC		; Descriptor of one arena

pArenaSegAddr   dw      ?	; Segment address
wArenaFlags	dw	?  	; Flag indicators
szArenaName	db 	10 dup(?) ; Name of running process


ARENAINFO       ENDS

ARENAINFOSZ     EQU     14	; Length of one descriptor 

; high-byte flags
ARENA_BAD	EQU	1
ARENA_DANGER	EQU	2
ARENA_WIN_AWARE EQU	4
ARENA_MUST_INST EQU	8

; low-byte flags
ARENA_SYS	EQU	1	; Arena belongs to the DOS
ARENA_PROG	EQU	2	; Running process
ARENA_ENV	EQU	4	; Environment block of running process
ARENA_DATA	EQU	8	; Allocated data block

TABLE_ENTRY_LENGTH EQU	15	; Length of one name in the list
