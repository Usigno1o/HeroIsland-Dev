const fs=require('node:fs'), assert=require('node:assert/strict')
process.chdir(__dirname)
const root='../server/Server1/',state=JSON.parse(fs.readFileSync('AI/status.json')),g=state.game
assert.equal(state.link.state,'online')
assert.ok(Date.now()-Date.parse(state.at)<10000)
const calls=new Map(),events=[],counts={},last=[],teams=new Map(),phases={}
const inc=(o,k)=>o[k]=(o[k]||0)+1
for(const b of g.bots){
 inc(phases,b.phase)
 const name='PlayerBot'+(b.slot===1?'':b.slot)
 const side=+(/^camp=(\d+)/m.exec(fs.readFileSync(root+name+'.profile.ini','utf8'))[1])
 teams.set(b.id,side)
 const path=root+'Log/'+name+'.txt'
 if(!fs.existsSync(path))continue
 let killer=0,streak=0
 for(const line of fs.readFileSync(path,'utf8').split(/\r?\n/)){
  if(!line.startsWith(g.pid+' '))continue
  if(line.includes('pvp ready ')){killer=streak=0;continue}
  const d=line.match(/pvp death killer=(-?\d+)/)
  if(d){inc(counts,'deaths');streak=killer===+d[1]?streak+1:1;killer=+d[1]}
  if(/life (export rejected|autosave failed|final save failed|detached)|life save acknowledged/.test(line))inc(counts,line.split(' ').slice(1,4).join(' ').split(' uid')[0])
  const match=line.match(/ aid (\w+) /)
  if(!match)continue
  const e=Object.fromEntries([...line.matchAll(/(\w+)=([^ ]+)/g)].map(x=>[x[1],x[2]]))
  e.kind=match[1];e.bot=b.id;e.team=side;inc(counts,e.kind)
  if(e.kind==='call'||e.kind==='relocate'){
   assert.ok(killer>0&&streak>=2&&+e.enemy===killer,line)
   if(e.kind==='call')assert.equal(+e.streak,2)
   inc(counts,e.profile+'-'+e.kind)
   if(e.kind==='call'){assert.equal(+e.victim,b.id);calls.set(e.serial,{...e,members:new Set(),moves:new Set(),attacks:new Set(),arrivals:new Set()})}
  }
  if(e.kind==='arrived')assert.ok(+e.distance>12,line)
  events.push(e)
 }
}
for(const e of events.filter(e=>e.kind==='accept')){
 const c=calls.get(e.serial);assert.ok(c);assert.equal(c.team,e.team);assert.equal(c.enemy,e.enemy)
 assert.notEqual(c.bot,e.bot);assert.equal(teams.get(+e.enemy),1-e.team)
 assert.ok(!c.members.has(e.bot));c.members.add(e.bot);assert.ok(c.members.size<=3)
}
for(const e of events.filter(e=>['moving','attack'].includes(e.kind))){
 const c=calls.get(e.serial);assert.ok(c.members.has(e.bot))
 if(e.kind==='attack'){assert.equal(c.enemy,e.enemy);c.attacks.add(e.bot);if(c.moves.has(e.bot))c.arrivals.add(e.bot)}else c.moves.add(e.bot)
}
for(const c of calls.values())for(const id of c.arrivals)last.push([c.bot,+c.enemy,id])
console.log({pid:g.pid,phases,counts,movedAndAttacked:last.length,examples:last.slice(-3),errors:g.errors})
