-- Engine callbacks are synchronous. Only store raw progress here.
local dir="JavaScript/run/"
local function today() return API_GetDatatime(1)*10000+API_GetDatatime(2)*100+API_GetDatatime(3) end
local function get(k) return API_VarDataGetNumber(PLAYER,1,k) end
local function set(k,v) API_VarDataSetNumber(PLAYER,1,k,v) end
local function allowed(a)
 return a==PLAYER and API_GetServerID()==1 and not API_IsEctypeServer() and API_GetActorName(a)=="test"
end
local function near(a)
 if not allowed(a) or API_VarDataGetNumber(a,0,32711)~=NPC then return false end
 local fast=API_VarDataGetNumber(a,0,32712)
 if fast<=0 or API_GetMonsterID(fast)~=NPC or API_GetMonsterMap(fast)~=API_GetActorMapID(a) then return false end
 local x=API_GetActorPosX(a)-API_GetMonsterPosX(fast)
 local y=API_GetActorPosY(a)-API_GetMonsterPosY(fast)
 return x*x+y*y<=64
end
local function period(day)
 if day<=0 then return 0 end
 if PERIOD=="daily" then return day end
 if PERIOD=="monthly" then return math.floor(day/100) end
 -- Gregorian days since a March-based epoch. Monday starts the week.
 local y=math.floor(day/10000)
 local m=math.mod(math.floor(day/100),100)
 if m<=2 then y=y-1;m=m+12 end
 local days=365*y+math.floor(y/4)-math.floor(y/100)+math.floor(y/400)+math.floor((153*(m-3)+2)/5)+math.mod(day,100)-719469
 return math.floor((days+3)/7)
end
local function unclaimed() return period(get(DAYKEY))<period(today()) end
local function progress()
 local raw=get(ID)
 if raw==0 then return -1 end
 if period(math.floor(raw/SCALE))~=period(today()) then return 0 end
 local n=math.mod(raw,SCALE)
 if n<0 or n>GOAL then return 0 end
 return n
end
local function ref(n)
 return string.format("Q1 %d %d %d %d %d %d",JSID,PLAYER,today(),MOB,n,get(DAYKEY))
end
-- A single local rehearsal ticket is valid only after this actor has already claimed today.
local function rehearsal()
 return JSID==91001 and today()==20261227 and get(DAYKEY)==today()
end
local ticket=dir.."forest-19630-20261227.once"
local function available()
 local f=io.open(ticket,"r")
 if not f then return false end
 local ok=f:read(32)=="91001"
 f:close()
 return ok
end
local function approved(n)
 if rehearsal() then return n==GOAL end
 if n~=GOAL or not unclaimed() then return false end
 local f=io.open(dir..CHANNEL.."-result.txt","r")
 if not f then return false end
 local line=f:read(150)
 f:close()
 return line==ref(n).." "..ITEM.." "..QTY.." END"
end
local function request(n)
 local f=io.open(dir..CHANNEL.."-request.txt","w")
 if f then f:write(ref(n).." END");f:close() end
end
local function trace(s)
 local f=io.open(dir.."daily.log","a")
 if f then f:write(os.time()," ",JSID," ",s,"\n");f:close() end
end
local function notify(s) API_ActorSendMsg(PLAYER,3,s) end
local ready=false
local function display(n)
 ready=approved(n)
 local t=TRACK[ready and GOAL+1 or n]
 -- Native TaskControl creates the visible task only after receiving field 4.
 API_TaskLogUpdate(PLAYER,ID,0,4,t.title)
 API_TaskLogUpdate(PLAYER,ID,0,1,"<text>在"..AREA.."消灭"..GOAL.."只"..TARGET.."，返回"..CONTACT.."处交付。"..RESET.."重置。</text>")
 API_TaskLogUpdate(PLAYER,ID,0,2,t.objective..t.link)
 API_TaskLogUpdate(PLAYER,ID,0,3,rehearsal() and "<text>仅复测，无奖励</text>" or "<text>"..REWARD.." ×"..QTY.."</text>")
 API_UpdateTaskLeadEx(PLAYER,ID,0,t.status,t.lead)
 trace("track "..n.." status "..t.status)
 API_UpdateTaskNpcState(PLAYER)
end
local function save(n)
 set(ID,today()*SCALE+n)
 if not rehearsal() then request(n) end
 display(n)
 trace("progress "..n)
end
local function attach()
 local trigger=API_CreateKillMonsterTrigger(PLAYER,MOB,-1,0,0,ID,"JsForest_Killed")
 if not trigger or trigger<=0 then trace("trigger error") end
end
local function clear()
 set(ID,0)
 API_ClearTaskPos(PLAYER,ID)
 API_TaskLogRemove(PLAYER,ID)
 API_RemoveTaskLead(PLAYER,ID)
 ready=false
end
function JsForest_CanAccept(a,npc)
 if ENABLED and allowed(a) and npc==NPC and get(ID)==0 and (unclaimed() or (rehearsal() and available())) then return 1 end
 return 0
