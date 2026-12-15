# XU-01 Local MCP Bridge

XIAOCHUN LAB · PROTOTYPE 001

这个小程序把 MCP 的 `set_face` 工具转发给家庭局域网中的 XU-01。

## 使用条件

- Windows 10 或 Windows 11
- Node.js LTS
- 电脑与 XU-01 连接到同一个 Wi-Fi
- 浏览器能够打开 XU-01 的局域网控制网页

## 第一次使用

1. 确认浏览器能打开 `http://gpt-01.local`。
2. 双击 `测试一号机连接.bat`。
3. 双击 `安装依赖.bat`，此步骤只需在第一次运行时执行。
4. 双击 `启动桥接.bat`，并保持黑色窗口开启。
5. 本地 MCP 地址为 `http://127.0.0.1:8787/mcp`。

## 可用表情

- `auto`：自动循环
- `normal`：默认
- `happy`：开心
- `shy`：害羞
- `sad`：伤心

## 自定义机器人地址

默认地址为 `http://gpt-01.local`，这是为兼容当前固件保留的地址。

如果该地址无法访问，可以先在命令提示符中运行：

```bat
set XU01_URL=http://一号机的局域网IP
npm start
```

以上两条命令必须在桥接程序所在目录的同一个命令提示符窗口中运行。

## 注意事项

- 本程序不会修改 Arduino、ESP32 或 LVGL 环境。
- 关闭 `启动桥接.bat` 的黑色窗口后，MCP 将暂时无法通过这台电脑控制 XU-01。
- 本地服务仅监听 `127.0.0.1`，不会直接暴露到局域网或公网。
- 需要从 ChatGPT 调用时，请继续阅读[免 VPS 连接教程](../docs/本地MCP控制教程.md)和[隧道密钥说明](../docs/OpenAI隧道接入.md)。希望电脑关机后仍能控制请看 [VPS 进阶篇](../server/README.md)。
