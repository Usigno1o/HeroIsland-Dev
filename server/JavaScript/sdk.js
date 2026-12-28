'use strict'
const fs=require('node:fs'),path=require('node:path')
const {write,message}=require('./transport')
const events={login:'player.login',logout:'player.logout',map:'player.map',level:'player.level',
 npc:'npc.click',use:'item.useRequested',discard:'item.discardRequested',kill:'monster.kill',revive:'player.revive'}
function validKey(key,max=40){
 if(typeof key!=='string'||key.length>max||!/^[a-z0-9][a-z0-9_-]{0,47}$/.test(key))throw Error('INVALID_KEY')
 return key
}
function store(dir,guard){
 const file=k=>path.join(dir,'state-'+validKey(k,47)+'.json')
 return Object.freeze({
  get(k,fallback=null){
   try{return JSON.parse(fs.readFileSync(file(k),'utf8'))}
   catch(e){if(e.code==='ENOENT')return fallback;throw e}
  },
  set(k,value){
   guard()
   const json=JSON.stringify(value)
   if(!json||Buffer.byteLength(json)>65536)throw Error('INVALID_STATE')
   write(file(k),json)
  }
 })
}
function delivery(call){
 return async g=>{
  const {actorId,goodsId,count,via,grantId}=g
  if(actorId!==19630||goodsId!==102||count!==1||!['mail','bag'].includes(via)||typeof grantId!=='string'||!/^[a-z0-9-]{1,40}$/.test(grantId))throw Error('INVALID_GRANT')
  const {status,values:[before,after]}=await call('give',[actorId,goodsId,count,grantId,via].join(' '))
  return {grantId,via,status,before:before>=0?before:null,after:after>=0?after:null}
 }
}
function sdk(dir,jobs,valid,rpc,give){
 const listeners=new Map(),schedules=new Set(),drops=new Set()
 const guard=()=>{if(!valid())throw Error('INACTIVE_SCRIPT')}
 const state=store(dir,guard)
 const call=async(op,arg,len)=>{
  guard()
  const {status,values}=await rpc(op,arg,valid)
  if(status!=='OK')throw Error(status)
  if(values.length!==len||values.some(x=>x<0))throw Error('BAD_REPLY')
  return values
 }
 function on(name,fn){
  if(!Object.values(events).includes(name)||typeof fn!=='function')throw Error('UNKNOWN_EVENT')
  if(!listeners.has(name))listeners.set(name,[])
  listeners.get(name).push(fn)
 }
 async function poll(){
  const file=path.join(dir,'events.v2')
  if(!fs.existsSync(file))return
  let offset=state.get('internal-cursor',0)
  if(!Number.isSafeInteger(offset)||offset<0||offset>fs.statSync(file).size)throw Error('INVALID_CURSOR')
  const fd=fs.openSync(file,'r'),buf=Buffer.alloc(16384)
  let size
  try{size=fs.readSync(fd,buf,0,buf.length,offset)}finally{fs.closeSync(fd)}
  for(const raw of buf.toString('ascii',0,size).split('\n').slice(0,-1).slice(0,64)){
   const m=/^V2 (\d{10}) ([a-z]+) 19630 (-?\d{1,10}) (-?\d{1,10}) (-?\d{1,10}) END\r?$/.exec(raw)
   if(m&&Object.hasOwn(events,m[2])){
    const event=Object.freeze({eventId:'e'+offset,at:+m[1],type:events[m[2]],actorId:19630,id:+m[3],x:+m[4],y:+m[5]})
    for(const handler of listeners.get(event.type)||[]){
     guard()
     await handler(event)
    }
   }else console.warn('Skipped malformed event',offset)
   offset+=raw.length+1
   state.set('internal-cursor',offset)
  }
 }
 const filtered=name=>(id,fn)=>{
  if(!Number.isSafeInteger(id)||id<=0||typeof fn!=='function')throw Error('INVALID_HANDLER')
  on(name,e=>e.id===id?fn(e):undefined)
 }
 const api={
  player(id){
   if(id!==19630)throw Error('DENIED')
   return Object.freeze({
    async snapshot(){
     const [mapId,x,y,level,hp,maxHp]=await call('player',String(id),6)
     if(hp>maxHp)throw Error('BAD_REPLY')
     return {id,mapId,x,y,level,hp,maxHp}
    },
    async count(goodsId){
     if(goodsId!==102)throw Error('DENIED')
     return (await call('count',id+' '+goodsId,1))[0]
    },
    async message(text){await call('message',id+' '+message(text),0)},
    give(grant){guard();return give({...grant,actorId:id})}
   })
  },
  monster:Object.freeze({
   async spawnNear(actorId,monsterId){
    if(actorId!==19630||monsterId!==806003)throw Error('DENIED')
    const [id,instanceId,x,y]=await call('spawn',actorId+' '+monsterId,4)
    if(id!==monsterId||!instanceId)throw Error('BAD_REPLY')
    return {id,instanceId,x,y}
   }
  }),
  npc:Object.freeze({onClick:filtered('npc.click')}),
  item:Object.freeze({onUseRequest:filtered('item.useRequested')}),
  drop:Object.freeze({
   onKill:filtered('monster.kill'),
   register({key,monsterId,goodsId,via='bag',chance=1}){
    if(typeof key!=='string'||!/^[a-z0-9-]{1,14}$/.test(key)||monsterId!==806003||
       goodsId!==102||!['mail','bag'].includes(via)||!Number.isFinite(chance)||chance<0||chance>1)throw Error('INVALID_DROP')
    if(drops.has(key))throw Error('DUPLICATE_DROP')
    drops.add(key)
    filtered('monster.kill')(monsterId,async e=>{
     // Stable roll for replays. The ledger is authoritative for duplicate grants.
     const roll=require('node:crypto').createHash('sha256').update(key+'-'+e.eventId).digest().readUInt32BE()/4294967296
     if(roll>=chance||Math.abs(Date.now()/1000-e.at)>30)return
     const result=await api.player(e.actorId).give({goodsId,count:1,via,grantId:'drop-'+key+'-'+e.eventId})
     console.log('drop',e.eventId,result.status)
    })
   }
  }),
  state:Object.freeze({
   get:(key,fallback)=>state.get('user-'+validKey(key),fallback),
   set:(key,value)=>state.set('user-'+validKey(key),value)
  }),
  daily(key,time,fn){
   validKey(key)
   if(schedules.has(key)||typeof time!=='string'||!/^([01]\d|2[0-3]):[0-5]\d$/.test(time)||typeof fn!=='function')throw Error('INVALID_SCHEDULE')
   schedules.add(key)
   jobs.push({ms:1000,next:0,fn:async now=>{
    const d=new Date(now),date=d.getFullYear()*10000+(d.getMonth()+1)*100+d.getDate()
    const k='daily-'+key
    if(d.toTimeString().slice(0,5)!==time||state.get(k,0)>=date)return
    state.set(k,date)
    await fn(date)
   }})
  }
 }
 return {api,on,start(){if(listeners.size)jobs.unshift({ms:500,next:0,fn:poll})}}
}
module.exports={sdk,delivery}
