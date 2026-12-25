/* dialog box id */

#define WAVEADJ             1
#define CALCULATE           2

/* dialog controls */

#define ID_SPEED_SCROLL     100
#define ID_VOLUME_SCROLL    101
#define ID_SPEED_VALUE      102
#define ID_VOLUME_VALUE     103
#define ID_TEST             104
#define ID_RESET            105
#define ID_MAX_SECONDS      106
#define ID_INTERRUPTS       107

/* strings */

#define IDS_PRODUCTNAME     42

#define SZCODE char _based(_segname("_CODE"))

/* stuff in wavedlg.c */

extern BOOL FAR PASCAL _loadds WaveAdjWndProc(HWND, WORD, WORD, LONG);

/* stuff in waves.c */

extern  HANDLE      ghInstance;
extern  int         multiplier;
extern  unsigned    base_cpu_speed;
extern  unsigned    max_seconds;

#define VERSION             0x0306          // version 3.06

#define DEFAULT_MULTIPLIER  500             // 5.00
#define DEFAULT_MAX_SECONDS 3               // max # seconds = 3

#define MINSPEED    10
#define MAXSPEED    300

#define MINVOLUME   100     //  1.00
#define MAXVOLUME   1000    // 10.00

extern  WORD        NEAR PASCAL uMulDiv(WORD, WORD, WORD);

extern  void        FAR PASCAL  init_volume_table(int multiplier);
extern  unsigned    NEAR PASCAL get_cpu_speed(void);
extern  void        NEAR PASCAL write_system_ini(void);

extern  DWORD       FAR PASCAL PlayWave(unsigned char huge *, DWORD, unsigned);
extern  void        FAR PASCAL SetMultiplier(unsigned);
extern  unsigned    FAR PASCAL GetMultiplier(void);
extern  void        FAR PASCAL SetCPUSpeed(unsigned);
extern  unsigned    FAR PASCAL GetCPUSpeed(void);
extern  void        FAR PASCAL set_max_seconds(WORD wMaxSeconds);
extern  HANDLE      FAR PASCAL LoadWaveFile(LPSTR);
extern  void        FAR PASCAL PlayWaveFile(HANDLE);
extern  void        FAR PASCAL DiscardWaveFile(HANDLE);
extern  void        FAR PASCAL PlayWaveResource(HANDLE);
