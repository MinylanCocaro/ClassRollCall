@echo off
chcp 65001 >nul
setlocal

if not exist dist mkdir dist

where g++ >nul 2>nul
if errorlevel 1 (
    echo [错误] 找不到 g++，请把 MinGW 的 bin 目录加入 PATH，或直接用 Dev-C++ 编译。
    exit /b 1
)

echo 正在编译...
g++ -std=c++11 -fexec-charset=GBK -O2 -pthread -static-libgcc -static-libstdc++ ^
    -mwindows src\main.cpp -o dist\ClassRollCall.exe -luser32 -lgdi32

if errorlevel 1 (
    echo [失败] 编译出错，请检查上面的信息。
    exit /b 1
)

echo [完成] dist\ClassRollCall.exe
