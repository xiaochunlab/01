# V0.5 小纸条 · USB 实机版

已经烧录 XU_USB 的一号机可以直接从第 2 步开始。换一段文字或改显示时间，重新发送即可。无需 VPS、MCP 密钥或互联网连接来传送留言。

![320 × 240 设备位图预览](sample.png)

## 1. 首次烧录

1. 打开 [XU_USB](XU_USB/)，把 secrets.example.h 复制为同目录的 secrets.h。设置独立热点密码和自己的 Wi-Fi。只用 USB 时可保留家庭网络占位值，启动时等待联网超时，设备会开启本地控制热点。旧表情服务地址 GPT_CLOUD_POLL_URL 默认留空，不要填入公共或不可信地址。
2. 用 Arduino IDE 打开 XU_USB.ino，选择 ESP32S3 Dev Module。使用 Arduino ESP32 3.3.12、LVGL 8.3.10 和已配置的 lv_conf.h。原型机烧录时使用 4 MB Flash 设置、Huge APP 分区、PSRAM Disabled，保留了原来的分区布局。这是原型机参数，换板前请核实硬件并备份。
3. **USB Mode 选 Hardware CDC and JTAG，USB CDC On Boot 选 Enabled。** 选择实际串口，验证并上传。烧录会替换当前程序。上传后关闭串口监视器，以免占用端口。

## 2. 发送第一张小纸条

在 Windows 电脑安装 Node.js 22.23 或 24 和 Microsoft YaHei 或 Noto Sans CJK SC 字体。用数据线连接机器人。在仓库的 [server/v05](../../server/v05/) 目录打开 PowerShell，首次安装依赖。仅本机渲染，不需要启动服务。

~~~powershell
npm.cmd ci --ignore-scripts
.\send.ps1 -Preview -Message "晚上好！"
~~~

预览命令输出校验信息和临时 PNG 的路径，不访问串口。私人留言请注意本机命令历史和临时文件。下面把 COM3 换成 Arduino IDE 显示的端口。

~~~powershell
.\send.ps1 -Port COM3 -Status
.\send.ps1 -Port COM3 -Message "晚上好！`n今天也辛苦啦。`n( •̀ ω •́ )" -Seconds 0
.\send.ps1 -Port COM3 -Message "记得喝水呀" -Seconds 15
~~~

一条一条运行，后一条会替换前一条。XU:DISPLAY=505 表示固件已接受这一帧。0 秒为常驻，可轻触关闭；1 至 3600 为显示秒数。USB 工具默认在关闭后显示开心表情。WIFI=0 不影响 USB 传输。若端口忙，先关闭串口监视器和其他串口程序。

## 显示与验证范围

- 深色背景、浅蓝色文字，常规字重，全屏从 24 px 起，长句自动换行或缩至 20 px。内容太长请分条。特殊字符是否能显示取决于电脑字体。
- 2026-12-15 原型机通过 USB 先后显示中文、浅蓝小字和带颜文字的新留言，换内容无需重刷。公开工程移除了原机凭据，旧表情轮询为可选项。公开发送脚本已做本地渲染和帧校验，示例图为位图预览。
- USB 和云端使用两个独立的工程。USB 版不接收云端文字。触摸关闭和超时逻辑已实现，完整交互待实机逐项验收。[云端文字 MCP](README.md) 已通过无线实机测试，需另刷 XU_01_Notes 并独立部署 V0.5 服务端。

