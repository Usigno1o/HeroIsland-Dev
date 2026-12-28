'use strict'
const fs = require('node:fs')
const path = require('node:path')

const {setTimeout: sleep} = require('node:timers/promises')
const root = path.join(__dirname, 'run')
const file = name => path.join(root, name)
const log = (...args) => console.log(new Date().toISOString(), ...args)

function decode(text, seq) {
  const p = text.trim().split(' ')
  if (p.length !== 14 || p[0] !== 'JS1' || p[1] !== String(seq) || p[13] !== 'END' ||
      !p.slice(2, 13).every(v => /^\d{1,10}$/.test(v))) return
  const [id,mapId,state,hp,maxHp,x,y,sampledAt,instanceId,accepted,version] = p.slice(2,13).map(Number)
  if (id !== 850022 || mapId !== 107 || state > 3 || hp > maxHp ||
      (state >= 2 && (!instanceId || !maxHp)) || version !== 1 || accepted > 1 ||
      Math.abs(Date.now()/1000-sampledAt) > 10) return
  return Object.freeze({id,mapId,instanceId,sampledAt,accepted,
    status:state===0?'unknown':state===1?'absent':hp?'alive':'defeated',
    hp:state>=2?hp:null,maxHp:state>=2?maxHp:null,tileX:state===3?x:null,tileY:state===3?y:null})
}

const {sdk,delivery}=require('./sdk')
const {transport}=require('./transport')
function createRuntime(read, eventDir=root, deliver, rpc=transport(eventDir)) {
  if(!read)read=async label=>{
    const {status,values}=await rpc('boss','850022 '+(label?.instanceId??0)+' '+(label?.hex||'-'))
    const boss=status==='OK' && decode('JS1 1 '+values.join(' ')+' END',1)
    if(!boss)throw Error('INVALID_BOSS_REPLY')
    return boss
  }
  deliver??=delivery(rpc)
  let active, pending
  function install(register) {
    const jobs=[], handlers=[], kills=[]
    let label, previous, last
    const service=sdk(eventDir,jobs,()=>active===jobs,rpc,deliver)
    const {registry,serve}=require('./daily/registry')
    const quests=registry()
    let installing=true
    const game = Object.freeze({
      quest:Object.freeze({
        register(config){
          if(!installing)throw Error('QUEST_REGISTRATION_CLOSED')
          quests.register(config)
        }
      }),
      ...service.api,
      async giveItem(grant) {
        if (active !== jobs) throw Error('INACTIVE_SCRIPT')
        return deliver(grant)
      },
      on(name, fn) {
        if(name==='monsterKilled' && typeof fn==='function'){
          if(kills.length) throw Error('本次击杀测试只允许一个奖励处理器')
          kills.push(fn)
          return
        }
        if(name!=='bossChanged')return service.on(name,fn)
        if(typeof fn!=='function')throw Error('INVALID_HANDLER')
        handlers.push(fn)
      },
      every(seconds, fn) {
        if(!Number.isInteger(seconds)||seconds<2||typeof fn!=='function') throw Error('无效周期')
        jobs.push({ms:seconds*1000,fn,next:0})
      },
      setBossLabel(boss, text) {
        if(!boss || boss!==last || typeof text!=='string' || !text.trim() ||
           Buffer.byteLength(text)>12 || /[\x00-\x1f]/.test(text)) throw Error('无效标签')
        label={instanceId:boss.instanceId,hex:Buffer.from(text).toString('hex')}
        log('label',boss.id,boss.instanceId,text)
      },
      async getBossStatus(id) {
        if(id!==850022 || active!==jobs) throw Error('未开放的目标')
        if(pending) return pending
        pending=read(label)
        let boss
        try { boss=await pending } finally { pending=null }
        if(active!==jobs) return boss
        last=boss
        const key=[boss.instanceId,boss.status,boss.hp,boss.maxHp,boss.tileX,boss.tileY].join('/')
        if(key!==previous) {
          log('bossChanged',key)
          for(const fn of handlers) await fn(boss)
          previous=key
        }
        if(label && boss.accepted && !label.confirmed) {
          label.confirmed=true
          log('label accepted',boss.id,boss.instanceId)
        }
        return boss
      }
    })
    try{register(game)}finally{installing=false}
    if(quests.list.length){
      const manifest=JSON.parse(fs.readFileSync(path.join(__dirname,'daily/out/quests.json'),'utf8'))
      if(!require('node:util').isDeepStrictEqual(quests.list,manifest))throw Error('QUEST_BUILD_MISMATCH')
      for(const q of quests.list)jobs.push({ms:2000,next:0,fn:()=>serve(q,eventDir)})
    }
    service.start()
    if(kills.length)jobs.unshift({ms:500,next:0,fn:require('./kills')(eventDir,kills)})
    active=jobs
  }
  async function tick(now) {
    for(const job of active||[]) {
      if(now<job.next || job.busy)continue
      job.next=now+job.ms; job.busy=true
      try {await job.fn(now)} catch(e){log('job error',e.message)}
      finally {job.busy=false}
    }
  }
  return {install,tick}
}

async function main(pid) {
  if(!Number.isInteger(pid)||pid<1)throw Error('请通过 Start.ps1 启动')
  const lock=file('service.pid')
  if(fs.existsSync(lock)){
    const old=Number(fs.readFileSync(lock))
    try{process.kill(old,0);throw Error('服务已启动')}catch(e){if(e.code!=='ESRCH')throw e}
    fs.unlinkSync(lock)
  }
  fs.writeFileSync(lock,String(process.pid),{flag:'wx'})
  process.on('exit',()=>{if(fs.readFileSync(lock,'utf8')===String(process.pid))fs.unlinkSync(lock)})
  const runtime=createRuntime()
  const folder=path.join(__dirname,'server')
  let stamp
  log('start',pid)
  for(;;) {
    try {process.kill(pid,0)} catch(e) {if(e.code==='ESRCH')break;throw e}
    if(fs.existsSync(file('stop'))) {fs.unlinkSync(file('stop'));break}
    try {
      const files=fs.readdirSync(folder).filter(f=>f.endsWith('.js')).sort().map(f=>path.join(folder,f))
      const next=JSON.stringify(files.map(f=>[f,fs.statSync(f).mtimeMs]))
      if(stamp!==next){
        stamp=next
        runtime.install(game=>{for(const f of files){delete require.cache[require.resolve(f)];require(f)(game)}})
        log('loaded',files.map(f=>path.basename(f)))
      }
    }catch(e){log('reload failed',e.message)}
    await runtime.tick(Date.now())
    await sleep(250)
  }
  log('stop')
}
module.exports={createRuntime,decode}
if(require.main===module)main(Number(process.argv[2])).catch(e=>{console.error(e);process.exitCode=1})
