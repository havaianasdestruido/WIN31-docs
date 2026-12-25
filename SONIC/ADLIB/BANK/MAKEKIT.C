/****************************************************************************
 *
 *   makekit.c
 *
 *   Copyright (c) 1991 Microsoft Corporation.  All Rights Reserved.
 *
 *   Creates drumkit.bin from drumkit.dat
 *
 ***************************************************************************/

#include <stdio.h>
#include <stdlib.h>

int main()
{
FILE *fpDat, *fpBin;
int key, patch, note, i;

    fpDat = fopen("drumkit.dat", "r");
    if (!fpDat) {
        printf("\rFailed to open drumkit.dat for reading");
        exit(1);
    }

    fpBin = fopen("drumkit.bin", "wb");
    if (!fpBin) {
        printf("\rFailed to open drumkit.bin for writing"); 
        exit(1);
    }

    // read each line and convert it
    do {
        i = fscanf(fpDat, "%d %d %d", &key, &patch, &note);
        if (i < 3) break;
#ifdef DEBUG
        printf("\nKey: %d, Patch: %d, Note %d", key, patch, note);
#endif
        fputc((char)key, fpBin);
        fputc((char)patch, fpBin);
        fputc((char)note, fpBin);
        printf(".");
    } while(1);

    fclose(fpDat);
    fclose(fpBin);
    printf("\ndrumkit.bin created\n\n");
    return 0;
}
