const fs=require('fs'),path=require('path')
process.chdir(__dirname)
const root='../server/Server1/',status=JSON.parse(fs.readFileSync('AI/status.json','utf8')),g=status.game
if(!g||status.link.state!=='online'||Date.now()-Date.parse(status.at)>10000)throw Error('stale telemetry')
const census={},n={},actions={},hot={},events={},camp=new Map(),ready=new Set(),exposed=new Set()
const count=(obj,k)=>obj[k]=(obj[k]||0)+1
const rows=fs.readFileSync(root+'PlayerBot.roster','utf8').trim().split(/\r?\n/).map(x=>x.split(/\s+/).map(Number))
const name=i=>i===1?'PlayerBot':'PlayerBot'+i
for(const [i,id] of rows)camp.set(id,+/^camp=(\d+)/m.exec(fs.readFileSync(root+name(i)+'.profile.ini','utf8'))[1])
for(const b of g.bots){
 count(census,[b.phase,b.map,camp.get(b.id),b.level].join('/'))
 if(b.phase!=='online')continue
 const f=fs.openSync(root+'Log/'+name(b.slot)+'.txt','r'),len=fs.fstatSync(f).size,buf=Buffer.alloc(Math.min(len,512*1024))
 fs.readSync(f,buf,0,buf.length,len-buf.length);fs.closeSync(f)
 let active=false,dead=false,saved=false
 for(const l of buf.toString().split('\n')){
  if(!l.startsWith(g.pid+' '))continue
  let m
  if((m=l.match(/pvp ready side=(\d+)/))&&+m[1]===camp.get(b.id))ready.add(b.id)
  if((m=l.match(/pvp (target|incoming).*?enemy=(\d+)/))){
   if(camp.get(+m[2])!==1-camp.get(b.id))count(events,'bad')
   count(events,m[1]);exposed.add(b.id)
  }
  if((m=l.match(/pvp (death|revived)/)))count(events,m[1])
  if((m=l.match(/duel decide .*?action=(\w+)/))){count(actions,m[1]);active=true}
    if(l.includes("pvp death"))dead=true
  if(l.includes("life save acknowledged")&&!saved){saved=true;count(events,"savedBots")}
  if(dead&&l.includes("life save acknowledged")){dead=false;count(events,"saveAfterDeath")}
  if(/life autosave failed|life final save failed|life export rejected|save error|actor gone|overflow dropped/.test(l))count(events,'errors')
 }
 if(active&&b.hp>0&&b.target)count(hot,[Math.round(b.x/10)*10,Math.round(b.y/10)*10].join(','))
}
console.log({at:status.at,seq:g.seq,census,ready:ready.size,contacts:exposed.size,events,actions,hot:Object.entries(hot).sort((a,b)=>b[1]-a[1]).slice(0,4),maxUs:g.maxUs,maxGapMs:g.maxGapMs,errors:g.errors,rss:g.rssMiB})
