# 本机测试服注册
先打开测试数据库，再用 PowerShell 7 运行本目录的 `启动注册服务.ps1`，确认管理员提示。需要安装在 Program Files 下的 Node.js。服务与游戏服分开启动。查看 status.txt 并核对进程和端口。新建 stop.flag 可停止，测试数据库状态文件变更后也会退出。

统一客户端 servers.json 的本地 127.0.0.1 端口 4203 可使用 "registration": true。注册只向 127.0.0.1:14203/register 发送。服务器上的 Node.js 校验字段并按原版客户端的 SHA-1 格式生成摘要，通过子进程标准输入交给 PowerShell 7 的 SqlClient。仅允许经本地共享内存连接并核对测试库进程和数据目录。只创建 GameDBArea 普通账号，进游戏自行建角色。

仅限本机开发。原版使用旧密码摘要，接口为本机 HTTP，使用专用测试密码。不要开放端口或做外网转发。上线前应使用独立低权限数据库身份、HTTPS、独立限流与安全的凭据存储方案。当前服务使用管理员 Windows 身份连接测试库。

检查方式：以管理员身份在本目录用 PowerShell 7 设置 `$env:ISLAND_PWSH=(Get-Process -Id $PID).Path` 后运行 `node server.cjs --check`，预期 checked。随机账号的创建、重名检测、原版登录存储过程均在回滚事务内，可能消耗一个自增编号。
