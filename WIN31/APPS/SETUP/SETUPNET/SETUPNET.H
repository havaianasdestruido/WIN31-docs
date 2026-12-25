#ifdef SN_ALL
#define SN_BASE
#define SN_ERRORS
#define SN_PROTOS
#define SN_DIALOG
#endif

#ifdef SN_BASE
#include "sndefs.h"
#endif

#ifdef SN_PROTOS
#include "snprotos.h"
#endif

#ifdef SN_ERRORS
#include "snerrnos.h"
#endif

#ifdef SN_DIALOG
#include "sndlg.h"
#endif
