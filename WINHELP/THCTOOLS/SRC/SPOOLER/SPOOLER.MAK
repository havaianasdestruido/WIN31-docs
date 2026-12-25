!IFDEF DEBUG
CFLAGS= /FR /Lp /Od /Zi /DDEBUG
LFLAGS= /CO /MAP
!ELSE
CFLAGS= /Lp /Ox
LFLAGS=
!ENDIF


spooler.exe:	spooler.obj
      link spooler$(LFLAGS),,,/NOD:slibce slibcep;
      markexe windowcompat spooler.exe
!IFDEF DEBUG
      pwbrmake -v -o spooler.bsc *.sbr
!ENDIF

spooler.obj:	spooler.c
      cl -c $(CFLAGS) spooler.c
