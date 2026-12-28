const fs=require('fs'), assert=require('assert/strict'),hash=b=>require('crypto').createHash('sha256').update(b).digest('hex').toUpperCase()
process.chdir(__dirname)
for(const [name,dy,folder,launcher,sha] of [
 ['notebook',100,'英雄岛大字','notebookFix','34896610C487DB9AEC5CD9658B1BDD81A003FEAA20D64472E97A5D20A7BFFD82'],
 ['panels',200,'英雄岛宽屏','fix','F20FAC36933CC88C799BF1455BF6DB4C81DCA36718B310630D9E2E54F51EF7CA']]){
 const dir='../../build/HUD/'+name+'/',path='../../本地实测/'+folder+'/ChatClient.dll',bak=dir+'ChatClient.beforeDynamic.dll'
 if(!fs.existsSync(bak)){assert.equal(hash(fs.readFileSync(path)),sha);fs.copyFileSync(path,bak,fs.constants.COPYFILE_EXCL)}
 const b=fs.readFileSync(bak);assert.equal(hash(b),sha)
 const obj=fs.readFileSync('dynamic'+dy+'.obj'),start=obj.readUInt32LE(40),code=obj.subarray(start,start+obj.readUInt32LE(36))
 assert.equal(obj.readUInt16LE(52),0)
 const sec=b.readUInt32LE(60)+248,end=4096+b.readUInt32LE(sec+8)
 assert.equal(end,0x2b1ae);assert(end+code.length<=4096+b.readUInt32LE(sec+16));assert(!b.subarray(end,end+code.length).some(Boolean))
 code.copy(b,end);b.writeUInt32LE(end+code.length-4096,sec+8)
 function hook(p,orig,n){
 const len=orig.length/2
 assert.equal(b.toString('hex',p,p+len),orig)
 assert.equal(code[n*5],233)
 b.fill(144,p,p+len);b[p]=232;b.writeInt32LE(end+5*n-p-5,p+1)
 }
 hook(0x16367,'e80f4e010090',0);hook(0x1754e,'e8283c010090',1)
 hook(0x1857d,'894dfc8b4508',2);hook(0x186ee,'c7426801000000',3);hook(0x18622,'c7406800000000',4)
 for(const p of [0x16549,0x176f0]){
 assert.equal(b.toString('hex',p,p+6),'8b480c83c124')
 b[p]=185;b.writeUInt32LE(602+dy,p+1);b[p+5]=144
 }
 const final=hash(b),live=hash(fs.readFileSync(path))
 assert(live===sha||live===final)
 fs.writeFileSync(dir+'ChatClient.dynamic.dll',b)
 console.log(folder,final,live===final?'installed':'staged')
 const f=launcher+'.cjs',source=fs.readFileSync(f,'utf8')
 if(process.argv[2]==='enable'&&!source.includes(final)){
 const old="if(name==='ChatClient.dll'&&hash(live)==='"+sha+"')continue"
 assert(source.includes(old))
 fs.writeFileSync(f+'.beforeDynamic',source,{flag:'wx'})
 fs.writeFileSync(f,source.replace(old,"if(name==='ChatClient.dll'&&hash(live)==='"+final+"')continue\n if(name==='ChatClient.dll'&&hash(live)==='"+sha+"'){const updated=fs.readFileSync('"+dir+"ChatClient.dynamic.dll');assert.equal(hash(updated),'"+final+"');files.push({path,live,b:updated});continue}"))
 }
}


