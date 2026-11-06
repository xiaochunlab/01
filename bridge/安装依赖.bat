@echo off
chcp 65001 >nul
title XU-01 Local MCP Bridge - 安装
cd /d "%~dp0"

where node >nul 2>nul
if errorlevel 1 (
  echo.
  echo [未发现 Node.js]
  echo 请先安装 Node.js LTS，再重新双击本文件。
  echo.
  pause
  exit /b 1
)

echo 正在安装 XU-01 Local MCP Bridge 所需组件...
call npm install
if errorlevel 1 (
  echo.
  echo 安装没有完成，请保存本窗口最后的报错信息。
  pause
  exit /b 1
)

echo.
echo 安装完成。下一步双击“启动桥接.bat”。
pause
