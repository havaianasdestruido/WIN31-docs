/*
	File:		FontMath.h

	Contains:	xxx put contents here xxx

	Written by:	xxx put writers here xxx

	Copyright:	c 1990 by Apple Computer, Inc., all rights reserved.

	Change History (most recent first):

		<1+>	  9/8/90	MR		Add some new (possibly 68020) math routines
		 <1>	 4/11/90	dba		first checked in

	To Do:
*/

#define HIBITSET                0x80000000
#define POSINFINITY             0x7FFFFFFF
#define NEGINFINITY             0x80000000
#define HIWORDMASK              0xffff0000
#define LOWORDMASK              0x0000ffff
#define FIXONEHALF              0x00008000
#define ONESHORTFRAC		(1 << 14)

#define FIXROUND( x )           (int16)((((Fixed) x) + FIXONEHALF) >> 16)
#define ROUNDFIXED( x )		(((x) + FIXONEHALF) & HIWORDMASK)
#define DOT6TOFIX(n)            ((Fixed) (n) << 10)
#define HIWORD(n)               ((uint16)((uint32)(n) >> 16))
#define LOWORD(n)               ((uint16)(n))
#define LOWSIXBITS              63

#if 0
#define USHORTMUL(a, b)		((uint32)((uint16)(a)*(uint16)(b)))
#define SHORTMUL(a, b)		((int32)((int16)(a)*(int16)(b)))

Fixed FixMulDiv(Fixed a, Fixed b, Fixed c);		/* (a*b)/c */
long ShortFracMul(long a, ShortFrac b);
ShortFrac ShortFracDot(ShortFrac a, ShortFrac b);
F26Dot6 Mul26Dot6(F26Dot6 a, F26Dot6 b);
F26Dot6 Div26Dot6(F26Dot6 a, F26Dot6 b);
F26Dot6 MulDiv26Dot6(F26Dot6 a, F26Dot6 b, F26Dot6 c);
#endif

F26Dot6         TMP_CONV NEAR Mul26Dot6 (F26Dot6 a, F26Dot6 b);
F26Dot6         TMP_CONV NEAR Div26Dot6 (F26Dot6 num, F26Dot6 den);

#define ShortMulDiv(a,b,c)     FixMulDiv((Fixed) a, (Fixed) b, (Fixed) c)
#define LongMulDiv(a,b,c)      FixMulDiv((Fixed) a, (Fixed) b, (Fixed) c)
