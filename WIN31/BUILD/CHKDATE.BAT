if "%1"=="" goto USAGE
if "%2"=="" goto USAGE

echo ############################################### Nodebug > \win31\build\filedate.txt
cd nodebug
dir | fgrep -v %1 | fgrep -v %2  >> \win31\build\filedate.txt
cd ..
echo " " >> \win31\build\filedate.txt

echo ############################################### Debug >> \win31\build\filedate.txt
cd debug
dir | fgrep -v %1 | fgrep -v %2   >> \win31\build\filedate.txt
cd ..
echo " " >> \win31\build\filedate.txt

echo ############################################### Debug\cvw >> \win31\build\filedate.txt
cd debug\cvw
dir | fgrep -v %1 | fgrep -v %2   >> \win31\build\filedate.txt
cd ..\..
echo " " >> \win31\build\filedate.txt

echo ############################################### SDKApps >> \win31\build\filedate.txt
cd sdkapps
dir | fgrep -v %1 | fgrep -v %2   >> \win31\build\filedate.txt
cd ..
echo " " >> \win31\build\filedate.txt

echo ############################################### Symbols\nodebug >> \win31\build\filedate.txt
cd symbols\nodebug
dir | fgrep -v %1 | fgrep -v %2   >> \win31\build\filedate.txt
cd ..\..
echo " " >> \win31\build\filedate.txt

echo ############################################### Symbols\nodebug >> \win31\build\filedate.txt
cd symbols\debug
dir | fgrep -v %1 | fgrep -v %2   >> \win31\build\filedate.txt
cd ..\..
echo " " >> \win31\build\filedate.txt

goto EGRESS

:USAGE
echo off
echo USAGE: chkdate DATE1 DATE2
echo    EX: chkdate 10-07-91 10-08-91
echo on

:EGRESS
