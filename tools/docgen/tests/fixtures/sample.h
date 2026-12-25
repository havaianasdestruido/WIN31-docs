/* sample.h - fixture header. */
#ifndef SAMPLE_H
#define SAMPLE_H

struct Point { int x; int y; };

enum Colour { RED, GREEN, BLUE };

int AddInts(int a, int b);
void RegisterAndCall(int (*cb)(int));

#endif
