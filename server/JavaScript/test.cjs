const assert=require('node:assert/strict')
const {createRuntime,decode}=require('./runtime')
const now=Math.floor(Date.now()/1000)
const line='JS1 77 850022 107 3 42 100 120 260 '+now+' 211 0 1 END'
const s=decode(line,77)
assert.equal(s.hp,42)
assert(!decode(line,76))
assert(!decode(line.replace('42','999'),77))
const labels=[]
let boss=s
const r=createRuntime(async l=>{labels.push(l?Buffer.from(l.hex,'hex').toString():'');return boss})
async function test(){
 r.install(require('./server/miranda'))
 await r.tick(0);await r.tick(200)
 boss={...s,hp:20}
 await r.tick(3000)
 assert.throws(()=>r.install(()=>{throw Error('bad plugin')}))
 boss={...s,hp:0,status:'defeated'}
 await r.tick(6000)
 await r.tick(9000)
 assert.deepEqual(labels,['','已受伤','低血量','已击败'])
 console.log('PASS timer, health events, malformed data and failed reload')
}
test().catch(e=>{console.error(e);process.exitCode=1})
