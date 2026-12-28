'use strict'
const assert=require('node:assert/strict')
const {compile}=require('./manager.cjs')
const positions=[[182,342],[178,350],[193,343],[185,352],[188,338],[181,343],[180,341],[181,340],[184,340],[189,340],[178,343],[184,343],[190,342],[183,341]]
const personalities=['grinder','casual','merchant','fighter','social']
function plan(first,last,bots,registered){
 assert(Number.isInteger(first)&&first>=7&&Number.isInteger(last)&&last>=first&&last<=999999)
 const seed=bots.find(b=>b.slot===6)
 const more=[]
 for(let slot=first;slot<=last;slot++){
  assert(!registered.some(([id])=>id===slot),'Already registered '+slot)
  const [x,y]=positions[(slot-first)%positions.length]
  more.push({...seed,slot,enabled:true,personality:personalities[(slot-first)%5],initial:{...seed.initial,x,y}})
 }
 compile([...bots,...more])
 return more
}
module.exports={plan}
