'use strict'
const fs=require('node:fs'),path=require('node:path'),assert=require('node:assert/strict')
const {execFileSync}=require('node:child_process')
const cwd=process.argv[2], dir=path.join(cwd,'JavaScript','run')
assert.notEqual(path.resolve(dir),path.resolve(__dirname,'run'))
const file=f=>path.join(dir,f)
const runner=path.join(cwd,'runner.exe')
const tick=extra=>{
 fs.writeFileSync(path.join(cwd,'rpc-test.lua'),`
function API_GetServerID() return 1 end
function API_IsEctypeServer() return false end
function API_ActorIsOnline(id) return id==19630 end
function API_GetActorName() return "test" end
function API_CreateTimerTriggerG() return 1 end
local triggers=0
function API_CreateKillMonsterTrigger(a,m,n,team,single,t,fn)
 assert(a==19630 and m==806003 and n==-1 and team==0 and t==-1 and fn=="SkyJsKilled")
 triggers=triggers+1
 return 99
end
function API_DestroyTrigger(a,t,i) assert(i==99);triggers=triggers-1 end
local count=1
function API_ActorCanAddGoods() return 0 end
function API_ActorGetGoodsNum() return count end
function API_AddActorGoods(a,m,n) assert(a==19630 and m==102 and n==1);count=count+1;return 1 end
dofile("JavaScript/Bridge.lua")
SkyJsTick(0,0)
`+extra)
 execFileSync(runner,[],{cwd,stdio:'inherit'})
}
async function main(){
 tick(`SkyJsTick(0,0)
 assert(triggers==1)
 SkyJsKilled(100,-1,806003,25,112,102)
 SkyJsKilled(19630,-1,806004,25,112,102)
 assert(not io.open("JavaScript/run/kill-one.txt","r"))
 SkyJsKilled(19630,-1,806003,25,112,102)
 SkyJsKilled(19630,-1,806003,25,113,103)
 SkyJsTick(0,0)
 assert(triggers==0)`)
 const give=require('./items').createItems(dir)
 const rt=require('./runtime').createRuntime(null,dir,grant=>{
   const pending=give(grant)
   tick('assert(count==2 and triggers==0)')
   return pending
 })
 const install=()=>rt.install(require('./forest-demo'))
 install()
 await rt.tick(1)
 const receipt=JSON.parse(fs.readFileSync(file('kill-one.receipt')))
 assert.equal(receipt.event.tileX,112)
 assert.equal(receipt.result.status,'BAG_VERIFIED')
 install()
 await rt.tick(5000)
 assert.equal(fs.readFileSync(file('item-ledger.txt'),'utf8').split('forest-kill-one bag CLAIM').length,2)
 console.log('PASS kill filtering, reloading, one verified potion')
}
main().catch(e=>{console.error(e);process.exitCode=1})
