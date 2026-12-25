#include <stdio.h>
#include <fcntl.h>
#include <sys\types.h>
#include <sys\stat.h>

typedef unsigned char	    BYTE;
typedef unsigned int	    WORD;
typedef unsigned long	    DWORD;
typedef int		    BOOL;
typedef BYTE *  	    PBYTE;

#define LOWORD(l)	    ((WORD)(DWORD)(l))

#define min(a,b)            (((a) < (b)) ? (a) : (b))

#define FALSE               0
#define TRUE		    1

#define FOURCC( ch0, ch1, ch2, ch3 )                         \
		( (DWORD)(BYTE)(ch0) | ( (DWORD)(BYTE)(ch1) << 8 ) |	\
		( (DWORD)(BYTE)(ch2) << 16 ) | ( (DWORD)(BYTE)(ch3) << 24 ) )

typedef struct _ChunkHeader {
	DWORD	dwCKID;
	DWORD	dwSize;
} ChunkHeader;

/*  Chunk Types  */
#define RIFF_FILE       FOURCC('R','I','F','F')
#define RIFF_FORM       FOURCC('R','M','I','D')
#define RIFF_HDR        FOURCC('M','T','h','d')
#define RIFF_TRACK      FOURCC('M','T','r','k')
#define RIFF_DATA       FOURCC('d','a','t','a')

BYTE * rgb;          

#define MAXSIZE 32767

#define	GETMOTWORD(lpb)	((((WORD)*(PBYTE)(lpb)) << (8 * sizeof(BYTE))) + *((PBYTE)(lpb) + sizeof(BYTE)))
#define	GETMOTDWORD(lpd)	((((DWORD)GETMOTWORD(lpd)) << (8 * sizeof(WORD))) + GETMOTWORD((PBYTE)(lpd) + sizeof(WORD)))

char *pasz[] = {
    "Microsoft (R) MIDI File Marker Version 1.0\nCopyright (C) Microsoft Corp 1992. All rights reserved.\n\n",
    "MARKMIDI source destination\n\n",
    "Marks a MIDI file with a Microsoft meta-event to indicate that the\nfile is compatible with the Microsoft MIDI authoring guidelines.\n\n",
    "  source       Specifies the MIDI file to be marked.\n",
    "  destination  Specifies the filename for the marked file.\n",
    "The source file is not a valid MIDI file.\n",
    "A marked copy of the source file could not be written.\n",
    "There is not enough memory available to mark the file.\n",
    "File not found.\n",
    "Access denied.\n",
    "Required parameter missing.\n",
    "/?",
    "The destination file must be different from the source file.\n"
};

#define STR_COPYRIGHT    0
#define STR_USAGE        1
#define STR_DESCRIPTION  2
#define STR_SOURCE       3
#define STR_DESTINATION  4
#define STR_FORMAT       5
#define STR_WRITE        6
#define STR_MEMORY       7
#define STR_FILENOTFOUND 8
#define STR_ACCESS       9
#define STR_PARAMETER    10
#define STR_HELP         11
#define STR_SAME         12


void DoString(unsigned int i)
{
    printf("%s", pasz[i]);
}

void DoError(unsigned int i)
{
    if (i) {
        DoString(i);
        exit(0);
    }
}

unsigned int CopyHdr(int fSrc, int fDst, ChunkHeader *pchdr)
{
    if (read(fSrc, pchdr, sizeof(ChunkHeader)) != sizeof(ChunkHeader))
        return (STR_FORMAT);
    else if (write(fDst, pchdr, sizeof(ChunkHeader)) != sizeof(ChunkHeader))
        return (STR_WRITE);
    else 
        return 0;
}

unsigned int CopyChunk(int fSrc, int fDst, ChunkHeader *pchdr, BOOL fMot)
{
    DWORD dw;
    WORD w;
    

    if (fMot)
        dw = GETMOTDWORD(&pchdr->dwSize);
    else
        dw = pchdr->dwSize;
    
    while (w = LOWORD(min(dw, MAXSIZE))) {
        if (read(fSrc,rgb, w) != w)
            return (STR_FORMAT);
        if (write(fDst, rgb, w) != w) 
            return (STR_WRITE);
        dw = dw - w;
    }

    return 0;
}

main(int argc, char *argv[])
{
    int i; 
    int  fSrc, fDst;
    ChunkHeader chdr;
    DWORD dw, dwSav;
    BYTE MetaEvent[7] = {0x00, 0xFF, 0x7F, 0x03, 0, 0, 0x41};

    DoString(STR_COPYRIGHT);

    rgb = (BYTE *)malloc(MAXSIZE);

    if (!rgb)
        DoError(STR_MEMORY);

    for (i=0; i<argc; i++)
        if (!strcmp(argv[i],pasz[STR_HELP])) {
            DoString(STR_USAGE);
            DoString(STR_DESCRIPTION);
            DoString(STR_SOURCE);
            DoError(STR_DESTINATION);
        }
        
    if (argc < 3)
        DoError(STR_PARAMETER);

    if ((fSrc = open(argv[1], O_RDONLY | O_BINARY)) == -1) 
        DoError(STR_FILENOTFOUND);

    if (!strcmp(argv[1], argv[2]))      
        DoError(STR_SAME);

    if ((fDst = open(argv[2], O_WRONLY | O_CREAT | O_BINARY, S_IWRITE)) == -1)
        DoError(STR_ACCESS);

    // copy the initial chunk header

    DoError (CopyHdr(fSrc, fDst, &chdr));
    
    if (chdr.dwCKID == RIFF_FILE) {

        // RIFF file - check the form

        if (read(fSrc, &dw, 4) != 4)
            DoError(STR_FORMAT);
        
        if (write(fDst, &dw, 4) != 4)
            DoError(STR_WRITE);

        if (dw != RIFF_FORM)
            DoError(STR_FORMAT);

        // Find the data chunk

        do {
            DoError(CopyHdr(fSrc, fDst, &chdr));
            if (chdr.dwCKID != RIFF_DATA)
                DoError(CopyChunk(fSrc, fDst, &chdr, FALSE));
        } while (chdr.dwCKID != RIFF_DATA);

        // Copy the initial chunk header

        DoError(CopyHdr(fSrc, fDst, &chdr));
    }

    // check the header id

    if (chdr.dwCKID != RIFF_HDR)
        DoError(STR_FORMAT);
    
    DoError(CopyChunk(fSrc, fDst, &chdr, TRUE));

    // check the header id for track 0

    if (read(fSrc, &chdr, sizeof(ChunkHeader)) != sizeof(ChunkHeader))
        DoError(STR_FORMAT);
    
    if (chdr.dwCKID != RIFF_TRACK)
        DoError(STR_FORMAT);

    dwSav = chdr.dwSize;

    dw = GETMOTDWORD(&chdr.dwSize);
    dw += 7;
    chdr.dwSize = GETMOTDWORD(&dw);

    if (write(fDst, &chdr, sizeof(ChunkHeader)) != sizeof(ChunkHeader))
        DoError(STR_WRITE);

    // insert meta-event

    if (write(fDst, MetaEvent, 7) != 7)
        DoError(STR_WRITE);

    chdr.dwSize = dwSav;

    DoError(CopyChunk(fSrc, fDst, &chdr, TRUE));

    // copy remaining chunks

    while (!CopyHdr(fSrc, fDst, &chdr) && !CopyChunk(fSrc, fDst, &chdr, TRUE))
        ;
}


