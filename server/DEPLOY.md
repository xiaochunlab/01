# 在新 VPS 部署一号机

这套方案把 Node 服务和 OpenAI 隧道都放在 VPS 上。电脑可以关机，机器人仍需联网。每个实例服务一台设备。服务只保留最新表情，进程重启后恢复自动。想先体验可用[免 VPS 版](../docs/本地MCP控制教程.md)。

**先确认条件**　需要能使用自定义 MCP 和隧道的工作区、Linux VPS（以下以 Debian/Ubuntu + systemd 为例）、已配置有效证书的专用 HTTPS 域名、Nginx、OpenSSL 和 Node.js 22.23 或 24 LTS。按[隧道教程前两步](../docs/OpenAI隧道接入.md)领取独立隧道 ID 和运行密钥。以下命令用于新环境，不要在已有一号机服务上直接执行。已有 8788 端口、同名服务或配置时先停止本教程，避免覆盖。

## 1. 安装并在本机模拟

把本仓库 server 目录传到 VPS，进入该目录。下面的系统配置命令使用 root 权限。确认 node 路径为 /usr/bin/node，否则调整服务文件。不要上传个人 .env、node_modules 或线上配置。

~~~bash
node -v
command -v node
npm ci --ignore-scripts
npm test
~~~

看到测试通过再继续。测试只访问随机本地端口，不需要真实密钥或机器人。

~~~bash
install -d -m 755 /opt/xu01
install -m 644 server.mjs package*.json tunnel.example.yaml /opt/xu01/
install -m 644 xu01.service xu01-tunnel.service /etc/systemd/system/
install -m 644 nginx-location.conf /opt/xu01/
cd /opt/xu01
npm ci --omit=dev --ignore-scripts
~~~

## 2. 生成两把独立密钥

只在首次安装运行一次。先确认 /etc/xu01 不存在。保存好密钥，重新生成后需同步更新设备或隧道。使用 Bash，关闭命令跟踪和终端录制。

~~~bash
(
  set -euC
  umask 077
  mkdir -m 700 /etc/xu01
  echo "GPT01_TOKEN=$(openssl rand -hex 32)" > /etc/xu01/server.env
  echo "DEVICE_TOKEN=$(openssl rand -hex 32)" >> /etc/xu01/server.env
  grep '^GPT01_TOKEN=' /etc/xu01/server.env > /etc/xu01/tunnel.env
  read -rs -p 'OpenAI runtime key: ' key
  printf '\n'
  test -n "$key"
  printf 'CONTROL_PLANE_API_KEY=%s\n' "$key" >> /etc/xu01/tunnel.env
)
systemctl daemon-reload
systemctl enable --now xu01.service
systemctl is-active xu01.service
~~~

GPT01_TOKEN 仅供隧道控制表情。DEVICE_TOKEN 只允许读取状态。CONTROL_PLANE_API_KEY 仅连接 OpenAI。服务只监听回环地址，无需放行 8788。

## 3. 只向机器人开放 HTTPS 轮询

在专用域名已有的 Nginx HTTPS server 块内加入以下一行。模板自带兜底 location /，不要与旧规则重叠，尤其不要放到其它站点的共享配置里。

~~~nginx
include /opt/xu01/nginx-location.conf;
~~~

执行 `nginx -t && systemctl reload nginx`。先请求不带凭据的轮询地址，应得到 401。再用以下方式测试，将域名改成自己的。应返回类似 `1780000000,-1` 的文本。

~~~bash
(
  . /etc/xu01/server.env
  printf 'header = "Authorization: Bearer %s"\n' "$DEVICE_TOKEN" |
    curl -fsS -K - https://robot.example.com/api/device/poll
)
~~~

## 4. 从 VPS 接入 ChatGPT

从 [OpenAI 官方发行页](https://github.com/openai/tunnel-client/releases/latest) 下载匹配 CPU 的 Linux 客户端，解压并安装为 /usr/local/bin/tunnel-client，确保可执行。复制配置并将其中唯一的 REPLACE_WITH_TUNNEL_ID 替换成自己的隧道 ID。仅填写 ID，密钥由 systemd 注入。

~~~bash
cd /opt/xu01
cp -n tunnel.example.yaml tunnel.yaml
nano tunnel.yaml
(
  set -a
  . /etc/xu01/tunnel.env
  set +a
  /usr/local/bin/tunnel-client doctor --config /opt/xu01/tunnel.yaml --explain
)
~~~

诊断通过后运行 `systemctl enable --now xu01-tunnel.service`。按[接入教程第 4 步](../docs/OpenAI隧道接入.md)在 ChatGPT 选择此隧道，插件可命名为“一号机云端版”。不用启动 Windows 桥接。若找不到工具，核对工作区关联、隧道状态和 [请求头配置](https://github.com/openai/tunnel-client/blob/main/docs/configuration.md)。不要给公网代理配置自动补控制密钥的规则。

## 5. 验收与设备接入

让插件调用 set_face 切到 shy，再重复第 3 步，版本应变化且结尾为 ,2。切回 auto 应为 ,-1。这证明云端收发正常。用 `systemctl is-active xu01 xu01-tunnel` 检查两个服务。返回 401 时先区分正在用控制端还是设备端的凭据。

**设备接入尚需适配**　保留可用固件。在 04 工程的独立副本中修复 Wireless.cpp 的孤立引号和密码行分号，配置家庭 Wi-Fi，使用自己的 HTTPS 轮询地址。ESP32 需校验服务器证书链并同步时间，建议用 WiFiClientSecure 加根证书，在 GET 前设置 Authorization 为 Bearer 加空格和 DEVICE_TOKEN。旧式查询参数 token 仅为兼容保留，可能出现在日志中。不要将真实密钥写进仓库。该步骤尚未在新固件上实测，不能直接烧录当前 04 副本。

验证设备时先切开心，再切害羞，每次等几个轮询周期，以屏幕为准。排错时不要公开含凭据的日志。停用测试服务用 `systemctl disable --now xu01-tunnel xu01`，并撤回专用站点的 include，检查 Nginx 配置后再重载。

