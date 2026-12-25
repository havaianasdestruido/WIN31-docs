//
// structure for a 'normal' RIFF wave file.
//

#define FOURCC( ch0, ch1, ch2, ch3 )                         \
                ( (DWORD)(BYTE)(ch0) | ( (DWORD)(BYTE)(ch1) << 8 ) |    \
                ( (DWORD)(BYTE)(ch2) << 16 ) | ( (DWORD)(BYTE)(ch3) << 24 ) )

#define RIFF_RIFF       FOURCC('R','I','F','F')
#define RIFF_WAVE       FOURCC('W','A','V','E')
#define RIFF_DATA       FOURCC('d','a','t','a')
#define RIFF_FMT        FOURCC('f','m','t',' ')

typedef struct wavefileheader {
        DWORD   dwRiff;                 // must be 'RIFF'
        DWORD   dwSize;                 // size of riff file
        DWORD   dwWave;                 // must be 'WAVE'

        DWORD   dwFmt;                  // must be 'fmt '
        DWORD   dwSizeFmt;              // size of wave format

        WORD    wFormatTag;             // format type (WAVE_FORMAT_PCM = 1)
        WORD    nChannels;              // number of channels (i.e. mono, stereo, etc.)
        DWORD   nSamplesPerSec;         // sample rate
        DWORD   nAvgBytesPerSec;        // for buffer estimation
        WORD    nBlockAlign;            // block size of data
        WORD    wBitsPerSample;         // bits per sample

        DWORD   dwData;                 // must be 'data'
        DWORD   dwSizeData;             // size of wave data
        char    abData[];               // data
}       RIFFWAVE, FAR *LPRIFFWAVE;
