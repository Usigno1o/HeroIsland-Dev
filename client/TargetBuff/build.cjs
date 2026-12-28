const fs=require('fs'),assert=require('node:assert/strict')
const b=fs.readFileSync('original.dll'),obj=fs.readFileSync('target.obj')
assert.equal(require('crypto').createHash('sha256').update(b).digest('hex'),'b99c3dcff5782f3f77124cdd2fec8007090897218fb7ace266ca8827d3327ec4')
const section=b.readUInt32LE(60)+248,start=0xc8900
assert.equal(obj.readUInt16LE(52),0)
const p=obj.readUInt32LE(40),code=obj.subarray(p,p+obj.readUInt32LE(36)),end=start+code.length
assert.equal(b.readUInt32LE(section+8),0xc788a)
assert(end<=0xc9000&&!b.subarray(start,end).some(Boolean))
function check(pos,hex){assert.equal(b.toString('hex',pos,pos+hex.length/2),hex)}
function call(pos,hex,target){
 check(pos,hex)
 b.fill(0x90,pos,pos+hex.length/2)
 b[pos]=0xe8;b.writeInt32LE(target-pos-5,pos+1)
}
const row=code.indexOf(Buffer.from('8b4df4894df8','hex'))
assert(row>0)
for(const [marker,to] of [[17,0x2d90],[34,0x29371],[51,0x3a574]]){
 const key=Buffer.alloc(4,marker),i=code.indexOf(key)
 assert(i>0&&i===code.lastIndexOf(key))
 code.writeInt32LE(to-start-i-4,i)
}
code.copy(b,start)
b.writeUInt32LE(end-4096,section+8)
// New per-window pointer array after the complete original object and a height field.
check(0x6e6f6,'6810010000')
b.writeUInt32LE(0x194,0x6e6f7)
for(const at of [0x3a26f,0x3a2d1,0x3a339,0x3a3a1,0x3a607,0x3a648,0x3a666,0x3a6a5]){
 check(at+3,'a0000000')
 b.writeUInt32LE(0x110,at+3)
}
for(const at of [0x3a24d,0x3a67b,0x3a699]){
 check(at+3,'08');b[at+3]=32
}
call(0x3a257,'8b45ec83c009508b4db08b118b4db0ff521c',start)
call(0x3a688,'8b4df4894df8',start+row)
fs.writeFileSync('WndMgr_New.dll',b)
console.log('TargetWnd 32 slots, layout offset',row,'bytes',code.length)
