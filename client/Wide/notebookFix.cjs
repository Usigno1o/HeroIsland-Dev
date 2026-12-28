const fs=require('fs'),assert=require('assert/strict'),crypto=require('crypto')
process.chdir(__dirname)
const dir='../../本地实测/英雄岛大字/',work='../../build/Notebook/'
const hashes={'MapView.dll':'E70392CF5F105358244215D6B044F47BA0AA60A38FBDA7F701DF78DE0FDAC1E7','ChatClient.dll':'4A7A0CC5746C651EE68B918A5E131ACFE25969A8E1B7E05B2F06C7C9F51A6E82','GameNew.exe':'454BD9A0C3EC834A7BC01261EF25DF5A82A8065131F8A55708489BA4F6A539EB'}
const hash=b=>crypto.createHash('sha256').update(b).digest('hex').toUpperCase()
fs.mkdirSync(work+'backup',{recursive:true})
const files=[]
require('./center.cjs')(1280,files)
delete hashes['ChatClient.dll']
for(const [name,h] of Object.entries(hashes)){
 const path=dir+name,backup=work+'backup/'+name,live=fs.readFileSync(path)
 if(!fs.existsSync(backup)){assert.equal(hash(live),h);fs.writeFileSync(backup,live,{flag:'wx'})}
 if(name==='ChatClient.dll'&&hash(live)==='A107D42AC4806E806673315A3BB56D8ADA7D58381A46ECD52B05CB6148872C7F')continue
 if(name==='ChatClient.dll'&&hash(live)==='34896610C487DB9AEC5CD9658B1BDD81A003FEAA20D64472E97A5D20A7BFFD82'){const updated=fs.readFileSync('../../build/HUD/notebook/ChatClient.dynamic.dll');assert.equal(hash(updated),'A107D42AC4806E806673315A3BB56D8ADA7D58381A46ECD52B05CB6148872C7F');files.push({path,live,b:updated});continue}
 if(name==='ChatClient.dll'&&hash(live)==='17F6D4E4CCA711181231EBD2C2FE87D878475301D05B9AE482DBA647F28F7E24'){files.push({path,live,b:require('./strip.cjs')(Buffer.from(live),100)});continue}
 const b=fs.readFileSync(backup)
 assert.equal(hash(b),h)
 function change(old,val,...sites){for(const p of sites){assert.equal(b.readUInt32LE(p),old,name+':'+p.toString(16));b.writeUInt32LE(val,p)}}
 function replace(p,old,val){const f=Buffer.from(old,'hex'),v=Buffer.from(val,'hex');assert(b.subarray(p,p+f.length).equals(f),p.toString(16));assert.equal(f.length,v.length);v.copy(b,p)}
 if(name==='MapView.dll'){
  // Save surface dimensions, scroll thresholds, two exposed strips,
  // map edges and four independent ground clipping bounds.
  change(1000,1280,0x77db,0x9ddb,0x9e32,0x9e4e,0x9e6c,0x171b8,0x171de,0x1a12f,0x1a13b,0x1a183,0x1a18f)
  change(700,800,0x77d6,0x9df2,0x9e39,0x9e55,0x9e85,0x17200,0x17226,0x1a15c,0x1a168,0x1a1aa,0x1a1b6)
  ;[837,784,713].forEach((v,i)=>{change(v,v+280,0x3f070+i*4);change(v+1,v+281,0x6c25+i*10)})
  require('./mapSky.cjs')(b,dir)
 }else if(name==='ChatClient.dll'){
  // Offset the initial log rectangle before the chat module lays out its controls.
  const sec=b.readUInt32LE(60)+248,end=4096+b.readUInt32LE(sec+8)
  const code=Buffer.from('8b4dd483c1248141046400000081410c64000000c3','hex')
  assert(end+code.length<=4096+b.readUInt32LE(sec+16))
  assert(!b.subarray(end,end+code.length).some(Boolean))
  code.copy(b,end);b.writeUInt32LE(end+code.length-4096,sec+8)
  replace(0x1601c,'8b4dd483c124','e80000000090');b.writeInt32LE(end-0x16021,0x1601d)
 }else{
  // Keep the stock 1000x700 illustration and its progress bar centred.
  replace(0x35cc,'6a006a008b4df88b118b4df8','6a32688c0000008b4df88b11')
  change(660,710,0x35ed);change(160,300,0x35f2)
  change(662,712,0x3644);change(162,302,0x3649)
  change(330,380,0x3686);change(570,710,0x369a)
 }
 assert(hash(live)===h||live.equals(b)||(name==='MapView.dll'&&hash(live)==='49F3CF6F3F1F9FD7F63A78ED37A85630E92F032E993FA2B7D247E43CECD61FF6'),'unexpected version '+name)
 fs.writeFileSync(work+name,b);files.push({path,live,b})
 console.log(name,hash(b))
}
if(process.argv[2]==='install'){
 const pending=files.filter(f=>!f.b.equals(f.live))
 for(const f of pending)fs.closeSync(fs.openSync(f.path,'r+'))
 for(const f of pending){fs.writeFileSync(f.path,f.b);assert(fs.readFileSync(f.path).equals(f.b))}
}



