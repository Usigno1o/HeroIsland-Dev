# 测试服 JavaScript 样板

新版入口见 [服务端开发指南](SDK.md)。原版 Lua 继续运行。Node.js 是单独的本地进程，只有 Server1 的 BossWatch.lua 引入 JavaScript/Bridge.lua。Main.lua 和 Act/UseLiBaoItem.lua 增加测试角色事件通知，BossWatch.lua 公开原有的受限刷怪函数。

## 运行

先启动测试服，使用装有 Node.js 24 的 PowerShell 在本目录运行 ./Start.ps1。请只启动一份。当前测试服进程退出后 Node 自动结束，下次开服需重新运行 Start.ps1。服务会检查对应进程的存活状态，不依赖游戏客户端。运行中可用 New-Item -ItemType File -Path ./run/stop 请求退出，下一次检查时生效。

查看 run/runtime.log、run/stderr.log 和可能出现的 run/error.log。v2-request.txt 与 v2-response.txt 是新版通信数据，旧 request.txt 与 response.txt 用于兼容旧样板，包含请求编号、时间、实例号及标签确认位。不要手动编辑。标签超过 10 秒未续期会消失，原有面板仍可读取血量。

## 新脚本

把受信任的 CommonJS 脚本放入 server 目录，参考 miranda.js。每个文件导出一个同步注册函数。文件保存后服务会重新注册所有脚本，重置内存状态。注册失败会保留上一套任务。脚本拥有本机 Node 进程权限，不能加载玩家上传的代码。

- game.every(seconds, fn) 按间隔秒数调度，首次立即执行，最少 2 秒。当前任务串行运行，避免阻塞或耗时任务。
- await game.getBossStatus(850022) 通过本机文件交换请求真实快照。只开放镜月地下城一层的美兰达。
- game.on('bossChanged', fn) 在首次读取和后续状态变化时触发。变化由 JS 比较采样结果得出，可能漏过两次采样之间的短暂变化。
- game.setBossLabel(boss, text) 使用当前快照设置短标签，最多 12 个 UTF-8 字节。下一次读取时一并提交，按实例号匹配。当前只有一处标签，若多个脚本设置则最后一次生效。

样板每 3 秒读取一次。血量与位置仍以游戏服为准，标签可能稍晚更新。新增同类规则只改 JS。新的引擎能力需要单独扩展白名单。此通道适用于低频测试，不适合战斗逐帧逻辑或要求可靠交付的交易。

## 两种物品发放测试

仅 Server1 非副本、在线角色 test（19630）、一瓶小型生命药水（102）。不对客户端开放。启动服务或加载脚本不会发奖。在已注册的服务端回调中调用以下接口。

```js
const result = await game.giveItem({
  actorId: 19630, goodsId: 102, count: 1,
  via: 'bag', grantId: 'demo-bag'
})
```

via 可选 bag 或 mail。grantId 是同一笔奖励的固定编号，限 1 到 40 个小写字母、数字或连字符。重试或改投时沿用编号，不要用时间戳生成新编号。

在本目录执行 node items.js bag 或 node items.js mail 会尝试真实发放，分别使用 demo-bag 和 demo-mail 两个编号，各一瓶。两种方式均要求角色在线。运行 ./test-items.ps1 只用隔离目录和模拟的游戏接口，不会真实发放。

- BAG_VERIFIED 表示新增返回值和背包数量差都正确。BAG_FULL 表示没有空间，没有发放，也不会自动转邮件。
- MAIL_ACCEPTED 表示游戏邮件接口返回成功，到账、领取仍需另行核实。
- OFFLINE、DENIED、BUSY 表示本次未发放。DUPLICATE 表示该编号已有记录，不能据此认定上次已到账。
- MAIL_REJECTED、UNCONFIRMED 或 LEDGER_ERROR 需要检查 run/item-ledger.txt 和实际库存或邮件，禁止自动换号补发。调用前写 CLAIM，结果不明时保留该编号。请保留账本，不要以空文件覆盖。进程异常退出后确认没有其他发奖操作再检查 run/item-lock。

本地文件账本用于单机测试，不能和游戏数据库一起原子提交。仅允许受信任的管理人员写入 JavaScript 目录。

## 检查

在本目录运行 node test.cjs 做离线测试。等级上限工作区/CEF测试 下的 test-rpc.ps1 验证标签过期和旧接口，probeNode.ps1 验证离屏显示。联机时打开「选」里的世界 BOSS 面板，验证美兰达的状态标签。
