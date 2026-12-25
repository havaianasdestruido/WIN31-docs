	title LAYER.ASM - Parameter validation layer

.xlist

include layer.inc

LAYER_INCLUDE=1 	; to suppress including most of the crap in user.inc
include user.inc

include msglayer.inc

.list

MESSAGE_START	TEXT

include messages.api

MESSAGE_END

END
