@echo off
chcp 65001 >nul
echo tm535 derleniyor (WSL Tmapp_test)...
wsl -d Tmapp_test -- sh -c "cd /mnt/c/Users/murat/Projects/M535_TMOS && sh tools/tm535/build.sh"
echo.
echo Bitti. Yukaridaki ciktiyi kontrol et.
pause
