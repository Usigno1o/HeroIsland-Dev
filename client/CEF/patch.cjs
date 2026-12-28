const fs=require('fs'),assert=require('assert/strict'),crypto=require('crypto')
const base='../本地实测/英雄岛内嵌/',out='../本地实测/英雄岛CEF/'
const read=(file,h)=>{const b=fs.readFileSync(base+file);assert.equal(crypto.createHash('sha256').update(b).digest('hex').toUpperCase(),h);return b}
const b=read('WndSys.dll','7EE88B09EC1D1B100FB8D4CC3AE1759EB778647EF38910BA5CBD74D8603E28C7')
const o=fs.readFileSync('Bridge.obj'),s=o.readUInt32LE(40),code=o.subarray(s,s+o.readUInt32LE(36))
assert.equal(o.readUInt16LE(52),0)
const start=0x49600,end=start+code.length,section=b.readUInt32LE(60)+248
assert(start>=4096+b.readUInt32LE(section+8)&&end<=4096+b.readUInt32LE(section+16))
assert(!b.subarray(start,end).some(Boolean))
for(const [i,name] of [[0x4a110,'GetModuleHandleA'],[0x4a038,'GetProcAddress']]){let p=b.readUInt32LE(i)+2;assert.equal(b.toString('ascii',p,b.indexOf(0,p)),name)}
for(const [p,hex,offset] of [[0x23ca,'e881430000',10],[0x23140,'8be55dc20400',0],[0x2210e,'817d0800020000',5]]){
 assert.equal(b.toString('hex',p,p+hex.length/2),hex)
 b.fill(0x90,p,p+hex.length/2);b[p]=p===0x23ca?0xe8:0xe9;b.writeInt32LE(start+offset-p-5,p+1)
}
code.copy(b,start);b.writeUInt32LE(end-4096,section+8)
const i=read('InteractClient.dll','6187AD112081D3A201E702FC8A484A8A92ADF2550F6663E0249FBCD19C259569')
const p=i.indexOf('IslandSkyNativeV1');assert(p>0);i.write('IslandSkyCefOSRV1',p,'ascii')
assert(fs.readFileSync(out+'InteractClient.dll').equals(i))
if(process.argv[2]==='stage')fs.writeFileSync('CursorBuild/WndSys.dll',b)
else fs.writeFileSync(out+'WndSys.dll',b)



