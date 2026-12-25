cd ..
REM %1=odk destination <drive>:<directory>

if "%1" == "" goto usage

cd > bld_ddk.1
tools\sed "s/^/s\/tools\//" bld_ddk.1 > bld_ddk.0
tools\sed "s/$/\\tools\//" bld_ddk.0 > bld_ddk.1
tools\sed "s/\\/\\\\/g" bld_ddk.1 > bld_ddk.0
del bld_ddk.1

md %1\dosmgr
copy vxd\dosmgr\*.asm %1\dosmgr
copy vxd\dosmgr\*.inc %1\dosmgr
copy vxd\dosmgr\*.def %1\dosmgr
md %1\dosmgr\inc
copy dosinc\*.asm %1\dosmgr\inc
tools\sed -f bld_ddk.0 bld_ddkd.bat > bld_ddk.1
tools\sed "s/includes/includes -Iinc/" bld_ddk.1 > %1\dosmgr\bld_ddkd.bat
tools\run -d%1\dosmgr bld_ddkd.bat dosmgr
del %1\dosmgr\bld_ddkd.bat

echo s/^inc\///> bld_ddk.0
echo t delete>> bld_ddk.0
echo b>> bld_ddk.0
echo :chknxt>> bld_ddk.0
echo N>> bld_ddk.0
echo :delete>> bld_ddk.0
echo s/\\$//>> bld_ddk.0
echo t chknxt>> bld_ddk.0
echo N>> bld_ddk.0
echo d>> bld_ddk.0

tools\sed "s/-I..\\include/-Iinc -I..\\include/" %1\dosmgr\makefile > bld_ddk.1
tools\sed -f bld_ddk.0 bld_ddk.1 > %1\dosmgr\makefile
tools\sed "s/-I..\\include/-Iinc -I..\\include/" %1\dosmgr\dosmgr > bld_ddk.1
tools\sed -f bld_ddk.0 bld_ddk.1 > %1\dosmgr\dosmgr
del bld_ddk.0
del bld_ddk.1
goto end

:usage
echo USAGE:  MAKEOAK <drive>:<directory>
echo the destination drive & directory must be specified
:end
