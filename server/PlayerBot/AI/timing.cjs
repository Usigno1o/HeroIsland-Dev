const fs=require('node:fs'),path=require('node:path')
const parts=["Other","Slot","Session","Login","Logout","DbSubmit","Save","Growth","Companion","Loot","Sell","Gear","Supply","Schedule","Stall","Travel","Destination","TransitLua","Outing","Zone","Shop","Combat","Cast","Target","MonsterList","NativePath","TownPath","Move","Social","Log","Files","Monitor","Recovery","HeroTable","SkillTable","ActorCreate","LoginEvent","SkillLoad","SkillRelease","HeroLoad","HeroRelease","NativeSkills"]
function decode(buf,pid,rows){
 if(buf.length<36||buf.readUInt32LE(0)!==0x31494250||buf.readUInt32LE(4)!==4||buf.readUInt32LE(8)!==pid)return
 const [frame,stamp,us,cpuUs,n,m]=Array.from({length:6},(_,i)=>buf.readUInt32LE(12+i*4))
 if(n!==rows.length||(m!==parts.length&&m!==41&&m!==34)||buf.length!==36+4*(n+1)*m)return
 const slots={},totals={}
 let sum=0
 for(let i=0;i<=n;i++){
  const key=i?rows[i-1][0]:0
  const row=slots[key]={}
  for(let j=0;j<m;j++){
   const v=buf.readUInt32LE(36+4*(i*m+j))
   if(!v)continue
   const name=parts[j]
   row[name]=v
   totals[name]=(totals[name]||0)+v
   sum+=v
  }
 }
 if(sum!==us)return
 return {at:new Date().toISOString(),pid,frame,stamp,us,cpuUs,totals,slots}
}
function monitor(pid,rows){
 const file=path.join(__dirname,'ticks-'+process.pid+'.jsonl')
 let last=0,missing=0,received=0,peak,slow=0,batch=[]
 return {
  accept(buf){
   const t=decode(buf,pid,rows)
   if(!t||t.frame<=last||batch.length>=32)return false
   if(last)missing+=t.frame-last-1
   received++;last=t.frame
   if(!peak||t.us>peak.us)peak=t
   if(t.us>=250000)slow++
   batch.push(t)
   return true
  },
  flush(){
   if(batch.length){
    if(fs.existsSync(file)&&fs.statSync(file).size>=8388608)fs.renameSync(file,file+'.old')
    fs.appendFileSync(file,batch.map(t=>JSON.stringify(t)).join('\n')+'\n')
    batch=[]
   }
   return {received,missing,slow,peak}
  }
 }
}
module.exports={decode,monitor,parts}
