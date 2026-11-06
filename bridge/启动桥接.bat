@echo off
chcp 65001 >nul
title XU-01 Local MCP Bridge
cd /d "%~dp0"

if not exist "node_modules" (
  echo 尚未安装依赖，请先双击“安装依赖.bat”。
  pause
  exit /b 1
)

call npm start
echo.
echo 桥接服务已停止。
pause
