# XU-01 Wi-Fi 网页控制

此版来自 GPT_01_Face_V02_WiFi。它在局域网内提供表情控制，保留 GPT-01 热点名称和 gpt-01.local 地址，兼容[本地 MCP 桥接程序](../../bridge/README.md)。无需 VPS。

## 首次配置

1. 在 [工程目录](XU_01_WiFi_Control/) 内复制 secrets.example.h，将副本命名为 secrets.h。缺少该文件时编译会报错。
2. 在副本中填写 HOME_WIFI_NAME 和 HOME_WIFI_PASSWORD，并将 GPT_AP_PASSWORD 改为独立的热点密码（8–63 个 ASCII 字符）。不要把真实配置写回示例文件或提交 secrets.h。
3. 打开 [主程序](XU_01_WiFi_Control/XU_01_WiFi_Control.ino) 并验证编译。

## 网页测试

- 设备启动后尝试连接家庭 Wi-Fi，最长约 12 秒。同一网络的手机或电脑打开 [控制页](http://gpt-01.local/)。若域名无法解析，可使用串口输出或路由器显示的设备 IP。
- 连接家庭网络失败时，设备会建立 GPT-01 热点。使用 GPT_AP_PASSWORD 连接该热点，打开 [热点控制页](http://192.168.4.1/)。修改配置后需重新编译并上传。
- 依次选择开心和自动，确认能切换表情并恢复循环。网页使用 GET /face?value=N，-1 为自动，0 为默认，1 为开心，2 为害羞，3 为伤心。
- 网页接口没有身份验证，仅在可信网络中使用，不要将控制端口映射到公网。

## 编译环境

本机使用 Arduino ESP32 3.3.12 和 LVGL 8.3.10，保留了原工程的硬件驱动和已停用的厂家示例。LVGL 使用本机已有的 lv_conf.h，仓库尚未附带这份库配置。

在 Arduino IDE 中选择 ESP32S3 Dev Module，Flash Size 选 16 MB，分区选择 app3M_fat9M_16MB，PSRAM 选 OPI PSRAM。以上是本机编译参数，上传前请核对实际板卡。点击“验证”仅编译，点击“上传”将替换设备当前程序。
