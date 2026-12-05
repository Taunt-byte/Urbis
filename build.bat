@echo off
REM ==========================================================
REM  Urbis - script de compilacao para Windows (GCC + raylib)
REM
REM  Uso:
REM    build.bat          compila em modo debug (com console)
REM    build.bat release  compila otimizado, sem janela de console
REM    build.bat run      compila e executa
REM
REM  Por padrao usa a raylib instalada pelo instalador oficial
REM  em C:\raylib. Para outro local, defina RAYLIB_PATH antes:
REM    set RAYLIB_PATH=D:\libs\raylib
REM ==========================================================
setlocal EnableDelayedExpansion

if "%RAYLIB_PATH%"=="" set "RAYLIB_PATH=C:\raylib\raylib"

REM Se o gcc nao estiver no PATH, procura no w64devkit da raylib e no MSYS2
where gcc >nul 2>nul
if errorlevel 1 (
    if exist "C:\raylib\w64devkit\bin\gcc.exe" (
        set "PATH=C:\raylib\w64devkit\bin;!PATH!"
    ) else if exist "C:\msys64\mingw64\bin\gcc.exe" (
        set "PATH=C:\msys64\mingw64\bin;!PATH!"
    ) else if exist "C:\msys64\ucrt64\bin\gcc.exe" (
        set "PATH=C:\msys64\ucrt64\bin;!PATH!"
    ) else (
        echo [ERRO] gcc nao encontrado. Instale a raylib ou o MSYS2 e tente de novo.
        exit /b 1
    )
)

if not exist build mkdir build

REM Junta todos os .c da pasta src (novos modulos entram automaticamente)
set "SRC="
for %%f in (src\*.c) do set "SRC=!SRC! %%f"

set "CFLAGS=-std=c99 -Wall -Wextra -I"%RAYLIB_PATH%\src""
set "LDFLAGS=-L"%RAYLIB_PATH%\src" -lraylib -lopengl32 -lgdi32 -lwinmm"

if /I "%1"=="release" (
    set "CFLAGS=!CFLAGS! -O2"
    set "LDFLAGS=!LDFLAGS! -mwindows"
) else (
    set "CFLAGS=!CFLAGS! -g -O0"
)

echo Compilando Urbis...
gcc !SRC! -o build\urbis.exe !CFLAGS! !LDFLAGS!
if errorlevel 1 (
    echo [ERRO] Falha na compilacao.
    exit /b 1
)
echo OK: build\urbis.exe

if /I "%1"=="run" (
    cd build
    urbis.exe
    cd ..
)
endlocal
