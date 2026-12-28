'use strict'
const fs=require('node:fs'),path=require('node:path')
const {randomInt}=require('node:crypto')
const {setTimeout:sleep}=require('node:timers/promises')
function write(file,text){
 fs.writeFileSync(file+'.tmp',text)
 fs.renameSync(file+'.tmp',file)
}
// A single in-flight request per runtime, including across plugin reloads.
function transport(dir,wait=sleep){
 const req=path.join(dir,'v2-request.txt'), res=path.join(dir,'v2-response.txt')
 let tail=Promise.resolve(),queued=0
 async function send(op,args,valid){
  if(!valid())throw Error('INACTIVE_SCRIPT')
  const id=randomInt(1,2147483647)
  const prefix='V2 '+id+' '+op+' '
  write(req,prefix+Math.floor(Date.now()/1000)+' '+args+' END')
  for(let i=0;i<35;i++){
   await wait(120)
   let line
   try{line=fs.readFileSync(res,'ascii')}catch(e){if(['ENOENT','EPERM','EBUSY'].includes(e.code))continue;throw e}
   if(!line.startsWith(prefix)||!line.endsWith(' END'))continue
   const tokens=line.slice(prefix.length,-4).split(' ')
   if(!/^[A-Z_]+$/.test(tokens[0])||tokens.slice(1).some(x=>!/^-?\d{1,10}$/.test(x)))throw Error('BAD_REPLY')
   return {status:tokens[0],values:tokens.slice(1).map(Number)}
  }
  throw Error('UNCONFIRMED')
 }
 return (op,args,valid=()=>true)=>{
  if(queued>=16)return Promise.reject(Error('BUSY'))
  queued++
  const job=tail.then(()=>send(op,args,valid))
  tail=job.catch(()=>{}).finally(()=>{queued--})
  return job
 }
}
// The engine reads CP936. Encode common Chinese without a third-party runtime.
let codes
function message(text){
 if(typeof text!=='string'||!text.trim()||text.length>120||/[\x00-\x1f\x7f<>]/.test(text))throw Error('INVALID_MESSAGE')
 if(!codes){
  const d=new TextDecoder('gbk')
  codes=new Map()
  for(let a=129;a<=254;a++)for(let b=64;b<=254;b++){
   const ch=d.decode(Uint8Array.of(a,b))
   if(ch.length===1&&ch!=='�')codes.set(ch,(a*256+b).toString(16))
  }
 }
 const hex=Array.from(text,c=>{
  if(c.codePointAt(0)<128)return c.charCodeAt(0).toString(16)
  if(!codes.has(c))throw Error('UNSUPPORTED_CHARACTER')
  return codes.get(c)
 }).join('')
 if(hex.length>240)throw Error('MESSAGE_TOO_LONG')
 return hex
}
module.exports={transport,write,message}
