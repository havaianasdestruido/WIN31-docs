//----------------------------------------------------------------------------
// This is the header file to be included in "sort.c". It's adopted from
// GDI.
//----------------------------------------------------------------------------

// define a fake start entry so that we can use 0-based C array indexing
// and meanwhile use index 1 (ROOT) for our real first entry in the priority
// queue array.
//
#define START   (sizeof(PQ) - sizeof(ENTRY))

#define VERYLARGE   (1 << 14)	// a flag used to indicating if the array
				// is still in sorted order (for optimization).
#define ROOT        1
#define PQERROR     (-1)


// define the priority queue entry format.
typedef struct
{
	short key;		// used for priority comparison
	short tag;		// data
}   ENTRY;

// define the priority queue header format.
typedef struct
{
	short index;	    // 0-based index of the next empty entry
			    // relative to ((LPSTR)PQ + START) + PQ->start.
			    // NOTE: the entry at index=0 cannot be used
			    // to store data. It's fake!
	short maxentry;     // max # of entries allowed
	short size;	    // total # of bytes used, incl. PQ header.
	short lastkey;	    // the value of the largest key in PQ.
			    // If it's not VERYLARGE, it implies the
			    // queue entries are in the sorted order.
	short start;	    // offset of the entry that's before the 1st
			    // PQ entry, relative to ((LPSTR)PQ + START).
			    // If the queue is empty, then start=0, index=1
			    // NOTE: PQ entries are always contiguous.
}   PQ;
