// Accept only the exact payload sizes implied by this scene's registered roster.
module.exports=function assemble(pid,count,parts){
 const sizes={1:80+44*count,4:36+4*(count+1)*parts},pending={}
 return b=>{
  if(b.length<=28||b.readUInt32LE(0)!==0x31494250||b.readUInt32LE(4)!==5||b.readUInt32LE(8)!==pid)return false
  const kind=b.readUInt32LE(12),serial=b.readUInt32LE(16),total=b.readUInt32LE(20),off=b.readUInt32LE(24)
  if(!serial||sizes[kind]!==total||total<=65507||off>=total||off%32768||b.length!==28+Math.min(32768,total-off))return false
  let p=pending[kind]
  if(!p||p.serial!==serial){
   if(p&&p.serial>serial)return false
   p=pending[kind]={serial,data:Buffer.alloc(total),seen:new Set()}
  }
  if(p.seen.has(off))return false
  b.copy(p.data,off,28);p.seen.add(off)
  if(p.seen.size<Math.ceil(total/32768))return null
  delete pending[kind]
  if(p.data.readUInt32LE(4)!==kind||p.data.readUInt32LE(12)!==serial)return false
  return p.data
 }
}
