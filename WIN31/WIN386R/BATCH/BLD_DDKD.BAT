rem echo off
REM bld_ddkd %1=device %2 %3 %4 %5=local flags(optional)

echo XX> bld_ddk.0
echo # sample make file for building %1 virtual device for Windows/386> %1
tools\sed "s/XX//" bld_ddk.0 >> %1
echo # comment this definition out with a "#", if building a non-debugging version>> %1
echo Debug=-DDEBUG>> %1
if "%2" == "" goto noversion
echo Version=%2 %3 %4 %5>> %1
tools\sed "s/XX//" bld_ddk.0 >> %1
echo .asm.obj:>> %1
tools\sed "s/XX/        masm5 -p -w2 -Mx $(Version) $(Debug) -I..\\include $*;/" bld_ddk.0 >> %1
tools\sed "s/XX//" bld_ddk.0 >> %1
echo .asm.lst:>> %1
tools\sed "s/XX/        masm5 -l -p -w2 -Mx $(Version) $(Debug) -I..\\include $*;/" bld_ddk.0 >> %1
goto dependencies
:noversion
tools\sed "s/XX//" bld_ddk.0 >> %1
echo .asm.obj:>> %1
tools\sed "s/XX/        masm5 -p -w2 -Mx $(Debug) -I..\\include $*;/" bld_ddk.0 >> %1
tools\sed "s/XX//" bld_ddk.0 >> %1
echo .asm.lst:>> %1
tools\sed "s/XX/        masm5 -l -p -w2 -Mx $(Debug) -I..\\include $*;/" bld_ddk.0 >> %1
:dependencies
tools\sed "s/XX//" bld_ddk.0 >> %1
echo #{}>> %1
tools\sed "s/XX//" bld_ddk.0 >> %1

tools\includes -I..\include *.asm > bld_ddk.1
tools\sed "s/de\//de\\/g" bld_ddk.1 > bld_ddk.2
tools\sed "s/ .*\.lst:/ :/" bld_ddk.2 >> %1
tools\sed "s/XX//" bld_ddk.0 >> %1

tools\ls -q *.asm > bld_ddk.2
tools\sed "s/\.asm */.obj /g" bld_ddk.2 > bld_ddk.3
tools\sed "1 s/^/OBJS =  /" bld_ddk.3 > bld_ddk.2
tools\sed "1 !s/^/        /" bld_ddk.2 > bld_ddk.1
tools\sed "$ !s/$/\\/" bld_ddk.1 >> %1
tools\sed "s/XX//" bld_ddk.0 >> %1

echo %1.386: %1.def $(OBJS)>> %1

tools\sed "s/XX/        link386 @%1.lnk/" bld_ddk.0 >> %1

tools\sed "s/\.obj /.obj+/g" bld_ddk.3 > bld_ddk.2
tools\sed "$ s/+$//" bld_ddk.2 > %1.lnk
echo %1.386 /NOI /NOD /NOP>> %1.lnk
echo %1.map /MAP>> %1.lnk
tools\sed "s/XX//" bld_ddk.0 >> %1.lnk
echo %1.def>> %1.lnk

tools\sed "s/XX/        addhdr %1.386/" bld_ddk.0 >> %1
tools\sed "s/XX/        mapsym32 %1/" bld_ddk.0 >> %1

copy %1 makefile
tools\sed "s/#{}//" makefile > %1
tools\sed "s/#{}/all:    %1.386/" makefile > bld_ddk.1
tools\sed "s/\(.*\)obj :/\1obj \1lst:/" bld_ddk.1 > makefile

del %1
del bld_ddk.?
