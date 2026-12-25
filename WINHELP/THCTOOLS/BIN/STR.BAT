@echo off
cp %1 \tmp\foo.sed
sed -f \tt\bin\str.sed \tmp\foo.sed > %1
rm \tmp\foo.sed
echo Str'd %1
