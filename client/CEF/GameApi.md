# CEF 测试服接口

小地图下「选」打开菜单，传送与世界 BOSS 各有独立开关。原版卷轴仍走原交互。客户端按窗口位更新 gameOpen，1 为传送，2 为 BOSS，3 为同时开启。全部关闭再打开会创建新会话。

| JavaScript | 数据来源与限制 |
| --- | --- |
| await Game.local.getPlayerInfo() | 传送面板的本地角色快照。name、level、hp、maxHp、mapId、mapName、tileX、tileY、x、y。最多每 250 毫秒采样，超过 1.5 秒失效 |
| await Game.local.getViewport() | 传送面板的绘图区域宽高 |
| await Game.server.getBossStatus(850022) | BOSS 面板开启时，向测试服查询美兰达。当前只注册这一项只读查询 |
| await Game.server.spawnTestMonster() | 世界 BOSS 面板真实点击后调用。Server1 非副本、角色 test（19630）、麦穗平原（25），每 30 秒至多一只森林泥浆怪（806003）。返回 monsterId、instanceId、tileX、tileY，未确认时不自动重试 |
| await Game.getDestinations() | 17 个构建时校验的地点 |
| await Game.teleport(7) | 传送页真实按钮点击触发，交给原 Lua。dispatched 仅表示已提交，实际结果看游戏提示 |

旧版 getBossStatus、getPlayerInfo、getViewport 保留为别名。local 读取由客户端完成，server 通过已登录角色的游戏连接发出请求。网页不能指定 Lua 函数、脚本或任意地址。

## 通信和状态

客户端 WebUI.dll 在游戏线程上调用原 RequestUrl，使用 IController 的交互消息订阅转发普通消息。SkyRpc.exe 与 WebUI.dll 通过进程专属共享内存传递单个待处理请求。服务端 Other_Main.lua 已加载 BossWatch.lua，脚本用 API_AddLUAReqFunc 注册 SkyRead，由原版 OnRequest 处理并用 API_ResponseWrite 单独回复请求者。

请求为 SkyRead?1=1&2=序号&3=850022。回复为 @SKY1 方法 序号 850022 107 状态 血量 上限 格X 格Y 服务器Unix秒 END。只接收符合当前请求的回复。状态 0 返回 null，1 表示未找到实例，2 表示已读血量，3 另外包含当前格。只有明确读到零血才标记 defeated。出生格 spawnX、spawnY 与当前格 tileX、tileY 分开。当前只支持持有美兰达实例的 Server1 普通场景服，无跨服转发。

面板打开时每次请求完成后间隔两秒再查，关闭停止。客户端等待 2.6 秒，超时显示不可读。服务端按角色每秒最多响应一次，所有玩家共享两秒内的结果。冷启动不创建轮询定时器。旧服热更新后原有定时器只调用空函数，下一次正常重启清除。不读写 SkyBoss.status。

## 验证与回退

运行 node travel.cjs、node travel-test.cjs、node rpc-test.cjs、./multi-test.ps1、./test-rpc.ps1。probeMulti.ps1 用模拟回包校验离屏界面，独立探针可能在退出日志后未结束。真实联机时打开 BOSS 并同时打开普通 NPC 对话，检查血量、坐标、互不抢窗。关闭 BOSS 后检查 Data/WebUI/SkyPanel.log 有无新的 SkyRead 超时。

回退前退出测试客户端。从 beforeRpc 恢复测试客户端根目录 WebUI.dll 及 Data/WebUI 下的 index.html、game.js（备份名 deployed.js）、SkyPanel.exe（旧文件已保留），并把备份 BossWatch.lua 恢复到测试服 Server1/Scp/Lua，正常重启测试服。保留旧缓存。

## 召唤测试
SkySummon 使用方法 2，与只读查询共用请求通道。probeSummon.ps1 模拟点击及回包，不连接游戏服。回退本次变更时用 beforeSummon 中的 WebUI.dll、SkyRpc.exe、index.html、deployed.js（恢复为 game.js）及 BossWatch.lua 覆盖测试副本对应文件，重启测试服以取消新增注册。

## 单次服务端推送测试
成功召唤后由 Server1 定时器在 5 秒后采样一次。仅通知仍在线且在麦穗平原的 test。方法 3 独立于查询和召唤回执，使用单条通知缓冲，不能用于高频事件。整个客户端退出后无法接收，当前只在打开过 BOSS 面板并发起请求后接收。
Game.server.onMonsterSample(callback) 返回取消订阅函数。数据包含 instanceId、monsterId、hp、maxHp。maxHp 为 0 表示无法读取，不等于击杀。probePush.ps1 验证两个窗口关闭后的模拟投递。
联机验证时召唤后立即关闭两个面板，保持在线，检查顶部提示与 SkyPanel.log 中的 SkyPush 实例号是否与 SkySummon 一致。beforePush 保存本次更新前的文件。

## 美兰达订阅样板
世界 BOSS 窗口内调用 const stop = Game.server.subscribeBoss(850022, (data, source) => { /* 更新 UI */ })，结束调用 stop()。source 为 snapshot、push 或 offline，data 可能为 null。快照与推送包含 instanceId。保留原有 getBossStatus 单独查询。
SkyRead 方法 4 订阅并返回快照，方法 5 按角色与序号退订。Server1 的非副本进程每秒最多采样一次，变化时按订阅单独发送。15 秒续订，35 秒过期。未知复活时间不做估算。probeWatch.ps1 使用模拟数据测试，实测对照 SkyPanel.log 中 SkyBoss watch 和 SkyBoss push。
回退使用 beforeSubscribe 中同名文件和 deployed.js（还原为 game.js），重新加载 BossWatch.lua。测试客户端更新时先正常退出。
