#define NOMINIDRIVER FALSE
#define NOPQ

#ifdef DEBUG
#define DBMSG(a)     _DBMSG(a)
#define DBMSG_P(a,b) _DBMSG_P(a,b)
#else
#define DBMSG(a)
#define DBMSG_P(a,b)
#endif


// To comment out DIB option checkbox, also change "unidrv.rc".
//#define DIB_BRUTE
#define UNIHELP

//#include "printer.h"
#define PRINTDRIVER
#include "print.h"
#include "gdidefs.inc"
#include "..\inc\minidriv.h"
#include "resource.h"
#include "device.h"
#include "..\inc\pfm.h"
#include "..\inc\unidrv.h"
#include "fonts.h"
#include "resid.h"
#include "libdecl.h"
#include "global.h"
