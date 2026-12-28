// Only plain numeric equipment effects. Unknown effects make an item ineligible.
const fs=require('node:fs'),path=require('node:path')
const file=path.resolve(__dirname,'../server/Server1/Scp/Effect.scp')
const text=new TextDecoder('gbk').decode(fs.readFileSync(file))
const effects=Array(65536).fill('{}')
for(const [,id,key,value] of text.matchAll(/Object (?:生命|能量|基础防御|暴击抵抗|(?:物理|火药|魔法)(?:攻击|类型防御|类型暴击))＋\d+ = (\d{4,5})\s*\{\s*Params\s*=\s*(\d+),\s*(\d+)\s*(?=Des|\})/g)){
 if(+id>=effects.length||+value>65535||+key>255)continue
 if(effects[id]!=='{}')throw Error('Duplicate effect '+id)
 effects[id]='{'+key+','+value+'}'
}
if(!effects[1553].startsWith('{9,')||!effects[1554].startsWith('{9,'))throw Error('Check equipment effect format')
fs.writeFileSync(path.join(__dirname,'build/gear-effects.inc'),effects.join(',\n'))
