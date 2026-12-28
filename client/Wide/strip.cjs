const fs=require('fs'),assert=require('assert/strict'),hash=b=>require('crypto').createHash('sha256').update(b).digest('hex').toUpperCase()
module.exports=function upgrade(b,dy){
 const sha=dy===100?'17F6D4E4CCA711181231EBD2C2FE87D878475301D05B9AE482DBA647F28F7E24':'B06959FAF158DC5882138EEDDC6211D53524CB2BBCBDA08CC152ED78D4F607C1'
 assert([100,200].includes(dy));assert.equal(hash(b),sha)
 const p=0x183cf,sec=b.readUInt32LE(60)+248,end=4096+b.readUInt32LE(sec+8)
 assert.equal(b.toString('hex',p,p+6),'8b45e083c024')
 // CVipWnd::Create, immediately before the first SetWindowPos(m_rcWnd).
 const add=Buffer.from('8b45e083c0248140040000000081400c00000000c3','hex')
 add.writeInt32LE(dy,9);add.writeInt32LE(dy,16)
 assert(end+add.length<=4096+b.readUInt32LE(sec+16))
 assert(!b.subarray(end,end+add.length).some(Boolean))
 add.copy(b,end);b.writeUInt32LE(end+add.length-4096,sec+8)
 b[p]=232;b.writeInt32LE(end-p-5,p+1);b[p+5]=144
 return b
}
if(require.main===module){
 process.chdir(__dirname)
 for(const [name,dy,folder] of [['notebook',100,'英雄岛大字'],['panels',200,'英雄岛宽屏']]){
 const dir='../../build/HUD/'+name+'/',bak=dir+'ChatClient.beforeStrip.dll'
 if(!fs.existsSync(bak))fs.copyFileSync(dir+'ChatClient.dll',bak,fs.constants.COPYFILE_EXCL)
 const before=fs.readFileSync(bak),after=module.exports(Buffer.from(before),dy)
 const path='../../本地实测/'+folder+'/ChatClient.dll',live=fs.readFileSync(path)
 assert(live.equals(before)||live.equals(after))
 fs.writeFileSync(dir+'ChatClient.dll',after)
 console.log(name,hash(after))
 if(process.argv[2]==='install'&&!live.equals(after)){
  const fd=fs.openSync(path,'r+')
  try{assert.equal(fs.writeSync(fd,after),after.length);assert(fs.readFileSync(path).equals(after))}
  catch(e){fs.writeSync(fd,before,0,before.length,0);throw e}finally{fs.closeSync(fd)}
 }
 }
}
