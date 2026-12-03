@echo off
rem rexmon - build com LLVM-MinGW (clang + lld, UCRT).
rem Uso: build.bat [release^|debug]   (padrao: release)
setlocal

set MODE=%1
if "%MODE%"=="" set MODE=release

cd /d "%~dp0"
if not exist build mkdir build

set SRC=src\main.c
set LIBS=-luser32 -lgdi32 -lkernel32
set CWARN=-std=c11 -Wall -Wextra -Wno-unused-parameter -D_WIN32_WINNT=0x0A00 -DWINVER=0x0A00

if /i "%MODE%"=="debug" (
    set CFLAGS=%CWARN% -O0 -g -gcodeview -DREXMON_DEBUG
    set LFLAGS=-municode -mwindows -Wl,--pdb=build\rexmon.pdb
) else (
    set CFLAGS=%CWARN% -Os -flto -ffunction-sections -fdata-sections -fno-asynchronous-unwind-tables -fno-unwind-tables -fno-ident -DNDEBUG
    set LFLAGS=-municode -mwindows -flto -s -Wl,--gc-sections -Wl,--icf=all -Wl,--build-id=none
)

windres -O coff -i res\rexmon.rc -o build\rexmon.res || goto :fail
clang %CFLAGS% %SRC% build\rexmon.res -o build\rexmon.exe %LFLAGS% %LIBS% || goto :fail

for %%F in (build\rexmon.exe) do echo [%MODE%] build\rexmon.exe = %%~zF bytes
exit /b 0

:fail
echo BUILD FALHOU
exit /b 1
