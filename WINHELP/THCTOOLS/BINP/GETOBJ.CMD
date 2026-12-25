%copy% copy -l :"%MACHELPDIR%:objects.lst" %TEMP%\objects.lst
sed -e "s/^\(.*\)/touch \1/" %TEMP%\objects.lst > %TEMP%\touchobj.cmd
%TEMP%\touchobj.cmd
