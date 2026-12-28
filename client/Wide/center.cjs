const fs=require('fs'),assert=require('assert/strict'),hash=b=>require('crypto').createHash('sha256').update(b).digest('hex').toUpperCase()
process.chdir(__dirname)
module.exports=function prepare(w,files){
 const big=w===1280
 const dir='../../本地实测/'+(big?'英雄岛大字':'英雄岛宽屏')+'/',work='../../build/CenterUI/'+w+'/'
 fs.mkdirSync(work+'old',{recursive:true})
 const obj=fs.readFileSync('center'+w+'.obj'),start=obj.readUInt32LE(40),code=obj.subarray(start,start+obj.readUInt32LE(36))
 assert.equal(obj.readUInt16LE(52),0)
 for(const [name,sha] of Object.entries({
 WndMgr_New:big?'DBBA49EAEE08006DEDCDD017A70D479C957B1736A4B9C38CA1DB1E3F4EC2B809':'4D7DD5AD6DFA79FF44B57D946F1403091FF41F8D225920F33EDBEBC4B84F1A7D',
 ChatClient:big?'A107D42AC4806E806673315A3BB56D8ADA7D58381A46ECD52B05CB6148872C7F':'8FC84A16A76074211164366F498207A27732A1175A9E760151268DB1FBBD5333',
 InteractClient:'4984DAB42CF3ED5F7443A0E35D3E441757B0B1AE55D50F49DA608F1D34D45899'})){
 const f=name+'.dll',path=dir+f,bak=work+'old/'+f,live=fs.readFileSync(path)
 if(!fs.existsSync(bak)){assert.equal(hash(live),sha);fs.writeFileSync(bak,live,{flag:'wx'})}
 const b=fs.readFileSync(bak);assert.equal(hash(b),sha)
 const s=b.readUInt32LE(60)+248,entry=4096+b.readUInt32LE(s+8)
 let end=entry
 function add(buf){let p=end;end+=buf.length;assert(end<=4096+b.readUInt32LE(s+16));assert(!b.subarray(p,end).some(Boolean));buf.copy(b,p);return p}
 add(code)
 function hook(p,hex,target){
 const n=hex.length/2;assert.equal(b.toString('hex',p,p+n),hex)
 b.fill(144,p,p+n);b[p]=232;b.writeInt32LE(target-p-5,p+1)
 }
 function wrapper(target,tail){
 const p=add(Buffer.from('e800000000'+tail,'hex'));b.writeInt32LE(target-p-5,p+1);return p
 }
 if(name==='WndMgr_New'){
 hook(0xfb60,'8b45fcb9820000002b4828518b55fcb8540100002b422450',entry)
 b[0xfb65]=0x51;b[0xfb66]=0x50
 }else if(name==='ChatClient'){
 for(const [i,p] of [0x5963,0x5b92,0x5d8c,0x5fbe].entries())hook(p,i?'8b108955e4':'8b08894de4',entry+10+i*5)
 const p=wrapper(entry+5,'e900000000');b.writeInt32LE(0x1bf7e-p-10,p+6)
 hook(0x1b5dc,'e89d090000',p)
 }else{
 for(const [p,hex] of [[0x17726,'8b95d8feffff'],[0x19083,'8b9500ffffff'],[0x1a241,'8b95c4feffff'],[0x1b4ec,'8b95d4feffff']])hook(p,hex,wrapper(entry+30,hex+'c3'))
 }
 b.writeUInt32LE(end-4096,s+8)
 if(name==='InteractClient'){
  const normal=Buffer.from(b)
  assert.equal(end,big?0x4eb5f:0x4eb65)
  const o=fs.readFileSync('skyScroll.obj'),start=o.readUInt32LE(40)
  assert.equal(o.readUInt16LE(52),0)
  const bytes=o.subarray(start,start+o.readUInt32LE(36))
  for(const i of [0x49,0x55])bytes.writeUInt32LE(bytes.readUInt32LE(i)+0x4eb5f-end,i)
  assert.equal(bytes.readUInt32LE(0x49)+end,0x4f018)
  assert.equal(bytes.readUInt32LE(0x55)+end,0x4f010)
  hook(end-0x4f,'81394e020000',add(bytes))
  b.writeUInt32LE(end-4096,s+8)
  assert(live.equals(normal)||live.equals(b)||hash(live)===sha,path)
  if(process.env.ISLAND_EMBED!=='1')normal.copy(b)
 }else assert(live.equals(b)||hash(live)===sha,path)
 fs.writeFileSync(work+f,b)
 files.push({path,live,b})
 console.log(w,name,entry.toString(16),live.equals(b)?'installed':'ready')
 }
}
if(require.main===module)for(const w of [1280,1600])module.exports(w,[])


