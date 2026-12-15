# 在哪里领密钥，怎么接上 ChatGPT？

适用于 [免 VPS 的本地桥接](./本地MCP控制教程.md)。下文的 Key 用来让电脑上的 tunnel-client 连接 OpenAI，机器人本身不需要它。只用局域网网页控制可跳过整篇。

**先看权限。** [ChatGPT 官方接入说明](https://help.openai.com/en/articles/12584461-connecting-custom-mcp-servers-in-chatgpt) 列出的完整自定义 MCP 接入适用于网页版 Business、Enterprise 和 Edu。先确认工作区允许创建自定义 MCP 插件。Platform 的组织权限与 ChatGPT 工作区权限分别管理。看不到入口时先核对账号和管理员授权，创建 API Key 本身不会解锁插件功能。

## 1. 获取隧道 ID

打开 [OpenAI Platform → Tunnels](https://platform.openai.com/settings/organization/tunnels)，确认选对组织。创建或选择一条专用隧道，关联目标 ChatGPT 工作区，复制 tunnel_id。创建需 Tunnels 的 Read 和 Manage，运行及选择隧道需 Read 和 Use。下载官方 [tunnel-client](https://github.com/openai/tunnel-client/releases/latest) 的 Windows 版本并解压。

## 2. 创建运行密钥

在同一组织打开 [Runtime API keys](https://platform.openai.com/settings/organization/api-keys)，创建新密钥。权限选 Restricted，在 Tunnels 下只勾 Read 和 Use。创建后立即保存到密码管理器。不要用管理员密钥，不要把密钥贴到聊天、代码、截图或配置模板里。若泄露，撤销旧密钥后重新创建。

## 3. 电脑端连接

1. 将 [配置模板](../bridge/config/gpt01.example.yaml) **复制到仓库外**，例如 C:\XU01\gpt01.yaml。只把 REPLACE_WITH_YOUR_OWN_TUNNEL_ID 替换为第 1 步的 ID。保留 `api_key: env:CONTROL_PLANE_API_KEY` 和 `http://127.0.0.1:8787/mcp`。
2. 确认 Bridge 正在运行。另开一个 PowerShell 窗口，按实际路径修改前两行，运行下列命令。出现输入提示时粘贴第 2 步密钥并回车，输入不会回显。每次新开窗口都要重新输入。

~~~powershell
$client = 'C:\XU01\tunnel-client.exe'
$config = 'C:\XU01\gpt01.yaml'
$key = Read-Host 'OpenAI runtime key' -AsSecureString
try {
    $env:CONTROL_PLANE_API_KEY = [System.Net.NetworkCredential]::new('', $key).Password
    & $client doctor --config $config --explain
    if ($LASTEXITCODE -eq 0) { & $client run --config $config }
} finally {
    Remove-Item Env:CONTROL_PLANE_API_KEY -ErrorAction SilentlyContinue
    $key.Dispose()
}
~~~

3. 保持窗口打开。诊断失败时先核对路径、组织、隧道 ID 和 Read / Use 权限。上面的方式可直连。仓库原有「启动完整本地控制.bat」另需配置代理变量，使用以上命令时无需再点该脚本。

## 4. 在 ChatGPT 里添加

网页版打开 Plugins → ＋ → Add custom MCP server。取名“一号机本地版”，Connection 选择 Tunnel，选中刚才的隧道或填写其 ID。仓库的本地 Bridge 未实现 OAuth，若出现服务认证选项，按此选择无额外认证。运行密钥只给 tunnel-client 使用。不要把本机回环地址作为公网服务器地址提交。

确认风险提示并创建私人插件，检查工具列表是否有 `set_face`。新建聊天选中它，发送“让一号机害羞一下”，以屏幕实际变化为准。只有可信用户应有此隧道及插件的使用权。

参考 [官方隧道指南](https://developers.openai.com/api/docs/guides/secure-mcp-tunnels) 和 [官方权限说明](https://github.com/openai/tunnel-client/blob/main/docs/permissions.md)。
