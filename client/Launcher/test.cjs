const fs=require('fs'),path=require('path'),crypto=require('crypto'),assert=require('assert/strict'),cp=require('child_process')
process.chdir(__dirname)
const dir='../统一客户端/',test=fs.mkdtempSync('./check-')+'/'
const profiles=['英雄岛CEF','英雄岛','英雄岛宽屏','英雄岛大字','英雄岛内嵌']
const rows=fs.readFileSync(dir+'profiles.tsv','utf8').trim().split(/\r?\n/).map(x=>x.split('\t'))
const hash=f=>fs.existsSync(f)?crypto.createHash('sha256').update(fs.readFileSync(f)).digest('hex'):'-'
function copy(key){fs.mkdirSync(path.dirname(test+key),{recursive:true});fs.copyFileSync(dir+key,test+key)}
for(const [file,...sums] of rows){
 assert.equal(sums.length,5)
 profiles.forEach((name,i)=>{
  assert.equal(hash('../'+name+'/'+file),sums[i],name+file)
  if(sums[i]!=='-')assert.equal(hash(dir+'Profiles/'+sums[i]),sums[i])
 })
 assert.equal(hash(dir+'Game/'+file),sums[0])
 if(sums[0]!=='-')copy('Game/'+file)
}
for(const key of ['Game/config.ini','servers.json','英雄岛启动器.exe'])copy(key)
fs.cpSync(dir+'Profiles',test+'Profiles',{recursive:true})
fs.writeFileSync(test+'launcher-test.flag','')
function run(){
 const r=cp.spawnSync(path.resolve(test+'英雄岛启动器.exe'),['--check'],{windowsHide:true,timeout:30000})
 if(r.error)throw r.error
 return r.status
}
const status=run()
if(status)console.log(fs.readFileSync(test+'check-error.txt','utf8'))
assert.equal(status,0)
const map=rows.find(a=>a[0]==='MapView.dll')
const log=fs.readFileSync(test+'check.txt','utf8').trim().split(/\r?\n/)
assert.deepEqual(log.map(l=>l.split(' ')[1]),map.slice(1).concat(map[1]))
for(const [f,sum] of rows)assert.equal(hash(test+'Game/'+f),sum)
console.log('PASS',log.map(l=>l.split(' ')[0]),rows.length,'files and INI')
for(const [ip,port] of [['127.0.0.1',0],['1.2.3.999',4203],['127.0.0.1',65536]]){
 fs.writeFileSync(test+'servers.json',JSON.stringify({defaultProfile:'cef',servers:[{name:'bad',ip,port}]}))
 assert.equal(run(),1)
}
copy('servers.json')
fs.writeFileSync(test+'Game/MapView.dll','unknown version')
assert.equal(run(),1)
assert.equal(fs.readFileSync(test+'Game/MapView.dll','utf8'),'unknown version')
console.log('PASS invalid address, ports, unknown version preserved',test)
