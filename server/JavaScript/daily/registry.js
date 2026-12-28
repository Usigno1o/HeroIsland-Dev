'use strict'
const fs=require('node:fs'),path=require('node:path')
const {write}=require('../transport')
const bands={daily:91,weekly:92,monthly:93}
function periodKey(day,period){
 const y=Math.floor(day/10000),m=Math.floor(day/100)%100,d=day%100
 const date=new Date(Date.UTC(y,m-1,d))
 if(y<2000||y>2146||date.getUTCMonth()+1!==m||date.getUTCDate()!==d)throw Error('invalid date')
 if(period==='weekly')return Math.floor((date.getTime()/86400000+3)/7)
 return period==='monthly'?Math.floor(day/100):day
}
function valid(value,max,min=1){
 if(!Number.isSafeInteger(value)||value<min||value>max)throw Error('quest number out of range: '+value)
}
function text(value,max){
 if(typeof value!=='string'||!value.trim()||/[\x00-\x1f<>&,"\\]/.test(value)||value.replace(/[^\x00-\x7f]/g,'xx').length>max)throw Error('invalid quest text: '+value)
}
function define(config){
 const q=structuredClone(config)
 valid(q.id,93999,91000);valid(q.nativeId,3000);valid(q.dayKey,32700,3001)
 if(bands[q.period]!==Math.floor(q.id/1000)||q.actor!==19630||typeof q.enabled!=='boolean'||
    typeof q.prefix!=='string'||!/^Js[A-Za-z0-9]{1,16}$/.test(q.prefix))throw Error('invalid quest identity')
 if(q.id===91001&&(q.nativeId!==2901||q.dayKey!==29101||q.prefix!=='JsForest'||q.goal>9))throw Error('legacy save mismatch')
 valid(q.monster,2147483647);valid(q.goal,99);valid(q.item,2147483647);valid(q.quantity,99)
 text(q.name,40);text(q.short,12);text(q.area,24);text(q.itemName,32)
 for(const r of [q.hunt,q.turnIn]){
  valid(r.map,65535);valid(r.x,65535,0);valid(r.y,65535,0)
  valid(r.npc,2147483647,r===q.hunt?0:1);text(r.name,28);text(r.link,40)
  Object.freeze(r)
 }
 q.npc=q.turnIn.npc
 q.channel=q.id===91001?'quest':'quest-'+q.id+'-'+q.actor
 q.scale=q.id===91001?10:100
 return Object.freeze(q)
}
function decide(q,line,now=new Date()){
 const m=/^Q1 (\d+) (\d+) (\d{8}) (\d+) (\d+) (\d+) END$/.exec(line)
 if(!m)return null
 const [,id,actor,day,monster,count,lastClaim]=m.map(Number)
 if(id!==q.id||actor!==q.actor||day!==now.getFullYear()*10000+(now.getMonth()+1)*100+now.getDate()||
    monster!==q.monster||count>q.goal)return null
 try{if(lastClaim&&periodKey(lastClaim,q.period)>=periodKey(day,q.period))return null}catch{return null}
 return {count,ready:count===q.goal,day,actor,id}
}
function serve(q,dir,now){
 const file=s=>path.join(dir,q.channel+'-'+s+'.txt')
 if(!fs.existsSync(file('request')))return
 const line=fs.readFileSync(file('request'),'ascii'),state=decide(q,line,now)
 if(!state)return
 const result=[line.slice(0,-4),state.ready?q.item:0,state.ready?q.quantity:0,'END'].join(' ')
 if(fs.existsSync(file('result'))&&fs.readFileSync(file('result'),'ascii')===result)return
 write(file('result'),result)
}
function registry(){
 const list=[],used=new Set()
 function register(config){
  const q=define(config)
  const keys=[q.id,q.nativeId,q.dayKey,q.prefix.toLowerCase()]
  if(keys.some(k=>used.has(k)))throw Error('duplicate quest mapping '+q.id)
  tracking(q,q.goal,true)
  keys.forEach(k=>used.add(k))
  list.push(q)
 }
 return {register,list}
}

function tracking(quest,n,ready){
  if(!Number.isInteger(n)||n<0||n>quest.goal||(ready&&n!==quest.goal))throw Error('bad progress')
  const done=n===quest.goal, r=done?quest.turnIn:quest.hunt
  const count=quest.hunt.name+' '+n+'/'+quest.goal
  const hint=ready?'找'+quest.turnIn.name+'交付':done?'等待结算确认':'前往'+quest.area
  const status=ready?2:1
  // Native list: title at 50, [details] after title + 5, track at 175.
  const rowName=quest.short+' '+n+'/'+quest.goal
  if(Buffer.byteLength(rowName.replace(/[^\x00-\x7F]/g,'xx'))*6+55+36>=175)throw Error('task title overlaps tracker')
  const title='<Task NPCName="'+r.name+'" NpcID="'+r.npc+'" NPCPos="'+[r.map,r.x,r.y].join(',')+'" condition="0" FinishNum="1" IsFinish="'+status+'">'+rowName+'</Task>'
  const link='<a color="255,0,255" vcolor="255,255,255" rcolor="255,255,255" npcid="'+r.npc+'" mapid="'+r.map+'" x="'+r.x+'" y="'+r.y+'" underline="1">'+r.link+'</a>'
  return {title,link,status,lead:count+','+hint,objective:'<text>'+count+'　'+hint+'</text><br>'}
}
function nativeTracking(quest){
  const rows=[]
  for(let n=0;n<=quest.goal+1;n++){
    const t=tracking(quest,Math.min(n,quest.goal),n>quest.goal)
    rows.push('['+n+']={'+Object.entries(t).map(([k,v])=>k+'='+JSON.stringify(v)).join(',')+'}')
  }
  return 'local TRACK={\n'+rows.join(',\n')+'\n}\n'
}
module.exports={registry,decide,serve,periodKey,tracking,nativeTracking}
