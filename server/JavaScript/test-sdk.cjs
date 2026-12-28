'use strict'
const fs=require('node:fs'),path=require('node:path'),assert=require('node:assert/strict')
const {execFileSync}=require('node:child_process')
const cwd=fs.realpathSync(process.argv[2]),dir=path.join(cwd,'JavaScript/run')
assert.match(path.basename(cwd),/^check-sdk-/)
const file=f=>path.join(dir,f)
fs.writeFileSync(file('item-ledger.txt'),'G1\n')
fs.writeFileSync(file('kill-one.txt'),'done')
const lua=String.raw`
function API_GetServerID() return 1 end
function API_IsEctypeServer() return false end
function API_ActorIsOnline(a) return a==19630 end
function API_GetActorName() return "test" end
function API_ActorGetPropNum(a,k) return k*100 end
function API_GetActorExpLevel() return 88 end
function API_GetActorMapID() return 25 end
function API_GetMapConfigID() return 25 end
function API_GetActorPosX() return 10 end
function API_GetActorPosY() return 20 end
function API_ActorIsDying() return false end
function API_IsBlockTile() return false end
function API_CreateMonster(map,id,x,y) assert(id==806003 and x==12 and y==18);return 471 end
function API_GetMonsterID() return 806003 end
function API_GetMonsterPosX() return 12 end
function API_GetMonsterPosY() return 18 end
function API_ActorGetGoodsNum() return goods or 7 end
function API_ActorCanAddGoods() return 0 end
function API_AddActorGoods() goods=8;return 1 end
function API_SendActorMail() return true end
function API_GetDatatime(i) return ({2026,12,28})[i] end
function API_VarDataGetNumber() return 0 end
function API_UpdateTaskNpcState() questTick=true end
function API_FindTask(id) return id==2901 end
function API_AddLUAReqFunc() end
function API_CreateTimerTriggerG() return 1 end
function API_CreateKillMonsterTrigger(a,m,n,p,s,t,fn) assert(fn=="SkyV2Kill");return 21 end
function API_ActorSendMsg(a,k,msg)
 assert(msg==string.char(196,227,186,195).."!")
end
function API_TraceError(err) error(err) end
assert(loadfile("Main.lua"))
assert(loadfile("UseLiBaoItem.lua"))
dofile("BossWatch.lua")
SkyJsTick(0,0)
assert(SkyV2Trigger==21 and questTick)
SkyJsTick(0,0)
`
function engine(extra=''){
 fs.writeFileSync(path.join(cwd,'rpc-test.lua'),lua+extra)
 execFileSync(path.join(cwd,'runner.exe'),[],{cwd,stdio:'inherit'})
}
const {transport}=require('./transport'),{createRuntime}=require('./runtime')
const rpc=transport(dir,async()=>engine())
const rt=createRuntime(null,dir,null,rpc)
async function test(){
 let game,login=0,kills=0,npc=0,use=0,activity=0
 const register=g=>{
  game=g
  g.on('player.login',()=>login++)
  g.drop.register({key:'sample',monsterId:806003,goodsId:102})
  g.drop.onKill(806003,()=>kills++)
  g.npc.onClick(11821,()=>npc++)
  g.item.onUseRequest(102,()=>use++)
  g.daily('test','20:00',()=>activity++)
 }
 rt.install(register)
 const player=game.player(19630)
 assert.throws(()=>game.player(1))
 assert.throws(()=>game.state.set('../bad',1))
 assert.deepEqual(await player.snapshot(),{id:19630,mapId:25,x:10,y:20,level:88,hp:200,maxHp:300})
 assert.equal(await player.count(102),7)
 await player.message('你好!')
 await assert.rejects(player.message('💊'))
 assert.equal((await game.getBossStatus(850022)).status,'unknown')
 assert.equal((await game.monster.spawnNear(19630,806003)).instanceId,471)
 assert.equal((await rpc('spawn','1 806003')).status,'INVALID')
 for(const [via,key,status] of [['bag','demo','BAG_VERIFIED'],['mail','demo','DUPLICATE'],['mail','demo2','MAIL_ACCEPTED']]){
  assert.equal((await player.give({goodsId:102,count:1,via,grantId:key})).status,status)
 }
 game.state.set('counter',{v:7})
 engine('SkyV2Event("login",19630);SkyV2Event("login",9);SkyV2Kill(19630,-1,806003,25,10,20);SkyV2Event("npc",19630,11821);SkyV2Event("use",19630,102)')
 const now=new Date(2026,11,27,20).getTime()
 await rt.tick(now)
 rt.install(register)
 await rt.tick(now+1000)
 assert.deepEqual([login,kills,npc,use,activity],[1,1,1,1,1])
 assert.match(fs.readFileSync(file('item-ledger.txt'),'ascii'),/drop-sample-e\d+ bag BAG_VERIFIED/)
 assert.equal(game.state.get('counter').v,7)
 await assert.rejects(player.snapshot(),/INACTIVE/)
 await rt.tick(now+86400000)
 assert.equal(activity,2)
 console.log('PASS V2 engine, GBK, player, spawn, bag/mail, events, persistence, schedule, reload')
}
test().catch(e=>{console.error(e);process.exitCode=1})
