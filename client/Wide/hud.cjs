const fs=require('fs'),assert=require('assert/strict'),hash=b=>require('crypto').createHash('sha256').update(b).digest('hex').toUpperCase()
process.chdir(__dirname)
const files=[]
function obj(name){
 const b=fs.readFileSync(name+'.obj'),start=b.readUInt32LE(40)
 assert.equal(b.readUInt16LE(52),0)
 return b.subarray(start,start+b.readUInt32LE(36))
}
for(const [folder,name,dy,ui,chat] of [
 ['英雄岛大字','notebook',100,'275AE48051EB8D4E2965A30689360B076622B6CFFFE8104835A7FABB3764097D','2B3919B02CD686ED461CDC0D9F16AF794F175566D36BCE33D76B135F1C8FDBD2'],
 ['英雄岛宽屏','panels',200,'9B9FFD1ADADAC0BCF498D0E2E1C7FE0943A8D0310A4E8005BBBDB8F347101469','8C4BC3AC174EAC416886CA02AC41752D9531A82BE89F59F520DD72C3DB41AD45']
]){
 const dir='../../build/HUD/'+name+'/'
 fs.mkdirSync(dir+'old',{recursive:true})
 for(const [file,sha] of [['WndMgr_New.dll',ui],['ChatClient.dll',chat]]){
 const path='../../本地实测/'+folder+'/'+file,live=fs.readFileSync(path),bak=dir+'old/'+file
 if(!fs.existsSync(bak)){assert.equal(hash(live),sha);fs.writeFileSync(bak,live,{flag:'wx'})}
 const b=fs.readFileSync(bak);assert.equal(hash(b),sha)
 const sec=b.readUInt32LE(60)+248,entry=4096+b.readUInt32LE(sec+8)
 function edit(p,from,to){assert.equal(b[p],from,p.toString(16));b[p]=to}
 function call(p,dest,check){assert.equal(b.toString('hex',p,p+6),check);b[p]=232;b.writeInt32LE(dest-p-5,p+1);b[p+5]=144}
 function append(code){
  const end=entry+code.length
  assert(end<=4096+b.readUInt32LE(sec+16));assert(!b.subarray(entry,end).some(Boolean))
  code.copy(b,entry);b.writeUInt32LE(end-4096,sec+8)
 }
 if(file=== 'WndMgr_New.dll'){
  // 0x74 + 24 pointers, followed by status listener pointer at 0xd4.
  edit(0x6f7b0,0x98,0xd8);edit(0x2fe76,0x94,0xd4);edit(0x2fea6,32,96)
  for(let p of [0x3030b,0x30342,0x30379])edit(p+2,44,108)
  for(let p of [0x303dc,0x30413,0x3044a,0x30483,0x304aa,0x304e4,0x3051e])edit(p+2,40,104)
  for(let p of [0x2ffcb,0x30226,0x30244])edit(p+3,8,24)
  // Reuse eight art templates, passing a unique window ID for each child.
  b.fill(144,0x2ff6c,0x2ff80)
  Buffer.from('8b4df083f9187d4583e10751','hex').copy(b,0x2ff6c)
  const panel=obj(name+'-hud'),icons=obj('icons'),target=entry+panel.length
  assert.equal(icons.at(-5),233);icons.writeInt32LE(0x30127-target-icons.length,icons.length-4)
  append(Buffer.concat([panel,icons]))
  assert.equal(0x72e53+b.readInt32LE(0x72e4f),0xc83cb)
  b.writeInt32LE(entry-0x72e53,0x72e4f)
  call(0x2ffe4,target,'8b4df08b55b8')
 }else{
  // Chat and System tabs can restore a stock rectangle after initial creation.
  const code=Buffer.from('894d848b450881780c36020000750e8140040000000081400c00000000c3','hex')
  code.writeInt32LE(dy,18);code.writeInt32LE(dy,25)
  append(code)
  for(const p of [0x16367,0x1754e])call(p,entry,'894d848b4508')
 }
 const prior=live.equals(b);if(file==='ChatClient.dll')require('./strip.cjs')(b,dy);assert(hash(live)===sha||prior||live.equals(b),path)
 fs.writeFileSync(dir+file,b)
 console.log(name,file,entry.toString(16),hash(b))
 files.push({path,live,b:process.argv[2]==='rollback'?fs.readFileSync(bak):b})
 }
}
if(['install','rollback'].includes(process.argv[2])){
 const todo=files.filter(f=>!f.live.equals(f.b)),done=[]
 for(const f of todo)fs.closeSync(fs.openSync(f.path,'r+'))
 try{for(const f of todo){done.push(f);fs.writeFileSync(f.path,f.b);assert(fs.readFileSync(f.path).equals(f.b))}}
 catch(e){for(const f of done)fs.writeFileSync(f.path,f.live);throw e}
}
