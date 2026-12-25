typedef long    Fixed;
typedef long    Fract;
typedef short   ShortFract;


#ifdef  M_I386
  #define       NEAR
  #define       TMP_CONV      pascal

  #define       MulDiv26Dot6(a,b,c) FixMulDiv(a,b,c)
#else
  #define       NEAR          near
  #define       TMP_CONV      _fastcall

  #define       MulDiv26Dot6(a,b,c) MulDivShorts(a,b,c)
#endif

short           TMP_CONV NEAR MulDivShorts (short x, short y, short z);

Fixed           pascal        FixMul (Fixed x, Fixed y);
Fixed           pascal        FixDiv (Fixed x, Fixed y);
Fixed           pascal        FixMulDiv (Fixed x, Fixed y, Fixed z);
#define                       FixRatio(a,b) FixDiv ((Fixed) (a), (Fixed) (b));

Fract           pascal        FracMul (Fract x, Fract y);
Fract           pascal        FracDiv (Fract x, Fract y);
Fract           pascal        FracSqrt (Fract x);

ShortFract      TMP_CONV NEAR ShortFracMul (ShortFract x, ShortFract y);
ShortFract      TMP_CONV NEAR ShortFracDiv (ShortFract x, ShortFract y);
#define                       ShortFracMulDiv(a,b,c) MulDivShorts(a,b,c)
