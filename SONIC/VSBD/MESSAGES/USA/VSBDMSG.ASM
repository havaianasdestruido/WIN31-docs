    page    , 132

;-----------------------------Module-Header---------------------------------;
;
;   VSBDMSG.ASM -- Copyright (c) 1991 Microsoft Corporation
;
;   DESCRIPTION:
;       This VxD handles contention for a Sound Blaster card between VMs.
;       Note this is NOT a full virtualizing driver.
;
;
;   HISTORY:
;       10/ 9/91    cjp     Created it.
;
;   NOTES:
;       This VxD requires VADLIBD.386 to handle virtualization of the
;       AdLib compatible FM Synth chip on the Sound Blaster.
;
;---------------------------------------------------------------------------;

        .386

        .xlist
        include vmm.inc
        .list

VxD_DATA_SEG
BeginMsg

; This message is displayed when contention is noticed in a VM.

        public gszNoAccessMessage
gszNoAccessMessage  label   byte
        db  "Unable to play sound - the Sound Blaster is in use by another application.", 0

EndMsg
VxD_DATA_ENDS

END
