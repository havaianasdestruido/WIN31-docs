echo off
echo Making HPPCL5A
cd src
echo Making .OBJ files
nmake /f pclsrc
cd ..\rc
echo Making .RES file
nmake /f pclrc
cd ..
echo Linking
nmake /f hppcl5a
