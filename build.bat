@echo off
rem resmonl - build com LLVM-MinGW (clang + lld, UCRT).
rem Uso: build.bat [release^|debug^|probe]   (padrao: release)
rem   release/debug -> build\resmonl.exe
rem   probe         -> build\resmonl-probe.exe (console, valida os coletores)
setlocal

set MODE=%1
if "%MODE%"=="" set MODE=release

cd /d "%~dp0"
if not exist build mkdir build

set COLLECT=src\collect\collect.c src\collect\cpu.c src\collect\mem.c src\collect\net.c src\collect\disk.c src\collect\pdh.c
set LIBS=-luser32 -lgdi32 -lkernel32 -ladvapi32 -lpdh -liphlpapi -limm32 -lshell32
set CBASE=-std=c11 -Wall -Wextra -Wno-unused-parameter -D_WIN32_WINNT=0x0A00 -DWINVER=0x0A00 -DUNICODE -D_UNICODE -DWIN32_LEAN_AND_MEAN
set CREL=-Os -flto -ffunction-sections -fdata-sections -fno-asynchronous-unwind-tables -fno-unwind-tables -fno-ident -DNDEBUG
set LREL=-flto -s -Wl,--gc-sections -Wl,--icf=all -Wl,--build-id=none

if /i "%MODE%"=="probe" (
    clang %CBASE% -O2 src\probe.c %COLLECT% -o build\resmonl-probe.exe -mconsole %LIBS% -lpsapi || goto :fail
    for %%F in (build\resmonl-probe.exe) do echo [probe] build\resmonl-probe.exe = %%~zF bytes
    exit /b 0
)

if /i "%MODE%"=="debug" (
    set CFLAGS=%CBASE% -O0 -g -gcodeview -DRESMONL_DEBUG
    set LFLAGS=-municode -mwindows -Wl,--pdb=build\resmonl.pdb
) else (
    set CFLAGS=%CBASE% %CREL%
    set LFLAGS=-municode -mwindows %LREL%
)

windres -O coff -i res\resmonl.rc -o build\resmonl.res || goto :fail
clang %CFLAGS% src\main.c src\render.c src\config.c src\autostart.c src\tray.c src\lang.c %COLLECT% build\resmonl.res -o build\resmonl.exe %LFLAGS% %LIBS% || goto :fail

for %%F in (build\resmonl.exe) do echo [%MODE%] build\resmonl.exe = %%~zF bytes
exit /b 0

:fail
echo BUILD FALHOU
exit /b 1
