'use strict'
const fs = require('node:fs')
const path = require('node:path')

module.exports = function killSource(dir, listeners) {
  const file = name => path.join(dir,name)
  let done=false, next=0
  return async () => {
    if(done || Date.now()<next)return
    if(fs.existsSync(file('kill-one.receipt'))){done=true;return}
    if(!fs.existsSync(file('kill-one.txt')))return
    const line=fs.readFileSync(file('kill-one.txt'),'ascii')
    const m=/^K1 (\d{10}) 19630 806003 (-?\d+) (-?\d+) (-?\d+) END$/.exec(line)
    if(!m)return
    const event=Object.freeze({playerId:19630,monsterId:806003,killedAt:+m[1],mapId:+m[2],
      tileX:+m[3],tileY:+m[4],objectiveId:'forest-kill-one'})
    next=Date.now()+5000
    for(const listener of listeners){
      const result=await listener(event)
      if(result?.status==='OFFLINE'||result?.status==='BAG_FULL')return
      fs.writeFileSync(file('kill-one.receipt'),JSON.stringify({event,result})+'\n',{flag:'wx'})
      done=true
    }
  }
}
