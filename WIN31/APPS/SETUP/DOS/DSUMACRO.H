/****************************************************************************

 DSUMACRO.H - contains macros used by DOS portion of setup for WIN 3.1
 
 Paul Kennedy
 Copyright (C) Microsoft, 1990
 October 1990

 Modification History:

 10/19/90 PK -- Massive code cleanup
 
****************************************************************************/

//
// MACROS FOR USE WITH COLOR DEFINITIONS
//

/* This macro is used to create the color attribute bytes (ca) The color 
** attribute byte is broken down into two nibbles which control the way
** a character is displayed and the backgroung upon which it is displayed.
**
** The low order nibble defines the Forground color (the color the printed
** character will appear) while the high order nibble defines the color of
** the background upon which the character will appear.
**
** Thus, it is obvious how the CaMake macro creates an attribute byte.
**
*/

#define CAMAKE(coFore, coBack)   (((coBack) << 4) | (coFore) )

/* Set high bit of 4 bit attribute nibble to create intense colors  */

#define COBRIGHT(co) ((co) | 8)

/* Four simple macros, they use FillArc call to clear the entire screen or
   to just clear the std footer area of the screen. */


#define CLEARALL(color)       FillArc(0,0,80,25,' ',(color))
#define CLEARSCREEN(color)    FillArc(0,3,80,24,' ',(color))
#define CLRSTDFOOTER(color)   FillArc(0,24,STATUSX,25,' ',(color))
#define CLRSTDSTATUS(color)   FillArc(STATUSX+1,24,80,25,' ',(color))
#define CLRALLFOOTER(color)   FillArc(0,24,80,25,' ',(color))
#define CLEARGASGAUGE(color)  FillArc(0,  GG_WIN_TOP, \
                                      80, GG_WIN_TOP+GG_WIN_HEIGHT, \
                                      ' ',(color))
#define CLEARLINE(line,color) FillArc(0,line,80,line+1,' ',(color))

/* Here are some save and restore screen macros. Again the function 
   declarations are needed also. See screen.asm to find functions called
   in these macros. */

#define  SAVESCREEN(buffer)      SaveArc(0,0,80,25,(buffer))
#define  RESTORESCREEN(buffer)   RestoreArc(0,0,80,25,(buffer))


