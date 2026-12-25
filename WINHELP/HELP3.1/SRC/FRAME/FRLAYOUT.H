#define RAWHIDE
#ifdef RAWHIDE
void PASCAL LayoutDEAtFCL(QDE, VA);
#endif
void PASCAL LayoutDEAtTO(QDE, TO);
void PASCAL LayoutDEAtTLP(QDE, TLP, INT);
void LayoutDeAtThumb(QDE, INT);
void PASCAL FreeLayout(QDE);
void ReviseScrollBar(QDE);
INT DyFinishLayout(QDE, INT, BOOL);
INT WFindThumb( unsigned INT, unsigned INT, VA, unsigned long, QDE);
INT WMulDiv(unsigned INT, unsigned long, unsigned long);
INT CbitSigBits(unsigned long);
VA  VaFromThumb( INT , QDE );
