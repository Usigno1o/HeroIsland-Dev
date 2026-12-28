'use strict'
const fs = require('node:fs')
const path = require('node:path')
const {randomInt} = require('node:crypto')
const {setTimeout: sleep} = require('node:timers/promises')

// Test server only. No client RPC and no automatic retry on an uncertain result.
function createItems(dir) {
  const file = name => path.join(dir, 'item-' + name)
  return async function giveItem({actorId, goodsId, count, via, grantId}) {
    if (actorId !== 19630 || goodsId !== 102 || count !== 1 ||
        !['mail','bag'].includes(via) || typeof grantId !== 'string' ||
        !/^[a-z0-9-]{1,40}$/.test(grantId)) throw Error('INVALID_GRANT')
    const lock = file('lock')
    try {fs.closeSync(fs.openSync(lock, 'wx'))}
    catch(e) {if(e.code==='EEXIST')throw Error('BUSY');throw e}
    const seq=randomInt(1,2147483647)
    const ref=[grantId,via,actorId,goodsId,count].join(' ')
    try {
      const stamp=Math.floor(Date.now()/1000)
      fs.writeFileSync(file('tmp'),'G1 '+seq+' '+stamp+' '+ref+' END')
      fs.renameSync(file('tmp'),file('request.txt'))
      for(let i=0;i<50;i++){
        await sleep(120)
        let raw
        try {raw=fs.readFileSync(file('response.txt'),'ascii')}
        catch(e){if(['ENOENT','EBUSY','EPERM'].includes(e.code))continue;throw e}
        const prefix='G1 '+seq+' '+ref+' '
        if(!raw.startsWith(prefix))continue
        const match=/^([A-Z_]+) (-?\d+) (-?\d+) END$/.exec(raw.slice(prefix.length))
        if(!match)continue
        const [,status,before,after]=match
        return {grantId,via,status,before:+before<0?null:+before,after:+after<0?null:+after}
      }
      return {grantId,via,status:'UNCONFIRMED'}
    } finally {
      fs.rmSync(file('request.txt'),{force:true})
      fs.unlinkSync(lock)
    }
  }
}
const giveItem=createItems(path.join(__dirname,'run'))
module.exports={createItems,giveItem}
if(require.main===module){
  const via=process.argv[2]
  giveItem({actorId:19630,goodsId:102,count:1,via,grantId:'demo-'+via})
    .then(result=>console.log(result))
    .catch(e=>{console.error(e.message);process.exitCode=1})
}
