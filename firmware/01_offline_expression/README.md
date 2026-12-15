# XU-01 离线表情

打开 [主程序](XU_01_Offline_Expression/XU_01_Offline_Expression.ino)，保留同目录的所有驱动文件。此版来自 2026-10-07 的 V01 SUCCESS 备份。

无需填写网络配置。启动后观察自动表情、眨眼和视线变化，轻搓触摸屏可测试害羞反应。表情由 LVGL 绘制，无需另装图片素材。

原版启动时会短暂扫描附近的 Wi-Fi 和蓝牙设备，不连接家庭网络，也不提供网页或 MCP 控制。

## 编译环境

本机使用 Arduino ESP32 3.3.12 和 LVGL 8.3.10，保留了原工程的硬件驱动和已停用的厂家示例。LVGL 使用本机已有的 lv_conf.h，仓库尚未附带这份库配置。

在 Arduino IDE 中选择 ESP32S3 Dev Module，Flash Size 选 16 MB，分区选择 app3M_fat9M_16MB，PSRAM 选 OPI PSRAM。以上是本机编译参数，上传前请核对实际板卡。点击“验证”仅编译，点击“上传”将替换设备当前程序。
