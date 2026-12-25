/*----------------------------------------------------------------------*/
/* MS-Windows Driver     Copyright (c) 1989,1991 Texas Instruments, Inc */
/*----------------------------------------------------------------------*/
/* File: ENABLE.C - Enable/Disable board routines                       */
/*                                                                      */
/* 09/26/88   Original Version Written                    J.G.Littleton */
/* 05/10/89   TIGA 1.1 Mods, get/set_vector               JGL           */
/* 03/08/90   Target flag for 10/20/BLWRITE support       JGL           */
/* 12/10/90   Check for posbuf == 0                       JGL           */
/* 03/07/91   Removed tmp code from BufAlloc              WSE           */
/* 03/13/91   Structure returned by enable changed        JGL           */
/* 03/20/91   Improved check for BLWRITE support          WSE           */
/* 03/27/91   Reduced font array size to 8                JGL           */
/* 09/13/91   Added line style data table                 JO/JGL        */
/* 09/20/91   Modified line styles to match to-memory     WSE           */
/* 11/27/91   Font caching changes                        JGL           */
/* 01/17/92   gptrLogpal returned/ENABLE_INFO size check  JGL           */
/*----------------------------------------------------------------------*/

#include <gspreg.h>
#include <gsptypes.h>
#include <gspglobs.h>

#define VEBLNK10  0xC0000050      /*    vertical end blank      */
#define VSBLNK10  0xC0000060      /*    vertical start blank    */
#define VTOTAL10  0xC0000070      /*    vertical total          */
#define VCOUNT10  0xC00001D0      /*    vertical count          */

#define VEBLNK20  0xC0000020      /*    vertical end blank      */
#define VSBLNK20  0xC0000040      /*    vertical start blank    */
#define VTOTAL20  0xC0000060      /*    vertical total          */
#define VCOUNT20  0xC00001C0      /*    vertical count          */

#define BLWRITE   0x0001          /*    blwrite supported mask  */

/* Hardware present flags */
#define  HP10   1
#define  HP20   2
#define  HPLBC  4
#define  HPVRAM 8

/* Enable flags passed back to host */
#define  EF_OK          1
#define  EF_SHAREDDRAM  2

short tmppolybuf[0x3000];

extern char *get_vector();
extern void (*fillsrv10[])();
extern void (*fillsrv20[])();

void (*lmpfill)();
void (*lcpfill)();
unsigned long  reset_wend;
unsigned long  winoffset;
unsigned short clipflag;
unsigned short winpsize;
unsigned long  winpitch;
unsigned short winxlate;
unsigned short target;           /* Type of target system              */
unsigned long  DIBOutCnt;

/*---------------------------------------------------------------------*/
/* Global pointers to I/O registers which differ between the 34010 and */
/* 34020. These are filled in at enable time and the pointers are used */
/* exclusively where needed by the engine functions.                   */
/*---------------------------------------------------------------------*/
unsigned short *pvcount;          /* Pointer to VCOUNT I/O register     */
unsigned short *pvtotal;          /* Pointer to VTOTAL I/O register     */
unsigned short *pveblnk;          /* Pointer to VEBLNK I/O register     */
unsigned short *pvsblnk;          /* Pointer to VSBLNK I/O register     */

void           (*mpsrv)();       /* monochrome pattern hline service   */
void           (*cpsrv)();       /* color pattern hline service        */
void           (*msrv)();        /* mono fill service                  */
void           (*csrv)();        /* color fill service                 */

char           *font[8];
char           *fonthand[8];
unsigned short font_index;
unsigned long  logpal[256];
unsigned short xlate[256];
unsigned short ixlate[256];

unsigned char  *posbuf    = 0;
unsigned char  *ppatnbuf  = 0;
unsigned char  *scanbuf1  = 0;
static short   osisheap   = 0;    /* OSbuf mem is heap flag      */ 
static short   scanisheap = 0;    /* Spanbuf mem is heap flag    */
static short   patnisheap = 0;    /* pattern mem is heap flag    */
static char    *isrsave;
unsigned long  ossize;
static short   hres, vres;
static short   errflag = 0;

