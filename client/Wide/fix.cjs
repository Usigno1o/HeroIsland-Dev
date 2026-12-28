const fs=require('fs'),assert=require('assert/strict'),crypto=require('crypto')
process.chdir(__dirname)
const dir='../../本地实测/英雄岛宽屏/',work='../../build/Wide2/'
const hashes={'MapView.dll':'E70392CF5F105358244215D6B044F47BA0AA60A38FBDA7F701DF78DE0FDAC1E7','ChatClient.dll':'4A7A0CC5746C651EE68B918A5E131ACFE25969A8E1B7E05B2F06C7C9F51A6E82','GameNew.exe':'87B576AF8F515C06B43EB4BE0B49886803C991D7B20239EC9F2FAB4E6153A031'}
const hash=b=>crypto.createHash('sha256').update(b).digest('hex').toUpperCase()
fs.mkdirSync(work+'backup',{recursive:true})
const files=[]
require('./center.cjs')(1600,files)
delete hashes['ChatClient.dll']
for(const [name,h] of Object.entries(hashes)){
 const path=dir+name,backup=work+'backup/'+name,live=fs.readFileSync(path)
 if(!fs.existsSync(backup)){assert.equal(hash(live),h);fs.writeFileSync(backup,live,{flag:'wx'})}
 if(name==='ChatClient.dll'&&hash(live)==='8FC84A16A76074211164366F498207A27732A1175A9E760151268DB1FBBD5333')continue
 if(name==='ChatClient.dll'&&hash(live)==='F20FAC36933CC88C799BF1455BF6DB4C81DCA36718B310630D9E2E54F51EF7CA'){const updated=fs.readFileSync('../../build/HUD/panels/ChatClient.dynamic.dll');assert.equal(hash(updated),'8FC84A16A76074211164366F498207A27732A1175A9E760151268DB1FBBD5333');files.push({path,live,b:updated});continue}
 if(name==='ChatClient.dll'&&hash(live)==='B06959FAF158DC5882138EEDDC6211D53524CB2BBCBDA08CC152ED78D4F607C1'){files.push({path,live,b:require('./strip.cjs')(Buffer.from(live),200)});continue}
 const b=fs.readFileSync(backup)
 assert.equal(hash(b),h)
 function change(old,val,...sites){for(const p of sites){assert.equal(b.readUInt32LE(p),old,name+':'+p.toString(16));b.writeUInt32LE(val,p)}}
 function replace(p,old,val){const f=Buffer.from(old,'hex'),v=Buffer.from(val,'hex');assert(b.subarray(p,p+f.length).equals(f),p.toString(16));assert.equal(f.length,v.length);v.copy(b,p)}
 if(name==='MapView.dll'){
  // Save surface dimensions, scroll thresholds, two exposed strips,
  // map edges and four independent ground clipping bounds.
  change(1000,1600,0x77db,0x9ddb,0x9e32,0x9e4e,0x9e6c,0x171b8,0x171de,0x1a12f,0x1a13b,0x1a183,0x1a18f)
  change(700,900,0x77d6,0x9df2,0x9e39,0x9e55,0x9e85,0x17200,0x17226,0x1a15c,0x1a168,0x1a1aa,0x1a1b6)
  ;[837,784,713].forEach((v,i)=>{change(v,v+600,0x3f070+i*4);change(v+1,v+601,0x6c25+i*10)})
  require('./mapSky.cjs')(b,dir)
 }else if(name==='ChatClient.dll'){
  // Offset the initial log rectangle before the chat module lays out its controls.
  const sec=b.readUInt32LE(60)+248,end=4096+b.readUInt32LE(sec+8)
  const code=Buffer.from('8b4dd483c124814104c800000081410cc8000000c3','hex')
  assert(end+code.length<=4096+b.readUInt32LE(sec+16))
  assert(!b.subarray(end,end+code.length).some(Boolean))
  code.copy(b,end);b.writeUInt32LE(end+code.length-4096,sec+8)
  replace(0x1601c,'8b4dd483c124','e80000000090');b.writeInt32LE(end-0x16021,0x1601d)
 }else{
  // Keep the stock 1000x700 illustration and its progress bar centred.
  replace(0x35cc,'6a006a008b4df88b118b4df8','6a64682c0100008b4df88b11')
  change(660,760,0x35ed);change(160,460,0x35f2)
  change(662,762,0x3644);change(162,462,0x3649)
  change(330,430,0x3686);change(570,870,0x369a)
 }
 assert(hash(live)===h||live.equals(b)||(name==='MapView.dll'&&hash(live)==='BACD7C9059AF1E1679F614AF855108C1488224319B3EC3501219BC2B9722969B'),'unexpected version '+name)
 fs.writeFileSync(work+name,b);files.push({path,live,b})
 console.log(name,hash(b))
}
if(process.argv[2]==='install'){
 const pending=files.filter(f=>!f.b.equals(f.live))
 for(const f of pending)fs.closeSync(fs.openSync(f.path,'r+'))
 for(const f of pending){fs.writeFileSync(f.path,f.b);assert(fs.readFileSync(f.path).equals(f.b))}
}


