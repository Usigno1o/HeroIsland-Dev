const fs=require('fs'),assert=require('assert/strict'),crypto=require('crypto')
process.chdir(__dirname)
const hash=b=>crypto.createHash('sha256').update(b).digest('hex').toUpperCase()
const dir='../../本地实测/英雄岛大字/',path=dir+'WndSys.dll'
const b=fs.readFileSync('../../本地实测/英雄岛/WndSys.dll')
assert.equal(hash(b),'8117924C31C75FE89371115EDC96A1132E3D579BDF0FE337599FC3D37F4C1DD5')
assert.equal(hash(fs.readFileSync(dir+'Canvas.dll')),'D9F2A954E35BE66B7ACC1C7F9848E967CF5047B929C88FFA4D2DEAB9F60214B9')
const o=fs.readFileSync('backdrop.obj'),s=20+40*3
assert.equal(o.toString('ascii',s,s+8),'.text$mn')
assert.equal(o.readUInt16LE(s+32),0)
const start=o.readUInt32LE(s+20),fn=o.subarray(start,start+o.readUInt32LE(s+16))
const wrapper=Buffer.from('8b4de48b5508e8060000008b4d088b11c3','hex')
const sec=b.readUInt32LE(60)+248,pos=4096+b.readUInt32LE(sec+8),end=pos+wrapper.length+fn.length
assert.equal(pos,0x4930a);assert(end<=4096+b.readUInt32LE(sec+16))
assert(!b.subarray(pos,end).some(Boolean))
const p=0x27c9f
assert.equal(b.toString('hex',p,p+5),'8b4d088b11')
wrapper.copy(b,pos);fn.copy(b,pos+wrapper.length);b.writeUInt32LE(end-4096,sec+8)
b[p]=0xe8;b.writeInt32LE(pos-p-5,p+1)
const live=fs.readFileSync(path)
assert(live.equals(b)||live.equals(fs.readFileSync('../../本地实测/英雄岛/WndSys.dll')))
if(!live.equals(b)&&process.argv[2]==='install')fs.writeFileSync(path,b)
assert(fs.readFileSync(path).equals(b));console.log(hash(b))
