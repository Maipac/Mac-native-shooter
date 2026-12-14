@echo off
rem Startet das Spiel (mit Hauptmenue) direkt aus dem Projekt.
rem Optional: UE_ROOT setzen, falls die Engine woanders liegt.
if "%UE_ROOT%"=="" set "UE_ROOT=C:\Program Files\Epic Games\UE_5.8"
set "PROJECT_DIR=%~dp0..\.."
"%UE_ROOT%\Engine\Binaries\Win64\UnrealEditor.exe" "%PROJECT_DIR%\NativeShooter.uproject" /Engine/Maps/Entry -game -windowed -ResX=1280 -ResY=720 -log %*
