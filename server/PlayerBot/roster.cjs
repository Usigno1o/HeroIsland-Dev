const fs=require('node:fs'),path=require('node:path')
const local=file=>path.join(__dirname,file)
const game=file=>local('../server/Server1/'+file)
function members(dir=__dirname){
 const list=[],actors=new Set(),users=new Set()
 function load(file,first,count){
  const text=fs.readFileSync(path.join(dir,file),'utf8')
  const rows=[...text.matchAll(/^Actor=(\d+) User=(\d+) Level=\d+ Map=25\s*$/gm)]
  if(!text.startsWith('Test SQL PID verified')||rows.length!==count)throw Error('Invalid registration '+file)
  rows.forEach(([,a,u],offset)=>{
   const id=first+offset
   a=Number(a);u=Number(u)
   if(a<=19630||a>2147483647||u<1||u>2147483647||actors.has(a)||users.has(u)||
      (id<=6&&(a!==19630+id||u!==5688+id))||(id>6&&(a<=19636||u<=5694)))throw Error('Check registration '+id)
   list.push([id,a,u]);actors.add(a);users.add(u)
  })
 }
 load('five-db.txt',1,5)
 if(fs.existsSync(path.join(dir,'six-db.txt')))load('six-db.txt',6,1)
 for(const file of fs.readdirSync(dir)){
  const id=/^slot([1-9]\d*)-db\.txt$/.exec(file)?.[1]
  if(id&&+id>=7){
   if(+id>999999)throw Error('Invalid slot number')
   load(file,+id,1)
  }
 }
 return list.sort((a,b)=>a[0]-b[0])
}
const encode=rows=>rows.map(row=>row.join(' ')+'\n').join('')
function deployed(){
 const rows=members()
 if(fs.readFileSync(game('PlayerBot.roster'),'ascii')!==encode(rows))throw Error('Registration changed, refresh roster while stopped')
 return rows
}
// Compact only consecutive, verified actor IDs. Never skip an unregistered gap.
function loginGuard(rows){
 const ranges=[]
 for(const id of rows.map(r=>r[1]).sort((a,b)=>a-b)){
  const prev=ranges.at(-1)
  if(prev&&prev[1]+1===id)prev[1]=id
  else ranges.push([id,id])
 }
 return ranges.map(([a,b])=>a===b?'lActorID ~= '+a:'(lActorID < '+a+' or lActorID > '+b+')').join(' and ')
}
function generate(){
 if(fs.readFileSync(local('../../build/TestGameStatus.txt'),'utf8').trim()!=='STOPPED')throw Error('Stop test game first')
 const rows=members()
 const lua=game('Scp/Lua/Main.lua')
 const prev=fs.readFileSync(lua,'latin1')
 const gate=/if [^\r\n]+ then FoolNewActor_OnLogin\(lActorID\) end -- headless test bot/g
 if(prev.match(gate)?.length!==1)throw Error('Missing or ambiguous Lua guard')
 const next=prev.replace(gate,'if '+loginGuard(rows)+' then FoolNewActor_OnLogin(lActorID) end -- headless test bot')
 if(next!==prev){
  fs.writeFileSync(lua+'.roster.tmp',next,'latin1')
  fs.renameSync(lua+'.roster.tmp',lua)
 }
 const out=game('PlayerBot.roster')
 fs.writeFileSync(out+'.tmp',encode(rows),'ascii')
 fs.renameSync(out+'.tmp',out)
}
module.exports={members,generate,deployed,encode,loginGuard}
if(require.main===module)generate()
