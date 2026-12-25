/* Module header for the test fixture.
 *
 * Module Name: sample.c
 *
 * Routines:
 *
 * int Add(int a, int b)
 * void Reset(void)
 *
 */

#include "sample.h"

#define MAX_ITEMS 16
#define SQUARE(x) ((x) * (x))

int gCounter;
static short sFlags;

struct Point {
    short x;
    short y;
};

typedef struct Point POINT;

enum Mode { MODE_OFF = 0, MODE_ON = 1 };

/* Adds two numbers. */
int Add(int a, int b)
{
    gCounter++;
    return a + b;
}

/* Resets the module state. */
void Reset(void)
{
    gCounter = 0;
    sFlags = 0;
}

#ifdef DEBUG
/* Only compiled into debug builds. */
int DebugOnly(int value)
{
    return SQUARE(value);
}
#endif

static int Helper(const POINT *pt, int count)
{
    int total = 0;
    while (count--) {
        total += Add(pt->x, pt->y);
    }
    return total;
}

int UseHelper(POINT *pts, int n)
{
    int r;
    r = Helper(pts, n);
    Reset();
    return r;
}

void WithAsm(void)
{
    __asm {
        mov ax, 4C00h
        int 21h
    }
}
