s segment

		org 0

header		db  'SHCC'	; magic
		db  '3.10'	; version
		dd  20h 	; sizeof (header)
		dd  offset nodetable
		dd  38		; number of nodes
		dd  offset stringvalue
		dd  1		; number of bytes
		dw  37		; number of hash table entries
		dw  0		; first free

nodetable	equ this word

n = 0
rept 38
		dw  n,0,0,0
n = n+1
endm

stringvalue	db  0

s ends

end
