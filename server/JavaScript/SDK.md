# Server1 本地测试开发指南

适用本地实测 Server1，普通地图，角色 test（19630）。改过的 Lua 在下次启动测试游戏服时加载。服务就绪后按 README.md 启动单份 Node。仅 server 目录下的 JS 插件支持自动重载。改动核心模块需重新启动 Node。不要让客户端直接传入脚本、路径、调用名或发奖参数。

## 编写插件

在 server 目录放置 CommonJS 文件。编辑器通过 game.d.ts 补全。当前新增的 observe.js 只保存每种事件的最后一条，未配置自动刷怪或奖励。下面的示例未启用。

```js
/** @param {import('../game').Game} game */
module.exports = game => {
  game.npc.onClick(11821, async event => {
    const p = game.player(event.actorId)
    const s = await p.snapshot()
    await p.message('当前生命 '+s.hp+'/'+s.maxHp)
  })
  game.item.onUseRequest(88867, e => game.state.set('last-gift', e))
  game.daily('evening','20:00',async () => {
    const p = game.player(19630)
    if ((await p.snapshot()).mapId === 25) {
      await game.monster.spawnNear(19630,806003)
    }
  })
  game.drop.register({key:'mud',monsterId:806003,goodsId:102,chance:0.25,via:'bag'})
}
```

## 接口范围

| 入口 | 当前能力 |
|---|---|
| player(19630) | snapshot 查地图、格子、经验等级、生命。count(102) 查背包数量。message 发送不超过 120 字节的 GBK 文本 |
| player(19630).give | 参数含 goodsId 102、count 1、via bag 或 mail、grantId。编号在两种渠道间唯一，仅小写英文、数字和连字符，最长 40 字符。回执见 README.md |
| monster.spawnNear | 固定 806003，复用原版测试入口地图 25、死亡检查、附近空格和 30 秒冷却 |
| getBossStatus / setBossLabel | 美兰达 850022，标签绑定实例，沿用 bossChanged 回调 |
| on / npc.onClick | player.login、player.logout、player.map、player.level、player.revive、npc.click。登录退出 id 是原始类型，含切图。NPC 仅 On_ClickNewNPC，保留原对话 |
| item.onUseRequest / on | item.useRequested 仅来自 TML_UseGoods 礼包，item.discardRequested 是丢弃请求。两者都在原逻辑之前，不能据此扣物、领奖或判定成功 |
| drop.onKill / drop.register | monster.kill 是测试角色亲自击杀森林泥浆怪。附加奖励按事件编号稳定抽取，30 秒内尝试一次，使用同一发奖账本。背包满不补发。没有改地面掉落表。旧 monsterKilled 仍是一次性目标 |
| state.get / state.set | 每个键单独保存 JSON，最多 64 KiB，键使用小写英数、下划线、连字符，首位为英数，最长 40。多个插件共享命名空间 |
| daily / every | 本地时间 HH:mm，当分钟先记日期再执行，重载不重复，停服错过不补。every 从 2 秒起，长耗时回调会延迟后续调度 |

## 协议与故障排查

transport.js 串行发送 V2 请求，Gateway.lua 按名单分派，响应对应序号和动作。等待超时为 UNCONFIRMED，不能据此推断失败或换号重发。旧 JS1、G1 仍可读取，K1 和 Q1 继续服务独立样板。V2 走本机文件和秒级定时器，不适合战斗逐帧控制。

run/events.v2 按行追加，state-internal-cursor.json 保存字节位置。handler 完成后推进，抛错会在下轮重试并阻塞后续事件，检查 runtime.log。回调可能重放，使用 eventId 去重。不要单独截断日志或删除游标。当前为单实例本地文件，不提供跨进程事务和自动归档。

## 验证和检索

- node catalog.cjs 扫描本地实测 server 下 Lua、CFG、SCP，含 JavaScript 的 5 个运行脚本，排除测试夹具和备份。另查工具及教程的 Lua、Lua2 与 ScriptEngine。catalog.md 供搜索，catalog.json 记录声明和例子。静态匹配可能漏掉动态调用。
- node test.cjs、./test-sdk.ps1、./test-items.ps1 和 ./daily/check.ps1 使用离线测试数据。测试用真实 LuaLib.dll，游戏对象为模拟实现。
- 联机验收先看 runtime.log、daily.log 和 run/state-user-last-*.json。核对登录、换图、贝安交互、击杀和 BOSS 标签。除非主动配置，不会运行上面的活动和掉落示例。
- 本次修改前文件在 backup-sdk- 开头的目录。恢复时核对文件版本，保留 run 里的账本和进度。

## 周期击杀任务

通过 game.quest.register 配置，见 [任务开发说明](daily/README.md) 和 [森林泥浆怪配置](daily/definitions.js)。
