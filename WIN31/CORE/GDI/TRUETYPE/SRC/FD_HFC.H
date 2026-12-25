typedef struct _FC
{
#ifndef WINDOWS
  unsigned	   uValid;
  PFC              pfcNext;
#endif
  fs_GlyphInputType fgi;
  fs_GlyphInfoType fgo;
  PFONT            pfnt;
  GLYPH 	   giLast;
  unsigned         fStatus;
  int              Mx00;
  int              Mx11;
  unsigned         Shifts;
  ULONG            ulHdmxPosTable;
  unsigned         cHdmxRecord;
  TRACE_FUNC       traceFunc;   /* Call who */
} FC;
