// Build only into a new sibling. No hard links to live game data.
const fs=require('fs'),path=require('path'),crypto=require('crypto'),assert=require('assert/strict')
process.chdir(__dirname)
const dest='../统一客户端',game=dest+'/Game',store=dest+'/Profiles'
const names=['英雄岛CEF','英雄岛','英雄岛宽屏','英雄岛大字','英雄岛内嵌']
const skip=/(^|\/)(\.svn|\.git|Log|Replay|Screenshots|temp|TenioLog|InsideProfile|cef-cache|cef-rpc-cache)(\/|$)|\.(bak|lnk|log|dmp|tmp|tts|before-bot-order)$|^英雄岛单机登录器\.exe$|^QQ英雄岛卸载\.exe$|^config\.ini$|^Data\/Scp\/GameSetting\.ini$|^Data\/GM\/DebugLog.txt$|^Data\/WebUI\/SkyPanel.exe$/i
function walk(dir,prefix=''){
 let files=[]
 for(const e of fs.readdirSync(dir+'/'+prefix,{withFileTypes:true})){
  const key=prefix+e.name
  if(skip.test(key))continue
  if(e.isDirectory())files.push(...walk(dir,key+'/'))
  else if(e.isFile())files.push(key)
 }
 return files
}
function hash(f){
 const h=crypto.createHash('sha256'),fd=fs.openSync(f,'r'),buf=Buffer.allocUnsafe(1024*1024)
 try{let n;while((n=fs.readSync(fd,buf))>0)h.update(buf.subarray(0,n))}finally{fs.closeSync(fd)}
 return h.digest('hex')
}
function copy(f,to){
 fs.mkdirSync(path.dirname(to),{recursive:true})
 fs.copyFileSync(f,to,fs.constants.COPYFILE_EXCL)
}
const dirs=names.map(n=>'../'+n+'/')
const files=dirs.map(d=>new Set(walk(d)))
const keys=[...new Set(files.flatMap(x=>[...x]))].sort()
const table=[]
fs.mkdirSync(dest);fs.mkdirSync(store);fs.mkdirSync(game)
for(const k of keys){
 const sources=dirs.map((d,i)=>files[i].has(k)?d+k:null)
 const present=sources.filter(Boolean),base=present[0]
 const web=k.startsWith('Data/WebUI/')
 const unique=web&&present.length===1
 const st=fs.statSync(base)
 const common=unique||present.length===5&&present.every(f=>{
  const s=fs.statSync(f)
  return s.size===st.size&&s.mtimeMs===st.mtimeMs&&!/\.(exe|dll|res|scp|bmp|js|html)$/i.test(k)
 })
 if(common){copy(base,game+'/'+k);continue}
 const sums=sources.map(f=>f?hash(f):'-')
 if(new Set(sums).size!==1){
  table.push([k,...sums].join('\t'))
  sources.forEach((f,i)=>{if(f&&!fs.existsSync(store+'/'+sums[i]))copy(f,store+'/'+sums[i])})
 }
 if(sources[0])copy(sources[0],game+'/'+k)
}
for(const dir of ['Log','Replay','Screenshots','temp','TCLS/TenioLog'])fs.mkdirSync(game+'/'+dir,{recursive:true})
const ini=fs.readFileSync(dirs[0]+'config.ini','latin1').replace(/^((?:USERNAME|PASSWORD|LOGIN)\s*=)[^\r\n]*/gim,'$1')
fs.writeFileSync(game+'/config.ini',ini,'latin1')
const settings=fs.readFileSync(dirs[0]+'Data/Scp/GameSetting.ini','latin1')
fs.writeFileSync(game+'/Data/Scp/GameSetting.ini',settings.match(/^\[HeroIsland\][^\[]*/im)?.[0]||'[HeroIsland]\r\n','latin1')
assert(table.some(l=>l.startsWith('MapView.dll\t')))
fs.writeFileSync(dest+'/profiles.tsv',table.join('\n')+'\n','utf8')
copy('servers.json',dest+'/servers.json')
console.log(keys.length,table.length,table.map(l=>l.split('\t')[0]))

