const fs=require('node:fs'), path=require('node:path')
const server=path.resolve(__dirname,'../server/Server1')
function check(v,min,max){
 if(!Number.isInteger(v)||v<min||v>max)throw Error('Expected integer '+min+'..'+max)
 return v
}
function compile(rows){
 const seen=new Set()
 return rows.map(b=>{
   const id=check(b.slot,1,999999)
   if(seen.has(id)||typeof b.enabled!=='boolean'||!['hunt','idle','auto'].includes(b.behavior))throw Error('Invalid slot or behavior')
   seen.add(id)
   const a=id>=6?b.initial:b.migration
   if(typeof b.buddy!=="boolean")throw Error("Expected buddy boolean")
   const gear={off:0,physical:7,powder:8,magic:9}
   if(typeof b.gear!=='string'||!Object.hasOwn(gear,b.gear))throw Error('Invalid gear preference')
   const profiles=require('./personalities.cjs')
   const key=b.personality===undefined?'balanced':b.personality
   if(typeof key!=='string'||!Object.hasOwn(profiles,key))throw Error('Invalid personality')
   const [t0,t1,sleep,roam,idle,market,i0,i1,m0,m1,range]=profiles[key]
   for(const w of [sleep,roam,idle,market])check(w,0,100)
   if(sleep+roam+idle+market!==100)throw Error('Invalid personality weights')
   const pref={personality:key,t0:check(t0,1,180),t1:check(t1,t0,180),sleep,roam,idle,i0:check(i0,1,3600),i1:check(i1,i0,3600),m0:check(m0,1,120),m1:check(m1,m0,120)}
   const camp=check(b.camp??1,0,1),instant=check(profiles.instant[key],0,100)
   const [chance,radius]=profiles.aid[key]
   const values={...pref,camp,instant,aidChance:check(b.aidChance??chance,0,100),aidRadius:check(b.aidRadius??radius,0,48),gear:gear[b.gear],levelCap:check(b.levelCap,0,99),buddy:Number(b.buddy),slot:id,radius:Math.min(check(b.huntRadius,1,24),b.behavior==="auto"?check(range,1,24):24),hunt:Number(b.behavior!=='idle'),schedule:Number(b.behavior==='auto'),
     red:check(a.red,0,10),blue:check(a.blue,0,10)}
   if(id>=6){
     if(a.map!==25||a.equipment!=='magic1'||!Array.isArray(a.heroes)||a.heroes.length!==2||new Set(a.heroes).size!==2||
       !Array.isArray(a.ranks)||a.ranks.length!==8)throw Error('Invalid initial profile')
     check(a.level,1,99);check(a.x,165,205);check(a.y,333,358)
     values.first=check(a.heroes[0],1,18);values.second=check(a.heroes[1],1,18)
     a.ranks.forEach((r,i)=>values['rank'+i]=check(r,1,10))
   }
   return {...b,name:id===1?'PlayerBot':'PlayerBot'+id,ini:'[bot]\r\n'+Object.entries(values).map(([k,v])=>k+'='+v+'\r\n').join('')}
 })
}
async function run(cmd,rows,only,dest){
 const bots=compile(rows).filter(b=>only===undefined||b.slot===Number(only))
 if(!bots.length)throw Error('Unknown slot')
 if(cmd==='travel'){
   const routes=bots[0].camp===0?['23','91','99']:['2','10','91','98']
   if(!only||!routes.includes(String(dest)))throw Error('Use travel <slot> <'+routes.join('|')+'>')
 }
 if(cmd==='create'){
   const id=bots[0].slot
   if(!only||id<7||require('./roster.cjs').members().some(([i])=>i===id))throw Error('Use a new slot 7..999999')
   if(fs.readFileSync(path.resolve(__dirname,'../../build/TestGameStatus.txt'),'utf8').trim()!=='STOPPED')throw Error('Stop test game first')
   const {level,x,y}=bots[0].initial
   require('child_process').execFileSync('pwsh.exe',['-NoProfile','-File',path.join(__dirname,'Create.ps1'),id,level,x,y],{stdio:'inherit'})
 }else if(!['start','stop','configure','check','travel'].includes(cmd))throw Error('Use check, configure, create 6 or start [slot]')
 for(const b of bots){
   if(cmd==='check'){console.log(b.name,b.behavior,b.personality??"balanced");continue}
   const f=path.join(server,b.name+'.profile.ini')
   if(cmd!=='stop'&&cmd!=='travel'){fs.writeFileSync(f+'.tmp',b.ini,{flag:'wx'});fs.renameSync(f+'.tmp',f)}
   if(cmd==='create'){
     fs.writeFileSync(path.join(server,b.name+'.init'),'',{flag:'wx'})
     require('./roster.cjs').generate()
   }
   if(cmd!=='stop'&&cmd!=='travel'&&(cmd!=='start'||!b.enabled))continue
   const status=fs.readFileSync(path.resolve(__dirname,'../../build/TestGameStatus.txt'),'utf8').trim()
   const pid=/^RUNNING [\d,]+,(\d+)$/.exec(status)?.[1]
   const logged=(n,event)=>{
     const file=path.join(server,'Log',n+'.txt')
     return fs.existsSync(file)&&fs.readFileSync(file,'utf8').split(/\r?\n/).some(s=>s.startsWith(pid+' '+event))
   }
   if(!pid||!logged('PlayerBot','ready timer=1'))throw Error('Test plugin not ready')
   if(!(cmd==='stop'?require('./roster.cjs').members():require('./roster.cjs').deployed()).some(([i])=>i===b.slot))throw Error('Unregistered slot '+b.slot)
   const lines=()=>{
     const f=logFile(b.name)
     return fs.existsSync(f)?fs.readFileSync(f,'utf8').split(/\r?\n/).filter(s=>s.startsWith(pid+' life ')):[]
   }
   function logFile(n){return path.join(server,'Log',n+'.txt')}
   const history=lines()
   const active=history.findLastIndex(x=>x.includes('login request'))>history.findLastIndex(x=>x.includes(' detached '))
   if(cmd==='travel'){
     if(!active||!b.enabled||b.behavior==='idle')throw Error('Start a hunting bot first')
     const file=path.join(server,b.name+'.travel')
     if(fs.existsSync(file)||fs.existsSync(path.join(server,b.name+'.logout')))throw Error('Command pending')
     fs.writeFileSync(file+'.tmp',String(dest),{flag:'wx'})
     fs.renameSync(file+'.tmp',file)
     console.log('Requested round trip',b.name,dest);continue
   }
   if(cmd==='stop'){
     fs.writeFileSync(path.join(server,b.name+'.hold'),'')
     if(fs.existsSync(path.join(server,b.name+'.once')))throw Error('Pending login '+b.name)
     if(!active)continue
     // A rejected initial database read never creates an actor to save or detach.
     const attempt=history.slice(history.findLastIndex(x=>x.includes('login request')))
     if(attempt.some(x=>/life reply request=20 ret=(-1|200) /.test(x))&&!attempt.some(x=>x.includes('life load size='))){
       const snapshot=JSON.parse(fs.readFileSync(path.join(__dirname,'AI/status.json'),'utf8'))
       if(String(snapshot.game?.pid)===pid&&snapshot.game.bots.some(x=>x.slot===b.slot&&x.phase==='failed')){
         const logout=path.join(server,b.name+'.logout')
         if(fs.existsSync(logout))fs.renameSync(logout,logout+'.unneeded-'+pid)
         console.log('Load rejected before scene entry',b.name);continue
       }
     }
     fs.writeFileSync(path.join(server,b.name+'.logout'),'',{flag:'wx'})
     let ok=false
     for(let i=0;i<60;i++){
       await new Promise(r=>setTimeout(r,250))
       if(lines().slice(history.length).some(x=>x.includes(' detached '))){ok=true;break}
     }
     if(!ok)throw Error('Logout not verified: '+b.name)
     console.log('Offline',b.name);continue
   }
   fs.rmSync(path.join(server,b.name+'.hold'),{force:true})
   if(active)continue
   if(fs.existsSync(path.join(server,b.name+'.logout')))throw Error('Pending logout')
   fs.writeFileSync(path.join(server,b.name+'.once'),'',{flag:'wx'})
   console.log('Requested',b.name)
   await new Promise(r=>setTimeout(r,650))
 }
}
module.exports={compile,run}
if(require.main===module)run(process.argv[2],require('./bots.cjs'),process.argv[3],process.argv[4]).catch(e=>{console.error(e.message);process.exitCode=1})
