'use strict'
// Passive test only. Do not issue rewards or send messages on startup.
 /** @param {import('../game').Game} game */
module.exports = game => {
  for (const name of ['player.login','player.logout','player.map','player.level','player.revive',
                      'monster.kill','npc.click','item.useRequested','item.discardRequested']) {
    game.on(name, event => {
      game.state.set('last-'+name.replace('.', '-').toLowerCase(), event)
    })
  }
}
