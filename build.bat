@echo off
REM Build script para Windows (MinGW-w64 + C++17 Minimalista + raylib estatica)

set PROJECT_NAME=academia_fronteira.exe
set SRC_DIR=src
set BUILD_DIR=build
set RAYLIB_DIR=raylib

set CXXFLAGS=-std=c++17 -fno-exceptions -fno-rtti -O2 -flto -s -Wall -Wextra -Wpedantic -Wshadow -Werror -I%SRC_DIR% -I%RAYLIB_DIR%\include -D_DEFAULT_SOURCE
set LIBS=%RAYLIB_DIR%\lib\libraylib.a -lopengl32 -lgdi32 -lwinmm

if not exist %BUILD_DIR% mkdir %BUILD_DIR%

echo === Compilando %PROJECT_NAME% (C++17 ESTATICO) ===
x86_64-w64-mingw32-g++ %CXXFLAGS% %SRC_DIR%\*.cpp -o %BUILD_DIR%\%PROJECT_NAME% %LIBS%
if errorlevel 1 exit /b 1

xcopy /E /I /Y assets %BUILD_DIR%\assets >nul 2>&1
echo Pronto: %BUILD_DIR%\%PROJECT_NAME%
