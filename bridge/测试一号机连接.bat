@echo off
chcp 65001 >nul
title XU-01 Connection Test
set "ROBOT_URL=http://gpt-01.local"
echo 正在请求 XU-01 切换为开心表情...
curl.exe -L --max-time 6 "%ROBOT_URL%/face?value=1" >nul
if errorlevel 1 (
  echo.
  echo 连接失败。请确认电脑与 XU-01 使用同一个 Wi-Fi。
) else (
  echo.
  echo 成功：XU-01 应该已经变成开心表情。
)
pause
