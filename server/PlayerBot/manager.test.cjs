const assert=require('node:assert/strict')
const {compile}=require('./manager.cjs')
const bots=require('./bots.cjs').generate({...require('./config.json'),count:6,overrides:{}})
assert.equal(compile(bots).length,bots.length)
const {plan}=require('./batch.cjs')
const sample=plan(7,20,bots.slice(0,6),[])
assert.equal(sample.length,14)
assert.equal(new Set(sample.map(b=>b.personality)).size,5)
assert.throws(()=>plan(7,20,bots.slice(0,6),[[11,20001,6001]]))
assert.throws(()=>plan(7,20,[...bots.slice(0,6),sample[0]],[]))
const last=bots[5]
assert.match(compile([last])[0].ini,/first=13\r\nsecond=1/)
assert.throws(()=>compile([last,last]))
for(const change of [{slot:1000000},{behavior:'invalid'},{huntRadius:0},{enabled:1}])
 assert.throws(()=>compile([{...last,...change}]))
for(const change of [{level:100},{heroes:[1,1]},{map:2},{blue:-1},{x:9999},{ranks:[1]},{equipment:'invalid'}])
 assert.throws(()=>compile([{...last, initial:{...last.initial,...change}}]))
console.log('PASS validated six profiles, invalid and duplicate settings rejected')

assert.equal(compile([{...last,slot:500}])[0].name,'PlayerBot500')
const next={...last,slot:7}
assert.equal(compile([...bots.slice(0,6),next]).at(-1).name,'PlayerBot7')
assert.equal(compile([{...next,behavior:'idle'}])[0].ini.includes('hunt=0'),true)
assert.throws(()=>compile([{...last,slot:10},{...last,slot:10}]))
assert.match(compile([last])[0].ini,/buddy=1\r\n/)
assert.match(compile([{...last,buddy:false}])[0].ini,/buddy=0\r\n/)
assert.throws(()=>compile([{...last,buddy:"false"}]))
assert.match(compile([{...last,levelCap:17}])[0].ini,/levelCap=17\r\n/)
for(const levelCap of [-1,100,1.5])assert.throws(()=>compile([{...last,levelCap}] ))
for(const [gear,num] of Object.entries({off:0,physical:7,powder:8,magic:9}))
 assert(compile([{...last,gear}])[0].ini.includes('gear='+num+'\r\n'))
for(const gear of ['wrong',null,1,'toString'])assert.throws(()=>compile([{...last,gear}]))

for(const [behavior,hunt,schedule] of [['auto',1,1],['hunt',1,0],['idle',0,0]]){
 const ini=compile([{...last,behavior}])[0].ini
 assert(ini.includes('hunt='+hunt+'\r\nschedule='+schedule+'\r\n'))
}
console.log('PASS automatic, hunting and idle profiles')
for(const [personality,profile] of Object.entries(require('./personalities.cjs'))){
 const [{ini}]=compile([{...last,personality}])
 assert(ini.includes('personality='+personality+'\r\n'))
 assert(ini.includes('radius='+profile.at(-1)+'\r\n'))
 assert.equal(profile.slice(2,6).reduce((a,b)=>a+b),100)
}
for(const personality of ['wrong',null,'toString'])assert.throws(()=>compile([{...last,personality}]))
console.log('PASS personality validation')


const all=compile(bots)
for(const b of all){
 assert(b.ini.includes('instant='+require('./personalities.cjs').instant[b.personality]+'\r\n'))
 assert(b.ini.includes('camp='+(b.camp??1)+'\r\n'))
}
assert.throws(()=>compile([{...last,camp:2}]))

for(const b of all){
 const [chance,radius]=require('./personalities.cjs').aid[b.personality]
 assert(b.ini.includes('aidChance='+(b.aidChance??chance)+'\r\n'))
 assert(b.ini.includes('aidRadius='+(b.aidRadius??radius)+'\r\n'))
}
assert.match(compile([{...last,aidChance:80,aidRadius:28}])[0].ini,/aidChance=80\r\naidRadius=28/)
for(const change of [{aidChance:-1},{aidChance:101},{aidRadius:49},{aidRadius:0.5}])
 assert.throws(()=>compile([{...last,...change}]))
