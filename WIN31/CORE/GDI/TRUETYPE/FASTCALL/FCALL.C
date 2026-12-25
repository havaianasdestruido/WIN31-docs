/* fcall.c - C program to test the register allocation scheme
**           used by the _fastcall convention.  Currently 
**           TrueType depends on the register allocation 
**           algorithm for performance reasons.
**
** Written by Ken Sykes, 11/19/91
**
*/

#pragma optimize("",off)

main()
{
}

int _fastcall fi(int a)
{
   return a;
}

int _fastcall fii(int a, int b)
{
   return a * 2 + b * 4;
}

long  _fastcall fl(long l)
{
   return l;
}

int _fastcall fiii(int a, int b, int c)
{
   return a * 2 + b * 4 + c * 8;
}

long  _fastcall fil(int a, long l)
{
   return l + a;
}

long  _fastcall fli(long l, int a)
{
   return l + a;
}

long	_fastcall ff(char far *a)
{
	return (long) *a;
}

long	_fastcall ffss(short far *a, short b, short c)
{
	return *a + b + c;
}

long	_fastcall fsfs(short a, long far *b, short c)
{
	return *b - (long) a + c;
}

long	_fastcall ffs(short a, short b, long far *c)
{
	return a - b + *c;
}
