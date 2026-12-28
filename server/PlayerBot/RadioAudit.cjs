const fs=require('node:fs'),assert=require('node:assert/strict')
process.chdir(__dirname)
const state=JSON.parse(fs.readFileSync('AI/status.json')),g=state.game
assert.equal(state.link.state,'online')
assert.ok(Date.now()-Date.parse(state.at)<10000)
const team=new Map(),events=[],calls=new Map(),phases={},stats={}
function count(k){stats[k]=(stats[k]||0)+1}
for(const b of g.bots){
 phases[b.phase]=(phases[b.phase]||0)+1
 const base='../server/Server1/PlayerBot'+(b.slot===1?'':b.slot)
 const cfg=fs.readFileSync(base+'.profile.ini','utf8')
 team.set(b.id,+/^camp=(\d+)/m.exec(cfg)[1])
 const f=base.replace('/PlayerBot','/Log/PlayerBot')+'.txt'
 if(!fs.existsSync(f))continue
 let map=0
 for(const line of fs.readFileSync(f,'utf8').split(/\r?\n/)){
  if(!line.startsWith(g.pid+' '))continue
  if(line.includes(' actor ')&&line.includes(' uid=')&&line.includes(' map='))map=+line.match(/ map=(\d+)/)[1]
  if(line.includes(" key=")&&line.includes(" skill="))events.push({kind:"cast",id:b.id})
  const kind=line.match(/^\d+ (radio sent|remote \w+|aid \w+|actor|pvp death|life detached|life transfer|life export rejected|life final save failed) /)?.[1]
  if(!kind)continue
  const e=Object.fromEntries([...line.matchAll(/(\w+)=(-?\d+)/g)].map(x=>[x[1],+x[2]]))
  count(kind)
  if(kind==='aid call')calls.set(e.serial,{...e,members:new Set()})
  if(kind==='remote depart')assert.match(cfg,/^personality=fighter\r?$/m)
  events.push({...e,kind,id:b.id,slot:b.slot,location:map})
 }
}
const trips=[],radio=[],pending=new Map()
for(const e of events){
 const c=calls.get(e.serial)
 if(e.kind==='cast'&&pending.get(e.id)?.arrived&&!pending.get(e.id).ended)pending.get(e.id).casts++
 if(e.kind==='actor'&&pending.has(e.id)){
  const t=pending.get(e.id)
  if(e.location===t.to)t.entered=true
  if(e.location===t.from&&t.entered){t.returned=true;pending.delete(e.id)}
 }
 if(e.kind==='radio sent'){
  assert.equal(e.side,c.side);assert.equal(e.wrong,0);assert.equal(e.ok,1)
  radio.push({serial:e.serial,side:e.side,local:e.local,remote:e.remote,wrong:e.wrong})
 }
 if(e.kind==='aid accept'){
  assert.equal(team.get(e.id),c.side);assert.equal(team.get(c.enemy),1-c.side)
  assert.ok(!c.members.has(e.id));c.members.add(e.id);assert.ok(c.members.size<=3)
 }
 if(e.kind==='remote depart'){
  assert.equal(e.from,e.location);assert.notEqual(e.from,e.to);assert.equal(e.to,c.map)
  assert.equal(e.enemy,c.enemy);assert.equal(e.side,c.side);assert.ok(e.level>=e.callerLevel)
  assert.ok(!c.trip)
  trips.push(c.trip={serial:e.serial,slot:e.slot,from:e.from,to:e.to,levels:[e.level,e.callerLevel],entered:false,arrived:false,attacks:0,casts:0,ended:false,returned:false})
  pending.set(e.id,c.trip)
 }
 if(c?.trip?.slot===e.slot){
  if(e.kind==='remote end')c.trip.ended=true
  if(e.kind==='remote arrived'){assert.equal(e.location,e.to??c.map);c.trip.arrived=true}
  if(e.kind==='aid attack'){assert.ok(c.trip.arrived);assert.equal(e.enemy,c.enemy);c.trip.attacks++}
 }
}
console.log(JSON.stringify({pid:g.pid,errors:g.errors,phases,stats,radio,trips},null,1))
