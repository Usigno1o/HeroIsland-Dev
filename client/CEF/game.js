(() => {
 let session='', seq=0
 const pending=new Map()
 function request(method,arg=0){
  if(!session)return Promise.reject(Error('CLOSED'))
  if(pending.size>=16)return Promise.reject(Error('BUSY'))
  const id=++seq
  return new Promise((resolve,reject)=>{
   const timer=setTimeout(()=>finish(false,'TIMEOUT'),3500)
   function finish(ok,data){
    clearTimeout(timer);pending.delete(id)
    if(ok)resolve(data);else reject(Error(data))
   }
   pending.set(id,finish)
   try{CefSharp.PostMessage(['game1',session,id,method,arg].join(':'))}
   catch{finish(false,'OFFLINE')}
  })
 }
 const local=Object.freeze({getPlayerInfo:()=>request('player'),getViewport:()=>request('viewport')})
 const listeners=new Set()
 function onMonsterSample(fn){
  if(typeof fn!=='function')throw TypeError('listener')
  listeners.add(fn)
  return ()=>listeners.delete(fn)
 }
 window.gamePush=data=>{
  Object.freeze(data)
  for(const fn of listeners){try{fn(data)}catch(err){console.error(err)}}
 }
 let watch=null
 function cancelWatch(){
  if(!watch)return
  clearTimeout(watch.timer)
  watch=null
  if(session)CefSharp.PostMessage(['game1',session,++seq,'unwatch',850022].join(':'))
 }
 function publish(w,data,source){
  if(w!==watch)return
  if(data&&data.sampledAt<w.latest)return
  if(data){w.latest=data.sampledAt;Object.freeze(data)}
  for(const fn of w.listeners){try{fn(data,source)}catch(err){console.error(err)}}
 }
 async function renew(w){
  if(w!==watch)return
  const task=request('watch',850022)
  w.id=seq
  let delay=15000
  try{publish(w,await task,'snapshot')}
  catch(err){
   delay=err.message==='BUSY'?1000:5000
   if(err.message!=='BUSY')publish(w,null,'offline')
  }
  if(w===watch)w.timer=setTimeout(()=>renew(w),delay)
 }
 function subscribeBoss(id,fn){
  if(id!==850022||typeof fn!=='function')throw Error('INVALID_ID')
  if(!(shown&2))throw Error('CLOSED')
  const first=!watch
  const w=watch||(watch={listeners:new Set(),latest:0})
  w.listeners.add(fn)
  if(first)renew(w)
  return ()=>{w.listeners.delete(fn);if(w===watch&&!w.listeners.size)cancelWatch()}
 }
 window.gameBossPush=(id,data)=>{
  if(watch&&id===watch.id&&(shown&2))publish(watch,data,'push')
 }
 const server=Object.freeze({subscribeBoss,onMonsterSample,spawnTestMonster:()=>request("spawn",806003),getBossStatus:(id=850022)=>id===850022?request('boss',id):Promise.reject(Error('INVALID_ID'))})
 window.Game=Object.freeze({
  local,server,...local,...server,
  getDestinations:()=>request('destinations'),
  teleport:id=>Number.isInteger(id)&&id>0&&id<256?request('teleport',id):Promise.reject(Error('INVALID_ID'))
 })
 window.gameReply=(token,id,ok,data)=>{
  if(token===session)pending.get(id)?.(ok,data)
 }
 let shown=0
 window.gameOpen=(token,mask=1)=>{
  if(token!==session){
   cancelWatch()
   for(const finish of pending.values())finish(false,'CLOSED')
   session=token;shown=0
  }
  const changed=shown^mask;shown=mask
  if(changed&1){if(mask&1)window.prepareTravel();else {window.stopPlayer();window.document?.getElementById("q").blur()}}
  if(changed&2){if(mask&2)window.openBoss();else {cancelWatch();window.closeBoss()}}
 }
})()
