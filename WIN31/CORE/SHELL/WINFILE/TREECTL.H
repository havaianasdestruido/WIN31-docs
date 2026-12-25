
#define SHOVEIT(x)	    (MAKELONG((x),0))

/* Tree Node Flags. */
#define TF_LASTLEVELENTRY   0x01
#define TF_HASCHILDREN	    0x02
#define TF_EXPANDED	    0x04
#define TF_DISABLED	    0x08
#define TF_LFN		    0x10

typedef struct tagNODE
  {
    struct tagNODE  *pParent;
    BYTE	    wFlags;
    BYTE	    nLevels;
    int		    iNetType;
    char	    szName[1];	// variable length field
  } NODE;
typedef NODE *PNODE;
