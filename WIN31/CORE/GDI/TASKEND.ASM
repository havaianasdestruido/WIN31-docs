        Title   GDI End Task
        %out    TaskEnd
	page	,132
;----------------------------Module-Header------------------------------;
; Module Name: taskend.asm
;
; GDI Task Termination Cleanup
; 
; Created:  Fri 10-May-1991 08:44:24
; Author:   Viroon  Touranachun [viroont]
;
; Copyright (c) 1985, 1986, 1987, 1991  Microsoft Corporation
;
; A general description of how the module is used goes here.
;
; Additional information such as restrictions, limitations, or special
; algorithms used if they are externally visible or effect proper use
; of the module.
;-----------------------------------------------------------------------;

        .xlist
        include cmacros.inc
        include gdimacro.inc
        include gditype.inc
        include gdiobj.inc
        include gdimem.inc
        .list

        externFP    FatalExit
        externFP    OutputDebugString
        extrn	    __ahincr:ABS

ifdef DEBUG
        externD     lpfnwsprintf
endif

; Data structure that describes an allocation arena.  Both the local
; and global allocators use this structure at the beginning of their
; information structures.
;
HeapInfo    STRUC
hi_check    DW	?	; arena check word (non-zero enables heap checking)
hi_freeze   DW	?	; arena frozen word (non-zero prevents compaction)
hi_count    DW	?	; #entries in arena
hi_first    DW	?	; first arena entry (sentinel, always busy)
	    DW	?
hi_last	    DW	?	; last arena entry (sentinel, always busy)
	    DW  ?
hi_ncompact DB	?	; #compactions done so far (max of 3)
hi_dislevel DB	?	; current discard level
hi_distotal DD	?	; total amount discarded so far
hi_htable   DW	?	; head of handle table list
hi_hfree    DW	?	; head of free handle table list
hi_hdelta   DW	?	; #handles to allocate each time
hi_hexpand  DW	?	; address of near procedure to expand handles for
			; this arena
hi_pstats   DW	?	; address of statistics table or zero
HeapInfo    ENDS

phi_first	equ	dword ptr hi_first
phi_last	equ	dword ptr hi_last

; Handle table entry.

HandleEntry STRUC
he_address	DW	?	; actual address of object
he_flags	DB	?	; flags and priority level
he_seg_no	DB	?	; 0-based segment number for discardable code
HandleEntry ENDS
he_EMSPID_no	equ	byte ptr he_seg_no

FreeHandleEntry STRUC
he_link		DW	?
he_free		DW	?
FreeHandleEntry ENDS

LocalHandleEntry STRUC
lhe_address	DW	?	; actual address of object
lhe_flags	DB	?	; flags and priority level
lhe_count	DB	?	; lock count
LocalHandleEntry ENDS

LocalFreeHandleEntry STRUC
lhe_link	DW	?
lhe_free	DW	?
LocalFreeHandleEntry ENDS

he_owner	EQU he_address	; Discarded objects contain owner field
				; here so we know when to free handle
				; table entries of discarded objects.

HE_DISCARDABLE	EQU 00Fh	; Discard level of this object
HE_DISCARDED	EQU 040h	; Marks objects that have been discarded.

HE_FREEHANDLE	EQU 0FFFFh	; Use -1 to mark free handle table entries


LHE_DISCARDABLE	EQU 00Fh	; Discard level of this object
LHE_DISCARDED	EQU 040h	; Marks objects that have been discarded.
LHE_USERFLAGS	EQU 01Fh	; Mask for user setable flags

LHE_FREEHANDLE	EQU 0FFFFh	; Use -1 to mark free handle table entries


HE_ALIGN	= 4-1
HE_MASK		= NOT HE_ALIGN

; Handles are allocated in blocks of N, where N is the hi_hdelta field
; in the local heap information structure.  The last word of each block
; of handles is used to thread the blocks together, allowing all handles
; to be enumerated.  The first word of every block is the number of
; handle table entries in the block.  Not only does it save us code
; in henum, but it also has the convenient property of placing all
; handle entries on 2 byte boundaries (i.e. 2, 6, 10, 14), since the
; LA_MOVEABLE bit is 02h.  Thus the address of the he_address field of
; a handle table entry is also the address of the handle table entry
; itself.

