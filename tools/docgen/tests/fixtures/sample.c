/* sample.c - fixture module header comment. */

#include "sample.h"

extern int g_counter;

/* Add two integers and return the sum. */
int AddInts(int a, int b)
{
    g_counter++;
    return a + b;
}

/* Helper used only inside this file. */
static int HelperDouble(int x)
{
    return x * 2;
}

/* K&R style definition: multiply two numbers. */
int MultiplyKR(a, b)
int a;
int b;
{
    return a * b;
}

/* Register a callback and invoke it once. */
void RegisterAndCall(int (*cb)(int))
{
    g_counter = HelperDouble(21);
    cb(g_counter);
}

int ExternalOnly(int value);
