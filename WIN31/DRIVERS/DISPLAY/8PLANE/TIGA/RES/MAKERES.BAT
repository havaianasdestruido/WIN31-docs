if exist tiga.res erase tiga.res
if exist config.bin erase config.bin
if exist fonts.bin erase fonts.bin
make restiga.mak
if ERRORLEVEL 1 Goto EndLabel
del fonts.obj
del fonts.exe
del config.obj
del config.exe
:EndLabel
