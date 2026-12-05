@echo off
rem Copies the robot's modules (*.h, *.cpp) from Final_Climbing_Code into
rem src\ so this sketch tests the current code. Run before every upload.
setlocal
set "HERE=%~dp0"
set "SKETCH=%HERE%..\..\Final_Climbing_Code"

if not exist "%SKETCH%\config.h" (
    echo ERROR: cannot find "%SKETCH%\config.h"
    exit /b 1
)

if exist "%HERE%src" rmdir /s /q "%HERE%src"
mkdir "%HERE%src"
copy /y "%SKETCH%\*.h" "%HERE%src\" >nul
copy /y "%SKETCH%\*.cpp" "%HERE%src\" >nul

echo Copied into "%HERE%src":
dir /b "%HERE%src"
