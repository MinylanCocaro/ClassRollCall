@echo off
chcp 65001 >nul
setlocal

where msbuild >nul 2>nul
if errorlevel 1 (
    echo [错误] 找不到 msbuild。
    echo 请从开始菜单打开 "x64 Native Tools Command Prompt for VS 2022" 后再运行本脚本。
    exit /b 1
)

set PLATFORM=%1
if "%PLATFORM%"=="" set PLATFORM=x64

echo 正在编译 Release^|%PLATFORM% ...
msbuild ClassRollCall.sln /p:Configuration=Release /p:Platform=%PLATFORM% /m /v:minimal

if errorlevel 1 (
    echo.
    echo [失败] 编译出错，请查看上面的信息。
    exit /b 1
)

echo.
echo [完成] 产物在 dist\ 目录下。
