# 基础篇 · 不买 VPS，用 ChatGPT 控制一号机

电脑和一号机连同一个 Wi-Fi。ChatGPT 通过 OpenAI Secure MCP Tunnel 找到电脑上的 Bridge，Bridge 再访问机器人的网页接口。用 ChatGPT 控制时，电脑要保持唤醒，桥接和隧道都要运行。只想手动点表情，完成第一步即可。

## 1. 先让一号机笑一下

使用 [02 Wi-Fi 固件](../firmware/02_wifi_control/README.md)。已有能用的网页控制时直接测试，无需重刷。用电脑打开 [机器人网页](http://gpt-01.local/)，点击“开心”，观察屏幕。如果打不开，从路由器查设备 IP，用 http:// 加 IP 打开。确认两台设备能互访，访客网络可能隔离设备。

## 2. 启动电脑上的 Bridge

Windows 安装 [Node.js LTS](https://nodejs.org/)，在 [bridge](../bridge/) 里先运行「安装依赖.bat」，再运行「启动桥接.bat」。保持窗口打开。

若只能用 IP 访问，改为在 bridge 文件夹打开 PowerShell，运行以下命令启动，替换示例 IP。不要同时开两份 Bridge。

~~~powershell
$env:XU01_URL = 'http://192.168.1.123'
npm.cmd start
~~~

打开 [本机健康检查](http://127.0.0.1:8787/health)，应看到 `ok: true` 和机器人地址。这里只验证 Bridge 已启动。仓库的「测试一号机连接.bat」固定访问 gpt-01.local，用 IP 时请直接测试网页。

## 3. 接入 ChatGPT

按 [领取隧道 ID 和密钥、连接 ChatGPT](./OpenAI隧道接入.md) 完成配置。已有隧道配置时，直接从该页第 3 步启动。无需开启公网端口。

## 4. 实机验收

在聊天中选中刚创建的本地插件，避免同时选云端版。说“用一号机的 set_face 切换到害羞”，确认屏幕变红，再说“恢复自动循环”。工具支持 auto、normal、happy、shy、sad。测试时松开触摸屏，避免触摸表情干扰。

| 现象 | 先检查什么 |
|---|---|
| 网页能用，健康检查打不开 | 检查桥接窗口的报错和 8787 端口是否被占用 |
| 健康检查正常，找不到工具 | 查看隧道窗口、工作区关联和权限，再重新扫描工具 |
| 能调用但屏幕不变 | 对照健康检查的 robot 地址与实际设备 IP，确认选的是本地插件 |
| 电脑休眠后失效 | 唤醒电脑并检查两个进程。希望脱离电脑运行可看 [VPS 进阶篇](../server/README.md) |

停止使用时在两个窗口分别按 Ctrl+C。手动网页控制仍可使用。
