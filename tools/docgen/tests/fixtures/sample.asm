; Fixture for the assembly parser tests.  It mixes the Windows cProc style
; with a plain MASM PROC and a local jump label that must not become a page.
	title   SAMPLE - assembly parser fixture

include kernel.inc

externW  <pAtomTable>
externFP <LocalAlloc,LocalFree>

sBegin CODE

;
; Initialises the fixture table for the calling task.
;
cProc	SampleInit,<PUBLIC,FAR>,<ds,si,di>
	parmW	wSize
	localW	wCount
cBegin
	mov	ax,ds:[pAtomTable]
	or	ax,ax
	jnz	short init_done
	cCall	LocalAlloc,<ax,wSize>
init_done:
	mov	[ wCount ],1
	mov	cx,ax
cEnd

SampleLookup PROC FAR
	push	bp
	mov	bp,sp
	call	SampleInit
	pop	bp
	ret
SampleLookup ENDP

PUBLIC SampleEntry
SampleEntry:
	call	SampleLookup
	jmp	short SampleExit
SampleExit:
	ret

sEnd
	end
