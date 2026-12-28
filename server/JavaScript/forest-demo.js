'use strict'
module.exports = game => {
  game.on('monsterKilled', async event => {
    if (event.playerId !== 19630 || event.monsterId !== 806003) return
    const result = await game.giveItem({
      actorId: event.playerId, goodsId: 102, count: 1,
      via: 'bag', grantId: event.objectiveId
    })
    console.log('monsterKilled', event, result)
    return result
  })
}
