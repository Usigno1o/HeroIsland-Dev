const fs=require('node:fs'), path=require('node:path'), assert=require('node:assert/strict')
const {execFileSync}=require('node:child_process')
const cwd=process.argv[2]
const run=path.join(cwd,'JavaScript','run')
assert.notEqual(path.resolve(run),path.resolve(__dirname,'run'))
const give=require('./items').createItems(run)
const file=name=>path.join(run,'item-'+name)
const grant={actorId:19630,goodsId:102,count:1,via:'bag',grantId:'bag-one'}
fs.writeFileSync(file('ledger.txt'),'G1\n')
function tick(mode){
 fs.writeFileSync(path.join(cwd,'rpc-test.lua'),String.raw`
local mode="${mode}"
local count=12
function API_GetServerID() return 1 end
function API_IsEctypeServer() return false end
function API_CreateTimerTriggerG() return 3 end
function API_ActorIsOnline(actor) return actor==19630 and mode~="offline" end
function API_GetActorName(actor) if mode=="wrong" then return "other" end return "test" end
function API_ActorCanAddGoods() if mode=="full" then return -1 end return 0 end
function API_ActorGetGoodsNum() return count end
function API_AddActorGoods(a,id,n,desc)
 assert(a==19630 and id==102 and n==1)
 if mode=="lost" then error("lost reply") end
 if mode~="unchanged" then count=count+1 end
 return 1
end
function API_SendActorMail(a,id,n,title,body)
 assert(a==19630 and id==102 and n==1 and title and body)
 return mode~="reject"
end
dofile("JavaScript/Bridge.lua")
SkyJsTick(0,0)
SkyJsTick(0,0)
`)
 execFileSync(path.join(cwd,'runner.exe'),[],{cwd,stdio:'inherit'})
}
async function check(key,via,mode,expected){
 const promise=give({...grant,via,grantId:key})
 tick(mode)
 const result=await promise
 assert.equal(result.status,expected)
 if(expected==='BAG_VERIFIED')assert.deepEqual([result.before,result.after],[12,13])
 console.log(key,via,expected)
}
async function main(){
 await assert.rejects(give({...grant,count:2}),/INVALID_GRANT/)
 await assert.rejects(give({...grant,actorId:7}),/INVALID_GRANT/)
 await check('bag-one','bag','full','BAG_FULL')
 await check('bag-one','bag','normal','BAG_VERIFIED')
 await check('bag-one','mail','normal','DUPLICATE')
 await check('mail-one','mail','offline','OFFLINE')
 await check('mail-one','mail','wrong','DENIED')
 await check('mail-one','mail','normal','MAIL_ACCEPTED')
 await check('mail-one','mail','normal','DUPLICATE')
 await check('mail-two','mail','reject','MAIL_REJECTED')
 await check('bag-two','bag','unchanged','UNCONFIRMED')
 await check('bag-three','bag','lost','UNCONFIRMED')
 await check('bag-three','bag','normal','DUPLICATE')
 assert.equal(fs.readFileSync(file('ledger.txt'),'utf8').match(/ CLAIM /g).length,5)
 console.log('PASS isolated item tests')
}
main().catch(e=>{console.error(e);process.exitCode=1})
