'use strict'
/** @param {import('../game').Game} game */
module.exports = game => {
  const file=require.resolve('../daily/definitions')
  delete require.cache[file]
  require(file)(game)
}