typedef struct
{
    unsigned short ignore;          /* Count passed by comm driver      */
    unsigned char *offaddr;         /* offscreen memory start address   */
    unsigned long  ossize;          /* offscreen memory size            */
    unsigned short psize;           /* Pixel size                       */
    unsigned short hres;            /* Horz resolution                  */
    unsigned short vres;            /* Vertical resolution              */
    unsigned char  *patnbuf;        /* Pattern buffer                   */
    unsigned short ePitch;          /* Screen pitch                     */
    unsigned long  eOffset;         /* Screen address                   */
    unsigned long  *GLogpal;        /* Logical palette address          */
    unsigned short eEFlags;         /* Enable flags                     */
} ENABLE_INFO;

unsigned long styletable[] =
{   0xFFFFFFFF, /* solid */
    0x3F3F3F3F, /* dash dash */
    0x33333333, /* dot dot dot dot */
    0x0FC30FC3, /* dash dot */
    0x333F333F, /* dash dot dot */
    0           /* null */
};          

/*----------------------------------------------------------------------*/
/*  EnableBoard - Enable Video display, setup any operating parms       */
/*  required, and fill in the ENABLE_INFO structure for the host.       */
/*----------------------------------------------------------------------*/
EnableBoard(p)
    ENABLE_INFO *p;
{
    static short    called = 0;
    register int i;
    register unsigned long Tmp;
    
    p->eEFlags = 0;
    if (p->ignore != (sizeof(ENABLE_INFO) - sizeof(short)) )
        errflag = 1;

    Tmp = (config.program_mem_end - config.program_mem_start + 32) / 8;
    if (Tmp < 0x100000)
        p->eEFlags |= EF_SHAREDDRAM;

    /* Set target system type   */
    target = HP10;
    if (config.device_rev & 0x10)
    {
        /*--------------------------------------------------------------*/
        /*  Target processor is 34020.  Check if VRAM Block Write is    */
        /*  supported in this mode.  BLWRITE bit in silicon_capability  */
        /*  field is set if the following conditions are met:           */
        /*      Vrams:  support block mode feature                      */
        /*      DPTCH:  of screen is multiple of 0x80                   */
        /*      PSIZE:  is 4, 8, 16, or 32                              */
        /*--------------------------------------------------------------*/
        target = HP20;
        if (config.mode.silicon_capability & BLWRITE)
            target |= HPVRAM;
    }
    /* Reset DI enable */
    *((unsigned short *)INTENB) &= ~0x0400;
    isrsave = get_vector( 10 );

    if (!called)
    {
        called = 1;

        /*--------------------------------------------------------------*/
        /*  Fill in addresses of I/O registers                          */
        /*--------------------------------------------------------------*/
        pvcount = (unsigned short *)VCOUNT10;
        pvtotal = (unsigned short *)VTOTAL10;
        pveblnk = (unsigned short *)VEBLNK10;
        pvsblnk = (unsigned short *)VSBLNK10;
        if ( target & HP20 )
        {
            pvcount = (unsigned short *)VCOUNT20;
            pvtotal = (unsigned short *)VTOTAL20;
            pveblnk = (unsigned short *)VEBLNK20;
            pvsblnk = (unsigned short *)VSBLNK20;
        }
        clipflag = 0;
        hres = config.mode.disp_hres;
        vres = config.mode.disp_vres;
        winpsize = config.mode.disp_psize;
        winpitch = config.mode.disp_pitch;

        if (target & HP20)
            winoffset = ((PAGE20 *)page)->BaseAddr20;
        else
            winoffset = (unsigned long)((PAGE10 *)page)->BaseAddr10;

        reset_wend = ((vres - 1) << 16) | (hres - 1);

        InitPalmgr();
        InitCursor();
        InitSrBkgnd();
        InitFonts();
        InitSpanSrv();
        BufAlloc();
    }

    /*------------------------------------------------------------------*/
    /*  Return information about our configuration to the driver.       */
    /*------------------------------------------------------------------*/
    p->offaddr     = posbuf;
    p->ossize      = ossize;        
    p->psize       = winpsize;
    p->hres        = hres;
    p->vres        = vres;
    p->patnbuf     = ppatnbuf;
    p->ePitch      = winpitch;
    p->eOffset     = winoffset;
    p->GLogpal     = logpal;
    p->eEFlags     |= !errflag;
    return (!errflag);
}

