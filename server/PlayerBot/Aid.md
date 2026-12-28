# 阵营求援与换区

本地测试插件从 PlayerBot*.profile.ini 读取偏好。编辑 personalities.cjs 的 aid，数组内依次为发起求援概率（0–100）和响应半径（0–48 格）。单体覆盖可在 config.local.json 的 overrides 对应角色内加 "aidChance": 80, "aidRadius": 28。运行 node manager.test.cjs 校验，再从仓库根目录运行 npm run build:bots 并按根目录说明部署，Bot 下次上线读取。手改 INI 会被重新生成的配置覆盖。

开启野外 PvP 后，练级时连续两次被同一敌对角色在同图击杀，间隔小于 10 分钟，第二次按概率求援。其他击杀者、怪物、未知死因会打断计数。求援冷却 90 秒，同图同阵营同目标合并，重复请求方改换地点。连续第三次及以后直接换区。仇恨记录、危险地点与求援均驻留游戏服内存，不写角色存档。

每条请求最多 3 名同阵营 Bot 响应，包含至多 1 名跨图援军，全局最多 24 条同时有效。普通请求最长 25 秒，跨图支援最长 60 秒。血量低于 45% 不接单，接近后按原战斗策略处理。援军可撤退。服务端同步发送限频本国通知，详见 [Radio.md](Radio.md)。普通野外重新规划练级区，15 分钟内避开死亡点周围 60 格。矿井测试模式在同层另选地点，避开 12 格。

AI Server 在线时运行 node AidAudit.cjs，按当前游戏服进程核对矿井测试日志。attack 表示向指定敌人发出普攻或单体技能，不等于造成伤害。movedAndAttacked 按请求和援军角色去重。测试结束后关掉 PlayerBot.reserve、PlayerBot.mine 与 PlayerBot.pvp 开关。
