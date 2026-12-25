/* Fixture file for the C parser tests.
 * It reproduces the constructs the Windows 3.1 tree uses: K&R definitions,
 * FAR/PASCAL decoration, function pointers and function-like macros.
 */

#include "local.h"

#define WINAPI _far _pascal
#define MAX(a, b) (((a) > (b)) ? (a) : (b))
#define CODESEG _based(_segname("_CODE"))

typedef unsigned int UINT;
typedef void (FAR PASCAL *PFNPROC)(WORD);

struct ITEM
{
    UINT  wKind;
    char  szName[16];
};

static UINT gCount = 0;
UINT gPublicCount;

static PFNPROC gpCallback;

/* Returns the larger of the two arguments. */
UINT WINAPI NumberMax(UINT a, UINT b)
{
    if (a > b)
        return a;
    return b;
}

/*
 * Registers a callback.  The pointer is stored in a global so the
 * dispatcher can reach it later.
 */
void WINAPI RegisterCallback(PFNPROC pfn)
{
    if (pfn == 0)
        return;
    gpCallback = pfn;
    gCount++;
}

/* K&R style definition with the parameters declared below the header. */
static int ScaleForDisplay(value, factor)
int value;
int factor;
{
    return value * factor;
}

int WalkItems(struct ITEM FAR *items, int count)
{
    int i;
    int total = 0;
    for (i = 0; i < count; i++)
        total += (int)items[i].wKind;
    return total;
}
