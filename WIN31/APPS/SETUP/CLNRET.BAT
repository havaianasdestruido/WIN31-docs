@echo off
delnode /q retail 
cd common
delnode /q retail
cd ..\dos
delnode /q retail
cd ..\win
delnode /q retail
cd ..
@echo on

