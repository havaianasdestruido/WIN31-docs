/*
 *	scan.h
 *
 *	Include file for scan routine.
 */

#if 0  /* As defined in scan.c: */

char * SzScanEnv( char * ) ;

#else  /* From the C standard library: */

char * getenv( const char * );
#define SzScanEnv( sz )     getenv( sz )

#endif
