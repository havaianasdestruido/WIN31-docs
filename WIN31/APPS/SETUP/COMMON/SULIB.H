/*
 * SULIB.H - Windows/DOS Setup common code
 *
 *  3/23/89  Toddla  combined common.h and prototypes into this file
 *               
 */

typedef unsigned char far *FPUCH;
#define FAR_HEAP
/* DBCS */
#ifndef DBCS
   #define AnsiPrev(h,p)     ((p)-1)      // AnsiPrev for SBCS
   #define AnsiNext(p)       ((p)+1)      // AnsiNext for SBCS
   #define IsDBCSLeadByte(p) FALSE        // IsDBCSLeadByte for SBCS
#else
   #ifdef DOSONLY
      #include <dbcs.h>
   #else
      #ifndef WM_USER  // Is Windows.H included ?
         extern int   far pascal IsDBCSLeadByte(unsigned char);
         extern FPUCH far pascal AnsiNext(FPUCH);
         extern FPUCH far pascal AnsiPrev(FPUCH, FPUCH);
      #endif
   #endif
#endif  //DBCS

//
// The common libraries will use dosdefs.h (for both sulib and sulibd)
// The DOS half will use dosdefs.h
// The WIN half will use windefs.h (windows.h is included in all Win Sources)
//
#ifndef WM_USER
#include "dosdefs.h"
#else
#include "windefs.h"
#endif

#include "sudefs.h"
#include "sutypes.h"
#include "suproto.h"
#include "glist.h"

#define INF_VERSION  "3.1.040"

#ifdef DBCS
#define OFFSET(fp) ((PSTR)(LOWORD((DWORD)fp)))
#else
#define OFFSET(x)  (x)
#endif

// Common External Variables

extern char szSetupInf[MAXPATHLEN];

#ifdef DEBUG
extern  BOOL    fDebug;
extern  BOOL    fDontCopy;
extern  BOOL    fOnlyMungeBootFiles;
extern  BOOL    __f;
        extern FAR _Assert(char*, int);
        #define AssertF(exp) ( (exp) ? 0 : _Assert(__FILE__,__LINE__) )
        #define AssertE(exp) ((__f=(exp)),AssertF(__f),__f)
#else
        #define AssertF(exp) 0
        #define AssertE(exp) (exp)
#endif

