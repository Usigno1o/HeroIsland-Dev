local data,day,fast,where,full={},27,999,138,false
local a=19630
local items,attached=0,0
function API_GetDatatime(i) return ({2026,12,day})[i] end
function API_GetServerID() return 1 end
function API_IsEctypeServer() return false end
function API_GetActorName(p) return 'test' end
function API_ActorIsOnline(p) return true end
function API_GetActorPosX(p) return where end
function API_GetActorPosY(p) return 312 end
function API_GetMonsterPosX(f) return 138 end
function API_GetMonsterPosY(f) return 312 end
function API_GetActorMapID(p) return 25 end
function API_GetMonsterMap(f) return 25 end
function API_GetMonsterID(f) return 11821 end
function API_RequestGetActorID() return a end
function API_VarDataGetNumber(p,save,k)
 assert(k<32768)
 if k==32711 then return 11821 end
 if k==32712 then return fast end
 return data[k] or 0
end
function API_VarDataSetNumber(p,save,k,v) assert(save==1 and k<32768);data[k]=v end
function API_GetAEmptyTaskPos() return 32701 end
function API_ClearTaskPos(p,id) assert(id==2901);data[32701]=0 end
local log={}
function API_TaskLogUpdate(p,id,t,k,v)
 assert(p==a and id==2901 and t==0 and k>=1 and k<=4)
 if k==4 then log={} end
 assert(k==4 or log[4])
 log[k]=v
end
local function checkRoute(n,s)
 local pos=n==3 and '25,140,310' or '25,166,351'
 local npc=n==3 and '11821' or '0'
 assert(log[4] and string.find(log[4],'NPCPos="'..pos..'"'))
 assert(string.find(log[4],'NpcID="'..npc..'"') and string.find(log[4],'IsFinish="'..s..'"'))
 local _,_,row=string.find(log[4],">([^<]+)</Task>")
 assert(row and string.find(row,n.."/3") and 55+string.len(row)*6+36<175)
 assert(log[1] and log[3] and string.find(log[2],n..'/3'))
 assert(string.find(log[2],n==3 and 'npcid="11821" mapid="25" x="140" y="310"' or 'npcid="0" mapid="25" x="166" y="351"'))
end
function API_UpdateTaskLeadEx(p,id,t,s,msg) assert(id==2901);lead=s;local _,_,num=string.find(msg,"(%d+)/3,");checkRoute(tonumber(num),s) end
function API_UpdateTaskNpcState() end
function API_TaskLogRemove() end
function API_RemoveTaskLead() end
function API_ResponseWrite(s) dialogue=s end
function API_ActorSendMsg() end
function API_AddLUAReqFunc() end
function API_CreateKillMonsterTrigger(p,m,num,team,single,id,call)
 assert(p==a and m==806003 and num==-1 and team==0 and id==2901 and call=='JsForest_Killed')
 attached=attached+1;return 12
end
function API_AcceptTask(p,id) assert(id==2901);JsForest_Accept(p,11821);return true end
function API_FinishTask(p,id) assert(id==2901);JsForest_Finish(p,11821);return true end
function API_ActorCanAddGoods() if full then return -1 end return 0 end
function API_ActorGetGoodsNum() return items end
function API_AddActorGoods(p,id,n) assert(p==a and id==102 and n==3);items=items+n;return n end
dofile('Forest.lua')
assert(JsForest_CanAccept(a+1,11821)==0 and JsForest_CanAccept(a,11111)==0)
where=1;JsForest_Take();assert(not data[2901]);where=138
JsForest_Title();assert(string.find(dialogue,'JsForest_Take'))
JsForest_Take();assert(string.find(dialogue,'x="166"'));JsForest_Take();assert(data[32701]==2901 and data[2901]==202612270 and attached==1)
JsForest_Killed(a,2901,806004);JsForest_Killed(a+1,2901,806003);assert(data[2901]==202612270)
JsForest_Killed(a,2901,806003)
JsForest_Logout(a);JsForest_Login(a);assert(data[2901]==202612271 and attached==2)
JsForest_Killed(a,2901,806003);JsForest_TurnIn();assert(items==0 and lead==1)
JsForest_Killed(a,2901,806003);JsForest_Killed(a,2901,806003);assert(data[2901]==202612273)
if not approvedFixture then
 JsForest_TurnIn();assert(items==0)
 print('PASS accept, re-login, kills, no turn-in without JS')
else
 JsForest_Tick();assert(lead==2);JsForest_Title();assert(string.find(dialogue,'JsForest_TurnIn'))
 full=true;JsForest_TurnIn();assert(items==0 and data[2901]==202612273)
 full=false;where=1;JsForest_TurnIn();assert(items==0);where=138
 JsForest_TurnIn();JsForest_TurnIn();assert(items==3 and data[29101]==20261227 and data[32701]==0)
 assert(JsForest_CanAccept(a,11821)==0)
 local file=assert(io.open("JavaScript/run/forest-19630-20261227.once","w"))
 file:write("91001");file:close()
 assert(JsForest_CanAccept(a,11821)==1)
 JsForest_Take();assert(data[2901]==202612270 and lead==1)
 JsForest_Killed(a,2901,806003);JsForest_Login(a)
 JsForest_Killed(a,2901,806003);JsForest_Killed(a,2901,806003)
 assert(lead==2 and JsForest_CanFinish(a,11821)==1)
 full=true;JsForest_TurnIn();full=false
 assert(data[2901]==0 and data[29101]==20261227 and items==3 and JsForest_CanAccept(a,11821)==0)
 print('PASS tracking, routes, rehearsal once, no payout')
 day=28;JsForest_Tick();JsForest_Take();JsForest_Killed(a,2901,806003);assert(data[2901]==202612281)
 day=29;JsForest_Tick();assert(data[2901]==202612290)
 JsForest_Giveup(a);assert(data[2901]==0 and data[32701]==0)
 print('PASS approved, bag full, duplicate, next day, midnight, abandon')
end
