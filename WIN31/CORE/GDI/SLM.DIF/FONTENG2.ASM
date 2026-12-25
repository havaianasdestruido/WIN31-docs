2794a2795,2805
> 
> 	mov	dx, hFontContext.lo
> 	mov	bx, hFontContext.hi
> 	mov	ax, dx
> 	or	ax, bx
> 	jz	@f
> 	cCall	FdCloseFontContext, <bx, dx>
> 	mov	hFontContext.lo, 0	;reset font context
> 	mov	hFontContext.hi, 0
> 	mov	wOrientation, -2	;reset FC cache
> @@:
3439c3450,3451
< 	push	es:[di].erFace.lo
---
> 	lea	bx, [di].erFace.lo
> 	push	word ptr es:[bx]
