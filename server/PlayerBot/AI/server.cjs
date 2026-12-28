'use strict'
const fs=require('node:fs'),path=require('node:path'),dgram=require('node:dgram')
const {randomInt}=require('node:crypto')
const magic=0x31494250,port=47286,host='127.0.0.1'
const file=name=>path.join(__dirname,name)
const round=n=>Math.round(n*100)/100
function parse(buf,pid,rows){
 if(buf.length<80||buf.readUInt32LE(0)!==magic||buf.readUInt32LE(4)!==1||buf.readUInt32LE(8)!==pid)return
 const [,,,seq,stamp,count,ticks,us,maxUs,maxGapMs,scans,paths,saves,acks,errors,missed,lastAck,cpuMs,rssKiB,privateKiB]=Array.from({length:20},(_,i)=>buf.readUInt32LE(4*i))
 if(!ticks||!seq||count!==rows.length||buf.length!==80+44*count)return
 const bots=[]
 for(let i=0;i<count;i++){
  const [slot,id,phase,map,x,y,hp,mp,level,state,target]=Array.from({length:11},(_,j)=>buf.readInt32LE(80+44*i+4*j))
  if(slot!==rows[i][0]||id!==rows[i][1]||phase<0||phase>7||state<0||state>5)return
  bots.push({slot,id,phase:['idle','loading','ready','online','stopping','logout','offline','failed'][phase],map,x,y,hp,mp,level,mode:['train','town','roam','idle','market','rest'][state],target:!!target})
 }
 return {pid,seq,stamp,ticks,us,maxUs,maxGapMs,scans,paths,saves,acks,errors,missed,lastAck,cpuMs,rssMiB:round(rssKiB/1024),privateMiB:round(privateKiB/1024),bots}
}
function probe(game,nonce){
 const b=Buffer.alloc(20)
 ;[magic,2,game.pid,game.seq,nonce].forEach((v,i)=>b.writeUInt32LE(v,i*4))
 return b
}
function matches(b,expected){
 return b.length===20&&b.readUInt32LE(4)===3&&b.subarray(0,4).equals(expected.subarray(0,4))&&b.subarray(8).equals(expected.subarray(8))
}
function main(){
 const rows=require('../roster.cjs').deployed()
 const scene=()=>Number(/^RUNNING [\d,]+,(\d+)$/.exec(fs.readFileSync(file('../../../build/TestGameStatus.txt'),'utf8').trim())?.[1])
 const pid=scene()
 if(!pid)throw Error('Start the test scene first')
 const timing=require("./timing.cjs").monitor(pid,rows)
 const assemble=require('./chunks.cjs')(pid,rows.length,require('./timing.cjs').parts.length)
 const socket=dgram.createSocket('udp4')
 let game,gamePort,pending,received=0,replies=0,invalid=0,bytesIn=0,bytesOut=0,seen=0,last=performance.now(),cpu=process.cpuUsage(),rttMs=null,lastReply=0
 const chat=require('./chat/worker.cjs').create(pid,rows,(b,port)=>{socket.send(b,port,host);bytesOut+=b.length})
 const history=file('metrics-'+process.pid+'.jsonl')
 socket.on('message',(b,peer)=>{
  if(peer.address!==host)return
  bytesIn+=b.length
  if(b.length>=8&&b.readUInt32LE(0)===magic&&b.readUInt32LE(4)===6){
   if(game&&peer.port===gamePort)chat.accept(b,peer.port)
   return
  }
  if(b.length>=8&&b.readUInt32LE(4)===5){
   b=assemble(b)
   if(b===null)return
   if(!b){invalid++;return}
  }
  if(b.length>=8&&b.readUInt32LE(4)===4){if(!timing.accept(b))invalid++;return}
  if(pending&&peer.port===pending.port&&matches(b,pending.data)){
   replies++;lastReply=performance.now();rttMs=round(lastReply-pending.sent);pending=null;return
  }
  const next=parse(b,pid,rows)
  if(!next||(game&&next.seq<=game.seq)){invalid++;return}
  if(game){
   const dt=(next.stamp-game.stamp)>>>0
   if(dt)next.oneCorePct=round(100*((next.cpuMs-game.cpuMs)>>>0)/dt)
  }
  gamePort=peer.port;game=next;seen=performance.now();received++
  const data=probe(game,randomInt(1,0x100000000))
  pending={port:peer.port,data,sent:seen}
  socket.send(data,peer.port,host)
  bytesOut+=data.length
 })
 socket.bind(port,host,()=>{
  const timer=setInterval(()=>{
   const now=performance.now(),usage=process.cpuUsage(),dt=now-last
   const oneCorePct=round((usage.user+usage.system-cpu.user-cpu.system)/10/dt)
   last=now;cpu=usage
   const stop=file('stop-'+process.pid)
   const ending=fs.existsSync(stop)||scene()!==pid
   const status={chat:chat.stats,at:new Date().toISOString(),ai:{pid:process.pid,oneCorePct,rssMiB:round(process.memoryUsage.rss()/1048576)},
    link:{state:ending?'stopped':!seen?'waiting':now-seen>3500?'stale':lastReply&&now-lastReply<3500?'online':'one-way',
      received,replies,invalid,rttMs,bytesIn,bytesOut},game}
   const timingStats=timing.flush()
   const tmp=file(process.pid+'.tmp')
   fs.writeFileSync(tmp,JSON.stringify({...status,timing:timingStats},null,2))
   // A Windows reader may briefly block replacement. Keep the last complete
   // snapshot and publish the newest one next second. Timing is already saved.
   try{fs.renameSync(tmp,file('status.json'))}catch(e){
    if(!['EPERM','EBUSY','EACCES'].includes(e.code))throw e
    console.warn(status.at,'status snapshot deferred',e.code)
   }
   if(fs.existsSync(history)&&fs.statSync(history).size>=4194304)fs.renameSync(history,history+'.old')
   fs.appendFileSync(history,JSON.stringify(status)+'\n')
   if(ending){
    clearInterval(timer);chat.close();socket.close()
    if(fs.existsSync(stop))fs.unlinkSync(stop)
   }
  },1000)
 })
}
module.exports={parse,probe,matches}
if(require.main===module)main()
