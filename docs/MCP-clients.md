# 用其他 MCP 客户端控制 XU-01

本项目将表情控制做成了 MCP 工具。客户端需要支持通过 HTTP 连接 MCP 服务并调用工具。先确认执行 MCP 请求的是哪台电脑或服务器，再选择地址。没有通用的“MCP Key”。

## 自建前端、桌面客户端

1. 按[本地桥接教程](本地MCP控制教程.md)的前两步启动 Bridge，确认网页能切换表情。
2. 在运行 Bridge 的同一台电脑上，给桌面客户端或自建应用的后端添加 Streamable HTTP 服务，地址填 `http://127.0.0.1:8787/mcp`。本地桥接无需隧道密钥。模型服务本身的登录或 API 费用另计。
3. 刷新工具列表，找到 `set_face`，试着说“让一号机害羞一下”，确认实机屏幕变化后再发“恢复自动循环”。

纯网页建议由同机后端代调 MCP。Bridge 会检查 Host 和 Origin，不要为跨域关闭校验。远程后端的 127.0.0.1 指向远程主机，不能直连家里的电脑。不要把控制密钥写进浏览器脚本。

## ChatGPT

本仓库的[隧道方案](OpenAI隧道接入.md)使用 OpenAI Platform 的隧道 ID 和受限运行密钥，密钥由 tunnel-client 使用。其他客户端不需要申请这把密钥。

## Claude 远程连接器（配置参考，未实机验证）

**先确认服务可达。** 本仓库的 [VPS 默认配置](../server/DEPLOY.md)只公开设备轮询接口，MCP 留在服务器本机。直接填轮询地址、localhost 或把域名后面加上 /mcp 都不能完成连接。

如果已有独立配置、可由 Claude 访问且要求认证的 HTTPS MCP 入口，可按 [Claude 官方指南](https://support.claude.com/en/articles/11175166-get-started-with-custom-connectors-using-remote-mcp) 操作。

1. 在 Connectors 中添加自定义连接器，输入服务提供的完整 MCP URL。
2. 按服务选择 OAuth 或 API key。若入口转发到本项目 VPS 服务并沿用其 Bearer 验证，选 API key，发送方式选 Authorization: Bearer，只填该服务的控制令牌，不要再加 Bearer 前缀。不要使用设备令牌、模型 API Key 或 OpenAI 隧道密钥。
3. 仅向可信用户开放。共享连接器可能让其他成员控制同一台机器人。确认能发现 set_face 后再测试。

以上步骤用于表情控制。USB 小纸条使用独立发送脚本，[云端文字版](../firmware/05_notes/README.md)已通过 VPS 直接调用 MCP 到实机显示的测试。连接器需指向 V0.5 服务并能发现 `show_text` 和 `show_message`。通过 ChatGPT 或 Claude 连接器发文字仍待分别实测。
