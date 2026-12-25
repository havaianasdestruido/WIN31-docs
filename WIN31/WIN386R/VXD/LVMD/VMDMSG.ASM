PAGE 58,132
;============================================================================
; VMDMSG.ASM 
;
;============================================================================

.386

	INCLUDE VMM.INC


VxD_IDATA_SEG

BeginMsg
PUBLIC I33_Soft_Init_INI
I33_Soft_Init_INI   db	'MouseSoftInit', 0
;
;   Set to FALSE, if INT 33h function 0 init calls should not be converted to
;   function 33 soft init calls.  Function 33 init calls do not reprogram the
;   hardware, so mouse apps can start in a Window and will still have a working
;   mouse when they are made fullscreen.  Users should set this switch to
;   FALSE, if they have problems with starting a mouse app and then the mouse
;   doesn't function correctly, because it doesn't know what display mode the
;   app is running.  If they set this switch to FALSE, then they should avoid
;   starting mouse apps in a window, because the mouse driver will not be able
;   to detect the mouse hardware, so the mouse won't ever work in that VM.
;   The default for this switch is TRUE.
EndMsg

VxD_IDATA_ENDS

END
;=================================PVCS======================================
;
;$Header:   H:/systems/mouse90/mware/src/win-vmd/pvcs/vmdmsg.asv   2.13   26 Nov 1991 15:32:04   Wynn  $
;
;$Log:   H:/systems/mouse90/mware/src/win-vmd/pvcs/vmdmsg.asv  $
;  
;     Rev 2.13   26 Nov 1991 15:32:04   Wynn
;  No change.
;  
;     Rev 2.12   26 Nov 1991 14:51:44   Wynn
;  Windows 3.1
;  
;     Rev 2.11   15 May 1991 13:28:30   Wynn
;  final release
;  
;     Rev 1.0   07 Dec 1990 14:22:02   Wynn
;  Initial revision.


