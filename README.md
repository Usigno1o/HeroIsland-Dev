# 英雄岛开发

这是用于继续开发的源码仓库。可独立运行 Node.js 测试、生成 Bot 配置。完整游戏、原版引擎 SDK、第三方编译依赖、数据库、账号映射与部署包留在本机。

## 从这里开始

目前是全AI开发，请注意。

使用 Node.js 20 或更新版本。以下命令只使用 Node.js 内置模块，不需要安装依赖、开游戏或连接数据库。

```sh
npm test
npm run build:bots
```

| 想改的功能 | 入口 |
| --- | --- |
| Bot 数量、默认装备、英雄和单独例外 | [config.json](server/PlayerBot/config.json) |
| 性格、反应概率、活动权重 | [personalities.cjs](server/PlayerBot/personalities.cjs) |
| 分批初始化、兼容老角色 | [bots.cjs](server/PlayerBot/bots.cjs)、[batch.cjs](server/PlayerBot/batch.cjs) |
| 战斗、移动与行为调度 | [PlayerBot 原生插件](server/PlayerBot)、[独立 AI 服务](server/PlayerBot/AI) |
| 服务器新玩法 | [JavaScript 模块](server/JavaScript/server)、[SDK](server/JavaScript/SDK.md)、[任务定义](server/JavaScript/daily/definitions.js) |
| 注册、启动器和游戏内界面 | [注册服务](server/Registration)、[Launcher](client/Launcher)、[CEF](client/CEF) |
| 美术资源工具 | [ResourceStudio](tools/ResourceStudio) |

## Bot 配置

个人设置请复制 config.json 为同目录的 config.local.json，再修改副本。生成器优先读取本地文件，二者不会合并。共享改动直接修改 config.json。初始示例对应 200 个槽位，1–5 号仍用旧角色迁移参数，6 号提供新角色模板。7、21、101 是原测试服的三批起点，每批重新轮换性格和坐标。101 起默认帝国。修改 count 可以调整生成数量。

例如仅修改第 18 号的配置，把 overrides 改成下列内容。

```json
{
  "18": { "personality": "merchant", "behavior": "auto", "huntRadius": 12 }
}
```

运行 `npm run build:bots` 后到 `dist/<数量>-<摘要>/server/Server1/` 查看 INI。内容改变时生成新目录，减少数量不会删除旧目录。只在备份、停服并核对目标名单后，按需部署匹配槽位的配置。生成器不改运行中的服务器、不创建账号、不写名单、不修改现有角色存档。真正调整在线人数还要在测试环境维护注册记录、上线指令和名单。initial 中的等级、坐标供角色创建使用，enabled 供管理脚本使用，单独复制 INI 不会更新这些属性。

## Git 和部署边界

- 使用 Git 推送本仓库。不要把上级目录、更新内容或含有本机 dist 的文件夹手动拖到网页。新增文件先用 `git status --ignored` 核对，默认只收录源码、文档与指定的示例配置。个人密钥和配置放在 local/，不要把敏感信息写入源码。
- 保留原项目的兼容逻辑与测试常量。注册、角色登记、原生插件和游戏内集成依赖本机原有目录、数据库和编译工具。原生构建脚本按原工程目录工作，不能从空仓库直接构建完整游戏。开发版 batch.cjs 只提供离线分组算法，原服批量注册和管理脚本仍用部署版。
- npm test 覆盖离线配置、消息解析、事件和任务规则，生成 Lua 测试文件但不执行游戏引擎。测试产物在 dist/tests 下。真实登录、角色创建、交易和游戏内表现仍需测试服验证。
- 建议先使用私有仓库，公开前确认原项目代码、接口及相关素材的发布权限。
