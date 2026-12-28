const fs=require('fs'),assert=require('assert/strict'),crypto=require('crypto')
const hash=b=>crypto.createHash('sha256').update(b).digest('hex').toUpperCase()
module.exports=(b,dir)=>{
 assert.equal(hash(fs.readFileSync(dir+'Canvas.dll')),'D9F2A954E35BE66B7ACC1C7F9848E967CF5047B929C88FFA4D2DEAB9F60214B9')
 const obj=fs.readFileSync('mapSky.obj'),s=20+40*2
 assert.equal(hash(obj),'ADC9465CD84B95C1528DBABB7BF24C7B2B4EEB408DB9ACA1A99C03F305BCF277')
 assert.equal(obj.toString('ascii',s,s+8),'.text$mn')
 assert.equal(obj.readUInt16LE(s+32),0)
 const off=obj.readUInt32LE(s+20),code=obj.subarray(off,off+obj.readUInt32LE(s+16))
 const sec=b.readUInt32LE(60)+248,pos=4096+b.readUInt32LE(sec+8),end=pos+code.length
 assert.equal(pos,0x2f447);assert(end<=4096+b.readUInt32LE(sec+16))
 assert(!b.subarray(pos,end).some(Boolean))
 const p=0x1a21f
 assert.equal(b.toString('hex',p,p+11),'8b55088b028b4d08ff5028')
 code.copy(b,pos);b.writeUInt32LE(end-4096,sec+8)
 Buffer.from('8b4d08e800000000909090','hex').copy(b,p)
 b.writeInt32LE(pos-p-8,p+4)
}