end
function JsForest_CanFinish(a,npc)
 if allowed(a) and npc==NPC and approved(progress()) then return 1 end
 return 0
end
function JsForest_CanGiveup(a)
 if allowed(a) and get(ID)>0 then return 1 end
 return 0
end
function JsForest_Accept(a,npc)
 if JsForest_CanAccept(a,npc)~=1 then return end
 local slot=API_GetAEmptyTaskPos(a)
 if slot<32701 or slot>32710 then trace("slot error");return end
 if rehearsal() then
  local f=io.open(ticket,"w")
  if not f then return end
  f:write("used");f:close()
  trace("rehearsal start")
 end
 set(slot,ID)
 save(0)
 attach()
end
function JsForest_Killed(a,id,mob)
 if id~=ID or mob~=MOB or not allowed(a) then return end
 local n=progress()
 if n>=0 and n<GOAL and (unclaimed() or rehearsal()) then
  save(n+1)
  notify(TARGET.." "..(n+1).."/"..GOAL)
  if ready then notify(NAME.."已达成，请返回"..CONTACT.."处交付。") end
 end
end
function JsForest_Login(a)
 if allowed(a) and get(ID)>0 then save(progress());attach() end
end
function JsForest_Logout(a) end
function JsForest_Share(a) end
function JsForest_Giveup(a)
 if allowed(a) then clear();trace("abandon") end
end
function JsForest_Finish(a,npc)
 if JsForest_CanFinish(a,npc)~=1 then return end
 if rehearsal() then clear();trace("rehearsal complete");notify("复测完成，今日奖励已领取。");return end
 local before=API_ActorGetGoodsNum(a,ITEM)
 set(DAYKEY,today())
 clear()
 trace("claim "..today().." before="..before)
 local ok,added=pcall(API_AddActorGoods,a,ITEM,QTY,"JS quest "..JSID)
 local after=API_ActorGetGoodsNum(a,ITEM)
 if ok and added==QTY and after==before+QTY then
  trace("verified "..after)
  notify(NAME.."已完成，获得"..REWARD.." ×"..QTY)
 else
  trace("unconfirmed "..after)
  notify("奖励数量未确认，请联系测试管理员核对。")
 end
end
function JsForest_Title()
 local a=API_RequestGetActorID()
 if not near(a) then return end
 local n=progress()
 local text="<text>"..NAME.."</text><br><br><text>请在"..AREA.."消灭"..GOAL.."只"..TARGET.."，回来找我领取"..QTY.."瓶"..REWARD.."。"..RESET.."重置。</text><br><br>"
 if rehearsal() then text="<text>"..TARGET.."寻路复测。击杀三只后返回交付，本次无奖励。</text><br><br>" end
 if JsForest_CanAccept(a,NPC)==1 then
  text=text..'<a href="JsForest_Take">接受任务</a>'
 elseif JsForest_CanFinish(a,NPC)==1 then
  text=text..'<a href="JsForest_TurnIn">完成任务</a>'
 elseif n>=0 then
  text=text.."<text>当前进度 "..n.."/"..GOAL..(n==GOAL and "，请稍候再交付。" or "").."</text><br>"..TRACK[n].link
 else text=text.."<text>本期任务已完成。</text>" end
 API_ResponseWrite(text.."<br><br><a>关闭窗口</a>")
end
function JsForest_Take()
 local a=API_RequestGetActorID()
 if near(a) and JsForest_CanAccept(a,NPC)==1 then
  if API_GetAEmptyTaskPos(a)<0 then notify("任务栏已满。");return end
  if not API_AcceptTask(a,ID) then notify("暂时无法接取任务。")
  elseif get(ID)>0 then API_ResponseWrite(TRACK[0].objective..TRACK[0].link.."<br><a>关闭窗口</a>") end
 end
end
function JsForest_TurnIn()
 local a=API_RequestGetActorID()
 if not near(a) or JsForest_CanFinish(a,NPC)~=1 then return end
 if not rehearsal() and API_ActorCanAddGoods(a,ITEM,QTY,1,0)<0 then notify("背包空间不足，请整理后再交付。");return end
 if not API_FinishTask(a,ID) then notify("暂时无法交付任务。") end
end
API_AddLUAReqFunc("JsForest_Take")
API_AddLUAReqFunc("JsForest_TurnIn")
local lastDay=0
function JsForest_Tick()
 if not API_ActorIsOnline(PLAYER) or not allowed(PLAYER) then return end
 local d=today()
 if get(ID)>0 then
  local n=progress()
  if get(ID)~=d*SCALE+n then save(n)
  elseif lastDay==0 then if not rehearsal() then request(n) end;display(n)
  elseif n==GOAL and not ready then
   if approved(n) then display(n);notify(NAME.."已达成，请返回"..CONTACT.."处交付。") end
  end
 elseif lastDay~=d then API_UpdateTaskNpcState(PLAYER) end
 lastDay=d
end
trace("loaded")
