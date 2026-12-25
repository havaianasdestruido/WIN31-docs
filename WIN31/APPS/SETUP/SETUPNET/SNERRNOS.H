
/* Error Numbers */
#define	SNERR_BASE		0

/* Used in several places */
#define SNERR_SUCCESS	0
#define SNERR_USERQUIT	-1

/* SNWBCFG.C Errors */
#define	SNERR_WC_MAKEPROCERR		(SNERR_BASE + 0x0100)

/* SNMODIFY.C Errors */
#define SNERR_M_TOOFEWREDIRFIELDS	(SNERR_BASE + 0x0200)
#define SNERR_M_TOOFEWSERVERFIELDS	(SNERR_BASE + 0x0201)
