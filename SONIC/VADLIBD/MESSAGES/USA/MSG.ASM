    page    , 132

;-----------------------------Module-Header---------------------------------;
;
;   MSG.ASM -- Copyright (c) 1991 Microsoft Corporation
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
        db  "Unable to play sound - the Ad Lib is in use by another application.", 0

EndMsg
VxD_DATA_ENDS

END
