const fs=require('fs'), assert=require('assert/strict'), crypto=require('crypto')
process.chdir(__dirname)
const base='../../本地实测/英雄岛/', dst='../../本地实测/英雄岛大字/'
const sha=b=>crypto.createHash('sha256').update(b).digest('hex')
const game=fs.readFileSync(base+'GameNew.exe'),ui=fs.readFileSync(base+'WndMgr_New.dll')
assert.equal(sha(game),'8418d7c1a096e147cbcda2150cb1d40effab85d3b2a7839fbcdb751801580817')
assert.equal(sha(ui),'c7a26793a5915bc7f1ed90ac2db806007af57e6588beebbd3e519efd34d54e03')
let total=0
function edit(old,next,locations){
 for(let x of locations){
  assert.equal(game.readUInt32LE(x),old,'wrong field '+x.toString(16))
  game.writeUInt32LE(next,x);total++
 }
}
// Frame, restore from fullscreen, nonclient bounds and title buttons.
edit(1024,1304,[0x10bdf,0x10c33,0x11eee,0x11efb,0x11f08,0x146af,0x14602,0x14648])
edit(1006,1286,[0x10c7f])
edit(734,834,[0x11ed8,0x146aa])
edit(768,834,[0x145fd,0x14643])
// Map viewport, minimap, screen front/back buffers, render mode and clipping.
edit(500,640,[0xf295]);edit(350,400,[0xf2a4]);edit(850,1130,[0xf321])
edit(1000,1280,[0x36c4,0x464e,0xf2b5,0xf335,0x10889,0x11e70,0x149fa,0x14a94])
edit(700,800,[0x36bf,0x4649,0xf2c7,0x10893,0x11eaa,0x149f5,0x14a8f])
// Cursor capture, restoration, and upload bounds.
edit(1000,1280,[0x1ba65,0x1ba71,0x1bc03,0x1bc0f,0x1c05b,0x1c064,0x1c1f8,0x1c201,0x1c2cc])
edit(700,800,[0x1ba8c,0x1ba98,0x1bc2a,0x1bc36,0x1c079,0x1c082,0x1c21f,0x1c228,0x1c2c7])
const obj=fs.readFileSync('notebook.obj'),start=obj.readUInt32LE(40)
assert.equal(obj.readUInt16LE(52),0)
const fn=obj.subarray(start,start+obj.readUInt32LE(36)),s=ui.readUInt32LE(60)+248
const pos=ui.readUInt32LE(s+8)+4096,p=0x72e4e
assert(pos+fn.length<=ui.readUInt32LE(s+16)+4096)
assert(!ui.subarray(pos,pos+fn.length).some(Boolean))
assert.equal(ui.subarray(p,p+11).toString('hex'),'518b55f88b028b4df8ff10')
fn.copy(ui,pos);ui.writeUInt32LE(pos+fn.length-4096,s+8)
ui.fill(0x90,p,p+11);ui[p]=0xe8;ui.writeInt32LE(pos-p-5,p+1)
// Build a window region and two native-size frame surfaces. Windows paints
// only the non-client area. Keep the game viewport completely opaque.
function frame(mask){
 const w=1304,h=831,bpp=mask?1:24,pitch=Math.ceil(w*bpp/32)*4,off=mask?62:54
 const b=Buffer.alloc(off+pitch*h)
 b.write('BM');for(const [a,x] of [[2,b.length],[10,off],[14,40],[18,w],[22,h],[34,pitch*h]])b.writeUInt32LE(x,a)
 b.writeUInt16LE(1,26);b.writeUInt16LE(bpp,28)
 if(mask)b.writeUInt32LE(0xffffff,58)
 const palette=[0x10121b,0x858691,0x444654,0x232637,0x373a49,0x222430,0x171925,0x272a38,0x333746,0x20222c,0x65677a,0x100f15]
 for(let y=0;y<h;y++)for(let x=0;x<w;x++){
  const edge=Math.min(x,w-1-x),v=Math.min(y,h-1-y),i=off+(h-1-y)*pitch
  if(mask){if(edge+v<4)b[i+(x>>3)]|=128>>(x%8);continue}
  const d=Math.min(edge,y<19?Math.floor(y*12/19):v)
  if(d<12)b.writeUIntLE(palette[d],i+x*3,3)
 }
 return b
}
const data={'GameNew.exe':game,'WndMgr_New.dll':ui}
for(const name of ['mask','login','Nor'])data['Data/Pic/wnd/Other/MainBorder_'+name+'.bmp']=frame(name==='mask')
console.log('Verified geometry fields',total,'panel routine',pos.toString(16),fn.length)
for(const [f,b] of Object.entries(data)){
 const old=fs.readFileSync(dst+f)
 assert(old.equals(fs.readFileSync(base+f))||old.equals(b),'Unexpected file: '+f)
 if(process.argv[2]==='install'){fs.writeFileSync(dst+f,b);assert(fs.readFileSync(dst+f).equals(b))}
}

