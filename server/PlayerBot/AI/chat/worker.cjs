'use strict'
const {spawn}=require('node:child_process')
const fs=require('node:fs'), path=require('node:path'), readline=require('node:readline')
const modes=['train','town','roam','idle','market','travel','fight','dead','aid']
function launch(){
 const env={...process.env}
 delete env.PYTHONPATH
 delete env.PYTHONHOME
 const local=path.join(require('node:os').homedir(),'AppData','Local','Programs','Python','Python315','python.exe')
 const exe=env.BOT_PYTHON||(process.platform==='win32'&&fs.existsSync(local)?local:'python')
 return spawn(exe||'python',['-B','-S','-P',path.join(__dirname,'whisper.py')],{env,windowsHide:true,stdio:['pipe','pipe','inherit']})
}
function create(pid,rows,send){
 const ids=new Set(rows.map(row=>row[1])), pending=new Map()
 const stats={ready:false,requests:0,replies:0,dropped:0}
 let child,closing=false
 function start(){
  child=launch()
  const gone=()=>{stats.ready=false;stats.dropped+=pending.size;pending.clear()}
  child.on('error',gone);child.stdin.on('error',gone)
  child.once('close',()=>{gone();if(!closing)setTimeout(()=>{if(!closing)start()},10000).unref()})
  readline.createInterface({input:child.stdout}).on('line',line=>{
   let r
   try{r=JSON.parse(line)}catch{return}
   if(r.ready){stats.ready=true;stats.python=r.python;return}
   const p=pending.get(r.key)
   if(!p)return
   pending.delete(r.key)
   const bytes=Buffer.from(r.body||'','base64')
   if(closing||performance.now()-p.at>3500||!bytes.length||bytes.length>156||bytes.some(x=>x<32)){stats.dropped++;return}
   const b=Buffer.concat([p.header,bytes]);b.writeUInt32LE(7,4)
   send(b,p.port);stats.replies++
  })
 }
 start()
 function accept(b,port){
  const now=performance.now()
  for(const [k,p] of pending)if(now-p.at>3500){pending.delete(k);stats.dropped++}
  if(!stats.ready||pending.size>=64||b.length<57||b.length>296||b.readUInt32LE(8)!==pid||!ids.has(b.readUInt32LE(12))){stats.dropped++;return}
  const key=b.subarray(12,20).toString('hex'),mode=modes[b.readUInt32LE(20)]
  if(!mode||pending.has(key))return
  const request={key,mode,map:b.readUInt32LE(24),level:b.readUInt32LE(28),
   profile:b.toString('ascii',32,56).split('\0')[0],body:b.subarray(56).toString('base64')}
  pending.set(key,{header:Buffer.from(b.subarray(0,20)),port,at:now})
  stats.requests++
  child.stdin.write(JSON.stringify(request)+'\n')
 }
 return {stats,accept,close(){closing=true;child.stdin.end();pending.clear()}}
}
module.exports={create,launch}
