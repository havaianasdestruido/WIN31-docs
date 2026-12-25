@ECHO OFF
REM This is to automate generation of the script.grp file
REM It needs 'grep' in your path
REM It also needs the sed-file 'def.sed to be in your cur dir.
REM This program will generate a gs.tmp that you will need to
REM verify before copying it over script.grp.
REM -- VatsanP
if "%1" == "" goto errend
grep @[0-9] %1 | grep -vy ;internal | grep -v ^; > gs0.temp
sed -f scrptgen.sed  < gs0.temp > gs.tmp
if "%1" == "user.def" echo \sPV_ >> gs.tmp
sort < gs.tmp > gs0.tmp
echo Start\s\s\s\s\sLength > gs.tmp
echo foo | sed s/foo// >> gs.tmp
echo Address\s\s\sExport >> gs.tmp
echo \s\s\sCODE >> gs.tmp
echo \s\s\sDATA >> gs.tmp
echo \s\s\sBEGDATA >> gs.tmp
echo  foo | sed s/foo// >> gs.tmp
echo Origin\s\s\sGroup >> gs.tmp
echo \s\s\sDGROUP >> gs.tmp
echo \s\s\sIGROUP >> gs.tmp
echo  foo | sed s/foo// >> gs.tmp
echo Publics\sby\sName >> gs.tmp
echo Publics\sby\sValue >> gs.tmp
echo  foo | sed s/foo// >> gs.tmp
echo Program\sentry\spoint >> gs.tmp
type gs0.tmp >> gs.tmp
del gs0.tmp
echo Generated temporary grp file gs.tmp
goto end
:errend
echo Usage: scrptgen def-filename
:end
