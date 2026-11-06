@echo off
chcp 65001 >nul
setlocal
title XU-01 完整本地控制
cd /d "%~dp0"

if not exist "node_modules" (
  echo 缺少依赖。请先双击“安装依赖.bat”。
  pause
  exit /b 1
)
if not defined TUNNEL_CLIENT_PATH (
  echo 请设置 TUNNEL_CLIENT_PATH 为 tunnel-client.exe 的完整路径。
  pause
  exit /b 1
)
if not exist "%TUNNEL_CLIENT_PATH%" (
  echo 找不到 tunnel-client.exe，请检查 TUNNEL_CLIENT_PATH。
  pause
  exit /b 1
)
if not defined GPT01_CONFIG_PATH (
  echo 请设置 GPT01_CONFIG_PATH 为仓库外私有 gpt01.yaml 的完整路径。
  pause
  exit /b 1
)
if not exist "%GPT01_CONFIG_PATH%" (
  echo 找不到私有配置文件，请检查 GPT01_CONFIG_PATH。
  pause
  exit /b 1
)
if not defined HTTP_PROXY (
  echo 请设置 HTTP_PROXY 为已验证可用的本地 HTTP 代理地址。
  pause
  exit /b 1
)
if not defined HTTPS_PROXY (
  echo 请设置 HTTPS_PROXY 为已验证可用的本地 HTTP 代理地址。
  pause
  exit /b 1
)

start "XU-01 MCP Bridge" /D "%~dp0" cmd /k "node server.mjs"
timeout /t 2 /nobreak >nul
start "XU-01 Secure MCP Tunnel" /D "%~dp0" cmd /k ""%TUNNEL_CLIENT_PATH%" run --config "%GPT01_CONFIG_PATH%""
echo 已打开 MCP Bridge 和 Tunnel 两个窗口。请保持窗口开启。