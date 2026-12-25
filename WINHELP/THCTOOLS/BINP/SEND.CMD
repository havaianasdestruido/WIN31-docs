@echo off
cd > %TEMP%\sc1.tmp
echotime %1 %2 %3 %4 %5 %6 %7 %8 %9 >> %TEMP%\sc1.tmp
awk -f %THCTOOLS%\binp\send.awk %TEMP%\sc1.tmp > %TEMP%\sc2.tmp
awk -f %THCTOOLS%\binp\munge.awk macdir=":%MACHELPDIR%" pcdir="%HELPDIR%" direction=1 %TEMP%\sc2.tmp > %TEMP%\sc3.tmp
%COPY% shell < %TEMP%\sc3.tmp
