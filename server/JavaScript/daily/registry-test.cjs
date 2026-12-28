'use strict'
const assert=require('node:assert/strict'),fs=require('node:fs')
const {registry,decide,serve,periodKey}=require('./registry')
const {compile}=require('./build.cjs')
const r=registry()
require('./definitions')({quest:r})
const q=r.list[0]
const runtime=require('../runtime').createRuntime(null,'JavaScript/run')
let api
runtime.install(game=>{api=game.quest;require('../server/daily')(game)})
assert.throws(()=>api.register(q),/REGISTRATION_CLOSED/)
assert.throws(()=>runtime.install(game=>game.quest.register({...q,goal:2})),/BUILD_MISMATCH/)
const weekly={...q,id:92001,period:'weekly',nativeId:2902,dayKey:29102,prefix:'JsWeek',goal:12,monster:806004}
const monthly={...q,id:93001,period:'monthly',nativeId:2903,dayKey:29103,prefix:'JsMonth',enabled:false}
for(const bad of [{id:91001},{prefix:q.prefix},{nativeId:2901},{dayKey:29101},{short:'xxxxxxxxxxxx'},{goal:100},{name:'<bad>'},{prefix:'JsBad()'}]){
 assert.throws(()=>r.register({...weekly,...bad}))
}
r.register(weekly);r.register(monthly)
const mon=new Date(2026,11,28,12)
assert.equal(periodKey(20261228,'weekly'),periodKey(20270103,'weekly'))
assert.notEqual(periodKey(20261227,'weekly'),periodKey(20261228,'weekly'))
assert.equal(decide(r.list[1],'Q1 92001 19630 20261228 806004 12 20261227 END',mon).ready,true)
assert.equal(decide(r.list[1],'Q1 92001 19630 20261228 806004 12 20261228 END',mon),null)
assert.equal(decide(r.list[2],'Q1 93001 19630 20261228 806003 3 20261201 END',mon),null)
assert.equal(decide(r.list[2],'Q1 93001 19630 20261228 806003 3 20261130 END',mon).ready,true)
if(!require('node:path').basename(process.cwd()).startsWith('check-'))throw Error('fixture only')
const {lua}=compile(r.list)
fs.writeFileSync('multi.utf8',lua)
const dir='JavaScript/run'
fs.writeFileSync(dir+'/quest-92001-19630-request.txt','Q1 92001 19630 20261228 806004 12 20261227 END')
serve(r.list[1],dir,mon)
const fixture=fs.readFileSync('../check.lua','ascii').split('function API_GetAEmptyTaskPos')[0]
fs.writeFileSync('rpc-test.lua',fixture+String.raw`
function API_AddLUAReqFunc() end
local ticks=dofile('multi.lua')
assert(type(ticks[2901])=='function' and type(ticks[2903])=='function')
function API_TaskLogUpdate() end
function API_UpdateTaskNpcState() end
function API_UpdateTaskLeadEx() end
function API_ActorSendMsg() end
function API_GetAEmptyTaskPos() return 32702 end
function API_CreateKillMonsterTrigger() return 42 end
function API_ClearTaskPos() end
function API_RemoveTaskLead() end
function API_TaskLogRemove() end
function API_ActorGetGoodsNum() return items end
function API_AddActorGoods(p,id,n) items=items+n;return n end
assert(JsMonth_CanAccept(a,11821)==0)
data[29102]=20261227
assert(JsWeek_CanAccept(a,11821)==0)
day=28
assert(JsWeek_CanAccept(a,11821)==1)
JsWeek_Accept(a,11821)
for n=1,12 do JsWeek_Killed(a,2902,806004) end
assert(data[2902]==2026122812 and not data[2901])
assert(JsWeek_CanFinish(a,11821)==1)
JsWeek_Finish(a,11821)
JsWeek_Finish(a,11821)
assert(items==3 and data[29102]==20261228)
data[2902]=2026122805
data[2903]=2026122802
function API_GetDatatime(i) return ({2027,1,3})[i] end
ticks[2902]();ticks[2903]()
assert(data[2902]==2027010305 and data[2903]==2027010300)
function API_GetDatatime(i) return ({2027,1,4})[i] end
ticks[2902]()
assert(data[2902]==2027010400)
print("PASS isolated simultaneous quests, Monday, month, disabled intake, single reward")
`)
