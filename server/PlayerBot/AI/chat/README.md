# 测试服私聊

启动 AI/server.cjs 会带起一个共享 Python 进程，关闭 AI 时一起退出。仅处理同一场景服在线角色的普通文字私聊，支持跨地图。原版中心服负责投递。Bot 不主动给玩家发信，自动忽略自己和其他 Bot。角色每 2.5 秒最多接收一条新请求，同时只处理一条。超时、对方离线或切图时可丢弃，不会排队重发。

## 修改话术

编辑 corpus.json 后重新启动 AI Server。concepts 扩展近义表达，examples 提供检索例句，states 是实时活动描述，profiles 的四项依次对应问候、组队、交易、求援。新意图还需在 whisper.py 中添加回复规则。模式由游戏服当场读取，包含练级、补给、闲逛、休息、摆摊、赶路、交战、死亡和支援。聊天不执行组队、交易、求援或指令。没有长期对话记忆。

Python 使用手工概念词和中文双字特征的余弦相似度，低于阈值就请对方换个说法。没有训练模型或外部 API。游戏文本按 GBK 编解码。Node 通过本机回环转发，Python 仅接收请求标识、性格、活动、地图、等级和文本。聊天模块不保存玩家私聊正文。AI/status.json 的 chat 字段记录可用状态与计数，replies 是发回游戏服的数量，最终送达仍以接收方验证为准。

## 环境与验证

使用独立 Python 3.11 以上。优先使用 BOT_PYTHON 指定的解释器，其次使用 Windows 当前用户默认目录安装的 Python 3.15，最后查找 PATH 中的 python。重启 AI Server 后查看 AI/status.json 的 chat.ready 和 chat.python 确认实际版本。在此目录运行 python -B test_chat.py 及 node test_bridge.cjs 可验证回复和通信。

测试标记 PlayerBot.whisper-test 和 PlayerBot.whisper-probe 仅供本地联调。前者存在时，后者写入两个整数，第一项 3 或 4，第二项 1 或 2。由 PlayerBot2 分别向指定 Bot 发送问候或组队询问，接收端记录测试回复。正式运行不放标记。本次测试标记已撤，三名测试角色已下线。
