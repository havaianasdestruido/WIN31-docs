!IFDEF DEBUG
CFLAGS= /c /DDEBUG /c /AS /Od /Zi
!ELSE
CFLAGS=  /c /AS /Ox /Zi
!ENDIF


all: verdump.exe



verdump.obj: verdump.c
    cl $(CFLAGS) verdump.c

verdump.exe: verdump.obj
    link /Co /NOE verdump.obj vers.lib lzexps.lib;
