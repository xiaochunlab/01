# XU-01 本地 MCP 控制教程

## 工作原理

ChatGPT 私人插件 → OpenAI Secure MCP Tunnel → Windows 本地 MCP Bridge → 家庭局域网 → XU-01。Bridge 在电脑的 `http://127.0.0.1:8787/mcp` 提供 `set_face` 工具；隧道负责让 ChatGPT 安全调用本机服务。

## 准备

安装 Node.js、tunnel-client，并确保 v2rayN 或其他可用网络代理已开启。电脑和 XU-01 应连接同一 Wi-Fi。不同账号与 OpenAI Platform 环境的 Tunnel 配置可能不同，请按自己环境提供的说明取得私有配置和凭据。

## 首次安装与测试

1. 在 `bridge/` 双击“安装依赖.bat”。
2. 浏览器确认 `http://gpt-01.local` 可打开，再双击“测试一号机连接.bat”。
3. 若主机名无法解析，先确认同一 Wi-Fi、机器人在线，再通过 `XU01_URL` 环境变量指定机器人的局域网地址。

## 启动 Bridge 与 Secure MCP Tunnel

将真实 `gpt01.yaml` 存放在仓库外。参考 `bridge/config/gpt01.example.yaml` 的字段结构，按自己的 Platform 环境填写私有配置。设置以下环境变量后，双击 `bridge/启动完整本地控制.bat`：

- `TUNNEL_CLIENT_PATH`：tunnel-client.exe 的完整路径。
- `GPT01_CONFIG_PATH`：仓库外私有 gpt01.yaml 的完整路径。
- `HTTP_PROXY` 和 `HTTPS_PROXY`：v2rayN **实际监听且已测试可用**的本地 HTTP 代理地址。

也可以只双击“启动桥接.bat”启动本地 MCP。完整启动会分别打开 MCP Server 和 Tunnel 两个黑色窗口：前者接收工具调用并连接机器人，后者连接 OpenAI 控制平面。保持两个窗口开启。在 ChatGPT 中按当前账号支持的流程建立私人插件，连接对应的 Secure MCP Tunnel，并测试 `set_face`。关闭任一窗口后本地控制暂时离线，这是正常行为。

## 常见错误

- **No runtime aliases found**：当前状态目录没有 Runtime 别名；检查配置路径，或按当前 tunnel-client 版本和 Platform 指引创建别名。使用本教程的启动脚本时由 `--config` 指定私有配置文件。
- **Tunnel-client has not been seen for 300 seconds**：隧道进程未持续连接；确认 Tunnel 窗口仍在、配置路径正确、网络代理可用。
- **poll transport failed (network_error)**：检查 v2rayN 的实际 HTTP 代理端口，并测试经该代理到 `api.openai.com:443` 的连通性；核对 `HTTP_PROXY` 和 `HTTPS_PROXY`。
- **中文 BAT 乱码**：使用支持 UTF-8 的 Windows，批处理文件保存为 UTF-8 BOM 加 CRLF；脚本会运行 `chcp 65001`。
- **gpt-01.local 无法解析**：检查机器人和电脑的 Wi-Fi、mDNS 支持；可设置 `XU01_URL` 为机器人局域网 IP 地址。

**切勿把 API Key、Token、真实 tunnel_id 或 gpt01.yaml 提交到 GitHub。** 不要把 tunnel-client.exe、cloudflared.exe、node_modules 或本地日志加入仓库。