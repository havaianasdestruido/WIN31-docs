typedef struct
  {
    int lineup; 	    /* lineup/down, pageup/down are relative */
    int linedown;	    /* changes.  top/bottom and the thumb    */
    int pageup; 	    /* elements are absolute locations, with */
    int pagedown;	    /* top & bottom used as limits.	     */
    int top;
    int bottom;
    int thumbpos;
    int thumbtrack;
    BYTE  flags;              /* flags set on return                   */
  } ARROWVSCROLL;

typedef ARROWVSCROLL NEAR     *NPARROWVSCROLL;
typedef ARROWVSCROLL FAR      *LPARROWVSCROLL;

#define UNKNOWNCOMMAND 1
#define OVERFLOW       2
#define UNDERFLOW      4

int FAR PASCAL ArrowVScrollProc(int, int, LPARROWVSCROLL);
BOOL FAR PASCAL OddArrowWindow(HWND hArrowWnd);
BOOL NEAR RegisterArrowClass(HANDLE hInst);
