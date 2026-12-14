@echo off
rem Verbindet direkt mit einem Host per IP:  join_ip.bat 192.168.0.12
if "%~1"=="" (
  echo Benutzung: join_ip.bat ^<IP-Adresse^>
  exit /b 1
)
if "%UE_ROOT%"=="" set "UE_ROOT=C:\Program Files\Epic Games\UE_5.8"
set "PROJECT_DIR=%~dp0..\.."
"%UE_ROOT%\Engine\Binaries\Win64\UnrealEditor.exe" "%PROJECT_DIR%\NativeShooter.uproject" %1 -game -windowed -ResX=1280 -ResY=720 -log
