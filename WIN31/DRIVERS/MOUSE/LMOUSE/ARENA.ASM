PAGE 58,132
;============================================================================
; ARENA.ASM 
;
;============================================================================
;	     C	A  V  E  A  T	  P  R	O  G  R  A  M  M  E  R		   ;
;									   ;
;
; arena item
;
arena	STRUC
arena_signature     DB	?		; 4D for valid item, 5A for last item
arena_owner	    DW	?		; owner of arena item
arena_size	    DW	?		; size in paragraphs of item
arena	ENDS

;
; CAUTION: The routines in ALLOC.ASM rely on the fact that arena_signature
; and arena_owner_system are all equal to zero and are contained in DI.  Change
; them and change ALLOC.ASM.

arena_owner_system  EQU 0		; free block indication

arena_signature_normal	EQU 4Dh 	; valid signature, not end of arena
arena_signature_end	EQU 5Ah 	; valid signature, last block in arena
;									   ;
;=================================PVCS======================================
;
;$Header:   H:/systems/mouse90/mware/src/win-vmd/pvcs/arena.asv   2.13   26 Nov 1991 15:32:06   Wynn  $
;
;$Log:   H:/systems/mouse90/mware/src/win-vmd/pvcs/arena.asv  $
;  
;     Rev 2.13   26 Nov 1991 15:32:06   Wynn
;  No change.
;  
;     Rev 2.12   26 Nov 1991 14:51:50   Wynn
;  Windows 3.1
;  
;     Rev 2.11   15 May 1991 13:30:08   Wynn
;  final release
;  
;     Rev 1.0   07 Dec 1990 14:21:56   Wynn
;  Initial revision.


