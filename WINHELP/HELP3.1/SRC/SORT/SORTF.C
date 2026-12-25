
//	-	-	-	-	-	-	-	-	-

//	SORTF.C

//	-	-	-	-	-	-	-	-	-

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "sort.h"

//	-	-	-	-	-	-	-	-	-

#define	TRUE	1
#define	FALSE	0

#define	PRIVATE	static
#define	NEAR	near

//	-	-	-	-	-	-	-	-	-

#define	CDECL	cdecl
#define	PASCAL	pascal

typedef	unsigned char	BYTE;
typedef	unsigned short	WORD;
typedef	unsigned long	DWORD;
typedef	short	BOOL;

//	-	-	-	-	-	-	-	-	-

#ifdef	SLOW

int	CDECL NCmp(
	char **	a,
	char **	b)
{
	return strcmp(*a, *b);
}

#endif

BOOL PASCAL FEnum(
	void *	pRec,
	void *	pUser)	// <-- This param is not used by this function.
{
	printf("%s", (char *)pRec);
	return TRUE;
}

#ifdef	HC

char	argchStrTab[256];

#endif

void	main(
	int	argc,
	char *	argv[])
{
	register short	i;
	BYTE	auc[cbMAX_REC_SIZE];
	void *	pspb;
	FILE	*pf;

	if (argc == 1) {
		fprintf(stderr, "Usage: %s [file ...]\n", argv[0]);
exit00:		return;
	}
#ifdef	HC
	for (i = 0; i < 256; i++)
		argchStrTab[i] = ((i >= 'a') && (i <= 'z')) ?
			(char)(i - (short)' ') : (char)i;
	if ((pspb = PInitSort(argchStrTab)) == NULL) {
#endif
#ifdef	MSL
	if ((pspb = PInitSort()) == NULL) {
#endif
#ifdef	TEXT
	if ((pspb = PInitSort()) == NULL) {
#endif
#ifdef	SLOW
	if ((pspb = PInitSort(NCmp)) == NULL) {
#endif
		printf("main: init failed.\n");
		goto exit00;
	}
	for (i = 1; i < argc; i++) {
		if ((pf = fopen(argv[i], "r")) == NULL) {
			perror(argv[i]);
exit01:			VEndSort(pspb);
			goto exit00;
		}
		for (;;) {
			short	nLen;
	
			if (fgets(auc, cbMAX_REC_SIZE - 4, pf) != auc)
				break;
			if ((nLen = strlen(auc)) > 0)	// Should never fail.
				if (auc[nLen - 1] != '\n') {
					strcat(auc, "\n");
					nLen++;
				}
			if (!FSortRec(pspb, nLen + 1, auc)) {
				printf("main: sort failed.\n");
				fclose(pf);
				goto exit01;
			}
		}
		fclose(pf);
	}
	FEnumSortedRecs(pspb, FEnum, NULL, FALSE);
	goto exit01;
}

//	-	-	-	-	-	-	-	-	-