DisableBoard(p)
register int p;
{
    register int i;
    
    set_vector( 10, isrsave );

    if (0)
    {
        /*--------------------------------------------------------------*/
        /*  Free any cached fonts                                       */
        /*--------------------------------------------------------------*/
        for (i = 0;i < sizeof(font)/sizeof(char *);i++)
            if (font[i])
                gsph_free(fonthand[i]);
        font_index = 0;

        if (osisheap && posbuf)
            gsp_free(posbuf);

        if (scanisheap && scanbuf1)
            gsp_free(scanbuf1);

        if (patnisheap && ppatnbuf)
            gsp_free(scanbuf1);
    }
}

/*----------------------------------------------------------------------*/
/*  InitFonts - Zero out font array and set font index to zero          */
/*----------------------------------------------------------------------*/
InitFonts()
{
    register int i;
    
    for (i = 0;i < sizeof(font)/sizeof(char *);i++)
    {
        font[i] = 0;
        fonthand[i] = 0;
    }
    font_index = 0;
}

/*----------------------------------------------------------------------*/
/*  InitSpanSrv - Setup mono and color fill service routines based on   */
/*  the target pixel size.                                              */
/*----------------------------------------------------------------------*/
InitSpanSrv()
{
    static void (**srv)();

    /*------------------------------------------------------------------*/
    /*  Setup mono and color fill service routines based on pixel size  */
    /*  and the type of hardware present (34010,20, etc)                */
    /*------------------------------------------------------------------*/
    srv = fillsrv10;
    if (target & HP20)
        srv = fillsrv20;

    msrv = srv[0];  mpsrv = srv[1];  
    csrv = srv[2];  cpsrv = srv[3];
    lmpfill = srv[4];
    lcpfill = srv[5];
}

/*----------------------------------------------------------------------*/
/* BufAlloc() - Allocate a scan buffer for use by the 340 primitives,   */
/* and a workspace for use by the host.                                 */
/*----------------------------------------------------------------------*/
BufAlloc()
{
    register short n_areas;
    register OFFSCREEN_AREA *poa = offscreen;

    scanbuf1 = (unsigned char *)gsp_malloc( (hres*winpsize) / 8);
    ppatnbuf = (unsigned char *)gsp_malloc( (8*8*winpsize)/8 );
    scanisheap = 1;
    patnisheap = 1;

    /*------------------------------------------------------------------*/
    /*  Search through available offscreen memory. If an area is        */
    /*  linear and 64K or greater, then use it as the workspace.        */
    /*------------------------------------------------------------------*/
    if ( n_areas = config.mode.num_offscrn_areas)
    {
        while( n_areas--)
        {
            ossize = poa->xext * winpsize;
            if ( ossize == config.mode.disp_pitch)
            {
                ossize = (ossize / 8) * poa->yext;
                if (ossize >= 0x10000)
                {
                    posbuf = poa->addr;
                    /*--------------------------------------------------*/
                    /*  If memory is at zero, adjust up 32 bits to avoid*/
                    /*  NULL confusion later on.                        */
                    /*--------------------------------------------------*/
                    if (!posbuf)
                    {
                        posbuf += 4;
                        ossize -= 4;
                    }
                    break;
                }
            }                                          
            ++poa;
        }
    }
    if (!posbuf)
    {
        if ((ossize = gsp_maxheap()) >= 0x20000)
            ossize = 0x10000;  
        else
            ossize /= 2;

        if (ossize < 0x8000)
            errflag = 1;
                                                     
        posbuf =  (unsigned char *)gsp_malloc(ossize);  
        osisheap = 1;
    }
}


