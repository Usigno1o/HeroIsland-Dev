const fs=require('node:fs'),path=require('node:path')
const source=fs.readFileSync(path.resolve(__dirname,'../server/Server1/Scp/npcshop.scp'),'latin1')
const shops=new Map()
let map,id,currency,tab
for(const line of source.split(/\r?\n/)){
 const m=/^\s*(MapID|MonsterID|TypeID|CurrencyFormat|Goods)\s*=\s*([\d, ]+)/.exec(line)
 if(!m)continue
 const [,key,v]=m
 if(key==='MapID'){map=Number(v);id=0}
 if(key==='MonsterID'){id=Number(v);currency=tab=-1}
 if(key==='CurrencyFormat')currency=Number(v)
 if(key==='TypeID')tab=Number(v)
 if(key!=='Goods'||!id||!map)continue
 const k=map+','+id
 const goods=v.split(',').map(Number)
 shops.set(k,shops.get(k)||currency===3&&tab===1&&goods.includes(102)&&goods.includes(202))
}
for(const field of [25,10,98]){
 const list=[...shops].filter(([k])=>k.startsWith(field+','))
 console.log('field',field,list)
 if(!list.some(([,p])=>p))throw Error('No potion vendor on '+field)
}
fs.writeFileSync(path.join(__dirname,'build/town.inc'),[...shops].map(([k,p])=>'{'+k+','+p+'},').join('\n'))
