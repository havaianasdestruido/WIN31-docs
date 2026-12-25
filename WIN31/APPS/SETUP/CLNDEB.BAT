@echo off
delnode /q debug 
cd common
delnode /q debug
cd ..\dos
delnode /q debug
cd ..\win
delnode /q debug
cd ..
@echo on