HandleTable STRUC
ht_count    DW	?		; # handletable entries in this block
ht_entry    DB SIZE HandleEntry DUP (?)
HandleTable ENDS

LocalHandleTable STRUC
lht_count    DW	 ?		; # handletable entries in this block
lht_entry    DB  SIZE LocalHandleEntry DUP (?)
LocalHandleTable ENDS

; Local arena objects are kept in a doubly linked list.

LocalArena  STRUC
la_prev		DW  ?	; previous arena entry (first entry points to self)
la_next		DW  ?	; next arena entry	(last entry points to self)
la_handle	DW  ?	; back link to handle table entry
LocalArena  ENDS
la_fixedsize	= la_handle    ; Fixed arena headers stop here

LA_MINBLOCKSIZE = la_fixedsize*4  ;*** This must be larger than LocalArenaFree

; free blocks have these extra items.
la_size 	= la_handle	; size of block (includes header data)
LocalArenaFree	STRUC
		DB  SIZE LocalArena DUP (?)
la_free_prev	DW  ?	; previous free entry
la_free_next	DW  ?	; next free entry
LocalArenaFree	ENDS
la_freefixedsize = SIZE LocalArenaFree ; Free block header stops here

; Local arena objects are aligned on 4 byte boundaries, leaving the
; low order two bits always zero.

LA_ALIGN	= 4-1
LA_MASK		= NOT LA_ALIGN
LA_FREE		= 00h
LA_BUSY		= 01h		; Saved in la_prev field of header
errnz	<LA_ALIGN - LA_MOVEABLE - LA_BUSY>


; Flags passed to LocalAlloc (zero is the default case)

LA_MOVEABLE	EQU 02h		; Saved in la_prev field of header
LA_NOCOMPACT	EQU 10h
LA_ZEROINIT	EQU 40h
LA_MODIFY	EQU 80h


; Data structure that describes the local arena.  Allocated as the first
; object in each local heap.  _pLocalHeap is a reserved location each
; automatic data segment that contains the pointer to this structure.

LocalInfo   STRUC
	    DB	SIZE HeapInfo DUP (?)
li_notify   DD	?	; Far proc to call whenever a local block is moved
li_lock	    DW	?	; arena lock word
li_extra    DW	?	; minimum amount to grow DS by
li_minsize  DW	?	; minimum size of heap
li_sig	    DW	?	; signature for local heap
LocalInfo   ENDS

; Notify procedure message codes

LN_OUTOFMEM = 0		; Out of memory - arg1 = #bytes needed
LN_MOVE	    = 1		; Object moved - arg1 = handle arg2 = old location
LN_DISCARD  = 2		; Object discard? - arg1 = handle, arg2 = discard flags
			; Returns new discard flags in AX

LocalStats  STRUC
ls_ljoin    DW	?	; #calls to ljoin
ls_falloc   DW	?	; #calls to lalloc with forward search
ls_fexamine DW	?	;   #arena entries examined by ls_falloc calls
ls_fcompact DW	?	;   #calls to lcompact by ls_falloc calls
ls_ffound   DW	?	;   #ls_falloc calls that found a block
ls_ffoundne DW	?	;   #ls_falloc calls that failed to find a block
ls_malloc   DW	?	; #calls to lalloc with backward search
ls_mexamine DW	?	;   #arena entries examined by ls_malloc calls
ls_mcompact DW	?	;   #calls to lcompact by ls_malloc calls
ls_mfound   DW	?	;   #ls_malloc calls that found a block
ls_mfoundne DW	?	;   #ls_malloc calls that failed to find a block
ls_fail	    DW	?	; #times lalloc failed because unable to grow DS
ls_lcompact DW	?	; #calls to lcompact
ls_cloop    DW	?	; #repeated compacts after discarding
ls_cexamine DW	?	; #entries examined in compaction loop
ls_cfree    DW	?	; #free entries examined in compaction loop
ls_cmove    DW	?	; #moveable entries moved by compaction
LocalStats  ENDS



sBegin	CODE
assumes	CS,CODE

ifdef   DEBUG
ErrorMessage1   db      'GDI: %s not deleted: %04X',0
ObjStr          db      'Pen', 0, 0, 0, 0, 0
                db      'Brush', 0, 0, 0
                db      'Font', 0, 0, 0, 0
                db      'Palette', 0
                db      'Bitmap', 0, 0
                db      'Region', 0, 0
                db      'DC', 0, 0, 0, 0, 0, 0
                db      'DC', 0, 0, 0, 0, 0, 0
                db      'DC', 0, 0, 0, 0, 0, 0
                db      'Metafile', 0
