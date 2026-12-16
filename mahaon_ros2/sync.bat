@echo off
set "WIN_DIR=%~dp0"
wsl bash -c '"$(wslpath -u "%1")/sync.sh"' _ "%WIN_DIR:~0,-1%"
pause