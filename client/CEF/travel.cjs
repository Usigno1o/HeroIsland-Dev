const fs=require('fs'),assert=require('assert/strict'),crypto=require('crypto')
const dll=fs.readFileSync('../本地实测/英雄岛CEF/InteractClient.dll')
assert.equal(crypto.createHash('sha256').update(dll).digest('hex'),'509dea1f20b99b2b914737ba7205a15c39d5c67e4efd9e0d983474c8c7dd53d3')
assert.equal(dll.readUInt32LE(0x52cdc),0x1003fafd)
const lua=new TextDecoder('gbk').decode(fs.readFileSync('../本地实测/server/Server1/Scp/Lua/Other/CuanSongFuWu.lua'))
assert(lua.includes('href="CuanSongFuWu?1=1&2='))
const rows=lua.match(/^LianBang_GoToAddress_Tab\s*=\s*\{([^]*?)^\}/m)[1].split(/\r?\n/).map(l=>l.trim()).filter(l=>l&&!l.startsWith('--'))
const destinations=[]
rows.forEach((l,i)=>{
 const m=l.match(/^\{AddrName = "([^"]+)", AddrMapID = (\d+), AddrLocX = (\d+), AddrLocY = (\d+),.*\},?$/)
 assert(m,l)
 if(!l.includes('NpcID')){
  assert.equal(+m[2],2)
  destinations.push({id:i+1,name:m[1].replace(/[\[\]]/g,'').trim(),x:+m[3],y:+m[4]})
 }
})
let html=fs.readFileSync('../界面原型/天空城传送.html','utf8')
const data=JSON.parse(html.match(/const data=(.*?), \$=id/)[1])
const ids=data.map(d=>destinations.find(t=>d.name===t.name&&d.x===t.x&&d.y===t.y).id)
assert.equal(new Set(ids).size,17);assert.equal(destinations.length,17)
assert.deepEqual(ids,[1,2,3,7,12,15,18,20,23,25,27,29,33,34,35,36,37])
console.log(ids.map((id,i)=>id+' '+data[i].name).join(' / '))
html=html.replace('离线预览','测试服').replace('模拟传送 →','开始传送 →').replace(/\$\('go'\).onclick=.*/, `
let generation=0,busy=false,allowed=false,playerTimer
window.stopPlayer=()=>{clearTimeout(playerTimer);++generation}
async function showPlayer(current){
 let p
 try{p=await Game.getPlayerInfo()}catch{}
 if(current!==generation)return
 const map=p?.mapId
 allowed=[2,40,41].includes(map)||(map>=62&&map<=69)
 $('go').disabled=busy||!allowed||!data[picked]
 const label=$('player')
 label.textContent=p?p.name+' · '+p.level+'级　生命 '+p.hp+'/'+p.maxHp:'联邦 · 测试服'
 $('location').textContent=p?p.mapName+'　X '+p.x+'　Y '+p.y+(allowed?'　·　免费传送':'　·　仅限天空城区域'):'传送服务　✦　免费'
 playerTimer=setTimeout(()=>showPlayer(current),500)
}
window.prepareTravel=async()=>{
 allowed=false;clearTimeout(playerTimer);const current=++generation;showPlayer(current)
 busy=true
 $('go').disabled=true
 try{
  const [list,size]=await Promise.all([Game.getDestinations(),Game.getViewport()])
  if(current!==generation)return
  if(!data.length)picked=1
  data.splice(0,data.length,...list)
  document.documentElement.dataset.viewport=size.width+'x'+size.height
  busy=false;render()
 }catch{if(current===generation)$('info').textContent='读取失败，请打开原卷轴'}
}
$('go').onclick=async e=>{
 const d=data[picked],current=generation
 if(!e.isTrusted||busy||!allowed||!d||$('go').disabled)return
 busy=true;$('go').disabled=true
 $('info').textContent='请求中，请保持原地不动'
 try{
  await Game.teleport(d.id)
  if(current===generation)$('info').textContent='请求已发出，请留意游戏提示'
 }catch{
  if(current===generation)$('info').textContent='未收到确认，请打开原卷轴查看'
 }
}`)
html=html.replace(JSON.stringify(data),'[]').replace('<script>','<script src="game.js"></script><script>').replace("$('go').disabled=!d","$('go').disabled=busy||!allowed||!d")
html=html.replace('<small>联邦 · 测试服</small>','<small id="player" style="display:block;max-width:285px;overflow:hidden;text-overflow:ellipsis;white-space:nowrap;letter-spacing:0;font-size:13px">联邦 · 测试服</small>').replace('<div>传送服务','<div id="location" style="white-space:nowrap;overflow:hidden;text-overflow:ellipsis;max-width:310px">传送服务')
const catalog=data.map((d,i)=>({...d,id:ids[i]}))
fs.writeFileSync('Catalog.cs','\ufeffstatic class Catalog { public static readonly int[] Ids={'+ids.join(',')+'}; public const string Json=@"'+JSON.stringify(catalog).replaceAll('"','""')+'"; }\n','utf8')
assert(html.includes('window.prepareTravel')&&!html.includes('预览完成'))
new Function(html.split('<script>')[1].split('</script>')[0])
const view=fs.readFileSync('boss-view.html','utf8')
new Function(view.split('<script>')[1].split('</script>')[0])
fs.writeFileSync('index.html',html.replace('</html>',()=>view+'</html>'))
fs.writeFileSync('Travel.inc',ids.map(id=>'case '+id+': return "CuanSongFuWu?1=1&2='+id+'";').join('\n')+'\n')