endif;  DEBUG

;-----------------------------------------------------------------------;
; GDITaskTernimation							;
; 									;
; 									;
; Arguments:								;
; 									;
; Returns:								;
; 									;
; Error Returns:							;
; 									;
; Registers Preserved:							;
; 									;
; Registers Destroyed:							;
; 									;
; Calls:								;
; 									;
; History:								;
; 									;
;  Fri 10-May-1991 08:45:57  -by-  Viroon  Touranachun [viroont]        ;
; Adapted from CheckLocalHeap() in kernel				;
;-----------------------------------------------------------------------;

cProc	GDITaskTermination,<PUBLIC,FAR,EXPORTED>,<di,si>

        parmW   hTask

ifdef   DEBUG
        localV  Msg,%(80)
cBegin
	xor	di,di
	mov	bx,[di+6]               ; get offset to heap information
	or	bx,bx
	jz      GTT_ret

; Start walking the local from the first handle in the list

have_a_heap:
	mov	cx,[bx].hi_count
	mov	si,[bx].hi_first
        mov     ax,hTask

next_handles:
	test	[si].la_prev,LA_BUSY
	jz	no_handle
	test	[si].la_prev,LA_MOVEABLE
	jz	no_handle
	mov	di,[si].la_handle
	cmp	[di].lhe_free,LHE_FREEHANDLE
	jz	no_handle

; OK! we found another non-free handle, let's go to the memory block and
; see if it's a GDI logical object of the terminated task

handle_not_free:
        mov     dx,di                               ; save the object handle
        mov     di,[di].lhe_address                 ; address to the memory blk
        mov     bx,[di].ilObjType                   ; check type

; Note: this code skips Stock and ObjPrivate marked objects
; since they will be > MAX_OBJ.  This is correct behavior.

	cmp	bx,MIN_OBJ
	jb	no_handle
        cmp     bx,MAX_OBJ
        ja      no_handle
        cmp     ax,[di].ilObjTask                   ; owned by terminated task?
        je      GTT_lets_rip                        ; yes-then-rip

no_handle:
	mov	si,[si].la_next
	loop    next_handles

GTT_ret:
cEnd

GTT_lets_rip:
        push    ax
        push    cx

; use wsprintf to make the error message (remember, push args right to left!)

        push    dx                      ; the handle

	sub	bx,MIN_OBJ		; the object type string
        add     bx,bx
        add     bx,bx
        add     bx,bx                   
        add     bx,codeOFFSET ObjStr
        push    cs
        push    bx

        mov     bx,codeOFFSET ErrorMessage1     ; the format string
        push    cs
        push    bx

        lea     bx,Msg                  ; the result string
        push    ss
        push    bx

        call    lpfnwsprintf            ; build the string
        add     sp,14                   ; remove parms from stack

; output the string
        lea     bx,Msg                  ; DebugErr(DBF_WARNING, "not deleted")
        farPtr  msgptr,ss,bx
        cCall   DebugOutput,<DBF_WARNING, msgptr>

        pop     cx
        pop     ax

        jmp     no_handle

else

cBegin
cEnd

endif;  DEBUG


;-----------------------------------------------------------------------;
; SetObjectOwner							;
; 									;
; 									;
; Arguments:								;
; 									;
; Returns:								;
; 									;
; Error Returns:							;
; 									;
; Registers Preserved:							;
; 									;
; Registers Destroyed:							;
; 									;
; Calls:								;
; 									;
; History:								;
; 									;
;  Fri 10-May-1991 14:27:50  -by-  Viroon  Touranachun [viroont]        ;
; Wrote it.                              				;
;-----------------------------------------------------------------------;

cProc	SetObjectOwner,<PUBLIC,FAR,EXPORTED>
        parmW   hObj
        parmW   hTask
cBegin

ifdef   DEBUG

        ValidDebug?  hObj,OBJ_PEN, OBJ_METAFILE
        mov     bx,hObj
        LMHtoP  bx
        mov     ax,hTask            ; New Owner
        xchg    [bx].ilObjTask,ax
SOO_exit:

endif;  DEBUG

cEnd

sEnd	CODE

end
