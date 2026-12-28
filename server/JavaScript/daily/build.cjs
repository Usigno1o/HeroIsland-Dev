'use strict'
const fs=require('node:fs'),path=require('node:path')
const {registry,nativeTracking}=require('./registry')
const adapter=fs.readFileSync(path.join(__dirname,'adapter.lua'),'utf8')
function compile(list){
 const rows=[],chunks=['local tasks={}']
 for(const q of list){
  rows.push([q.nativeId,q.name,q.prefix,0,0,1,255,q.npc,q.npc,''].join(','))
  const label={daily:'每日零点',weekly:'每周一零点',monthly:'每月一日零点'}[q.period]
  const vars={JSID:q.id,ID:q.nativeId,PLAYER:q.actor,NPC:q.npc,MOB:q.monster,GOAL:q.goal,
   ITEM:q.item,QTY:q.quantity,DAYKEY:q.dayKey,NAME:q.name,AREA:q.area,TARGET:q.hunt.name,
   CONTACT:q.turnIn.name,REWARD:q.itemName,PERIOD:q.period,RESET:label,CHANNEL:q.channel,
   SCALE:q.scale,ENABLED:q.enabled}
  chunks.push('do',...Object.entries(vars).map(([k,v])=>'local '+k+'='+JSON.stringify(v)),
   nativeTracking(q),adapter.replaceAll('JsForest_',q.prefix+'_'),
   'tasks['+q.nativeId+']='+q.prefix+'_Tick','end')
 }
 chunks.push('return tasks')
 return {rows:rows.join('\r\n'),lua:chunks.join('\n')+'\n'}
}
module.exports={compile}
if(require.main===module){
 const r=registry()
 require('./definitions')({quest:r})
 const base=new TextDecoder('gbk').decode(fs.readFileSync(path.join(__dirname,'base/Task.csv')))
 const ids=new Set(base.split(/\r?\n/).map(s=>Number(s.split(',')[0])))
 for(const q of r.list)if([q.nativeId,q.dayKey,q.id].some(k=>ids.has(k))||base.toLowerCase().includes(','+q.prefix.toLowerCase()+','))throw Error('native conflict '+q.id)
 const {rows,lua}=compile(r.list)
 for(const [name,data] of Object.entries({'row.txt':rows,'config.txt':lua,'quests.json':JSON.stringify(r.list,null,2)}))
  fs.writeFileSync(path.join(__dirname,'out',name),data)
}
