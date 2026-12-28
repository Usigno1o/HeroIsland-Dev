'use strict'
const fs=require('node:fs')
const path=require('node:path')
const {createHash}=require('node:crypto')
const bots=require('../server/PlayerBot/bots.cjs')
const {compile}=require('../server/PlayerBot/manager.cjs')
const profiles=compile(bots)
const digest=createHash('sha256')
for(const p of profiles) digest.update(p.name+'\0'+p.ini+'\0')
const version=profiles.length+'-'+digest.digest('hex').slice(0,12)
const target=path.resolve(__dirname,'../dist',version,'server/Server1')
fs.mkdirSync(target,{recursive:true})
for(const {name,ini} of profiles){
 const file=path.join(target,name+'.profile.ini')
 if(!fs.existsSync(file)) fs.writeFileSync(file,ini,{flag:'wx'})
 if(fs.readFileSync(file,'utf8')!==ini) throw Error('Output already modified: '+file)
}
console.log('Generated '+profiles.length+' profiles in '+target)
