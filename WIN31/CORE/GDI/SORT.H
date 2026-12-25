/* Interface to global memory manager */

#define START   (sizeof(PQ) - sizeof(ENTRY))

#define VERYLARGE   (1 << 14)
#define ROOT        1
#define PQERROR     (-1)


typedef struct
{
        short key;
        short tag;
}   ENTRY;

typedef struct
{
        short index;
        short maxentry;
        short size;
        short lastkey;
        short start;
}   PQ;

short   NEAR PASCAL GetMin(HANDLE, short);
void    NEAR PASCAL swap(long far *, long far *);
