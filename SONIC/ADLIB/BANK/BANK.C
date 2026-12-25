/****************************************************************************
 *
 *   bank.c
 *
 *   Copyright (c) 1991 Microsoft Corporation.  All Rights Reserved.
 *
 *   Dumps out info from a .bnk file
 *
 ***************************************************************************/

#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <io.h>
#include "..\adlib.h"

/***************************************************************************

    local data

***************************************************************************/

// name of instrument with a pointer to its position in the file
typedef struct {
    unsigned nrReference;
    char     usedFlag;                      // 0 if not used
    char     TimbreName[9];                 // max 8 char's + NULL
} BANKENTRY;

BANKHDR bhdr;
BANKENTRY  bentry;
TIMBRE     btimb;

int main(int argc, char *argv[])
{
int fd, i, n, p;
unsigned char * pByte;

    if (argc < 2) {
        printf("\nUsage: BANK bankfile");
        exit(1);
    }

    fd = open(argv[1], O_RDONLY | O_BINARY);
    if (fd < 1) {
        printf("\nFailed to open %s", argv[1]);
        exit(1);
    }

    if (read(fd, &bhdr, sizeof(bhdr)) != sizeof(bhdr)) {
        printf("\nFailed to read header");
        exit(1);
    }

    printf("\nHeader info for         %s", argv[1]);
    printf("\nVersion                 %c.%c", 
        bhdr.majorVersion + '0', bhdr.minorVersion + '0');
    printf("\nSignature:              ");
    for (i = 0; i < BANK_SIG_LEN; i++)
        printf("%c", bhdr.sig[i]);
    printf("\nList entries used       %d", bhdr.nrDefined);
    printf("\nTotal entries in list   %d", bhdr.nrEntry);
    printf("\nOffset to index is      %8.8XH", bhdr.offsetIndex);
    printf("\nOffset to timbre is     %8.8XH", bhdr.offsetTimbre);

    // print the entry list
    lseek(fd, bhdr.offsetIndex, SEEK_SET);
    printf("\nNo   Ref  U  Name");
    for(n = 0; n < bhdr.nrDefined; n++) {
        if (read(fd, &bentry, sizeof(bentry)) != sizeof(bentry)) {
            printf("\nFailed to read entry");
            exit(1);
        }
        printf("\n%3.3d  %3.3d  %d  %s", 
            n,
            bentry.nrReference,
            bentry.usedFlag,
            bentry.TimbreName);
    }

    // print the data list
    lseek(fd, bhdr.offsetTimbre, SEEK_SET);
    for(n = 0; n < bhdr.nrEntry; n++) {
        if (read(fd, &btimb, sizeof(btimb)) != sizeof(btimb)) {
            printf("\nFailed to read entry");
            exit(1);
        }
        printf("\n\nNo  M  Vo  W0  W1");
        printf("    kl mu fb at sl su de re ou am vi kr fm");

        printf("\n%3.3d %c  %2.2d  %2.2d  %2.2d",
            n,
            btimb.mode ? 'p' : 'm',
            btimb.percVoice,
            btimb.wave0,
            btimb.wave1);

        printf("    ");
        pByte = (unsigned char *)&btimb.op0;
        for (p = 0; p < 13; p++) {
            printf("%2.2X ", *pByte++);
        }
        printf("\n                     ");
        pByte = (unsigned char *)&btimb.op1;
        for (p=13; p<26; p++) {
            printf("%2.2X ", *pByte++);
        }
    }

    close(fd);
    return 0;
}
