// 示例玩法只使用 JS。引擎负责提供真实快照，界面负责显示短标签。
module.exports = game => {
  const bossId = 850022
  game.on('bossChanged', boss => {
    if (boss.id !== bossId) return
    const label = boss.status === 'absent' ? '未刷新'
      : boss.status === 'defeated' ? '已击败'
      : boss.status !== 'alive' ? '待确认'
      : boss.hp === boss.maxHp ? '满血'
      : boss.hp <= boss.maxHp * 0.3 ? '低血量' : '已受伤'
    game.setBossLabel(boss, label)
  })

  game.every(3, async () => {
    await game.getBossStatus(bossId)
  })
}
