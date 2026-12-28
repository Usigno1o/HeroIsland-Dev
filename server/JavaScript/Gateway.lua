-- Test-only V2. Never resolve a Lua function or a file from user input.
local dir="JavaScript/run/"
local actor=19630
local function allowed()
 return API_GetServerID()==1 and not API_IsEctypeServer()
end
local events={login=1,logout=1,map=1,level=1,npc=1,use=1,discard=1,kill=1,revive=1}
function SkyV2Event(kind,a,id,x,y)
 if not events[kind] or a~=actor or not allowed() then return end
 local line=string.format("V2 %d %s %d %d %d %d END\n",os.time(),kind,a,id or 0,x or 0,y or 0)
 local f=io.open(dir.."events.v2","a")
 if f then f:write(line);f:close() end
end
function SkyV2Kill(a,task,mob,map,x,y)
 if task==-1 and mob==806003 and a==actor then SkyV2Event("kill",a,mob,x,y) end
end
local function observe()
 if not allowed() or not API_ActorIsOnline(actor) then SkyV2Trigger=nil;return end
 if SkyV2Trigger or API_GetActorName(actor)~="test" then return end
 local id=API_CreateKillMonsterTrigger(actor,806003,-1,0,0,-1,"SkyV2Kill")
 if id and id>0 then SkyV2Trigger=id end
end
local function dispatch(op,arg,now)
 if not allowed() then return "DENIED" end
 if op=="boss" then
  local _,_,fast,hex=string.find(arg,"^850022 (%d+) ([%da-f%-]+)$")
  if not fast or string.len(fast)>10 or (hex~="-" and (string.len(hex)>24 or string.find(hex,"%-") or math.mod(string.len(hex),2)~=0)) then return "INVALID" end
  return "OK "..SkyV2Boss(now,tonumber(fast),hex)
 end
 if not API_ActorIsOnline(actor) then return "OFFLINE" end
 if API_GetActorName(actor)~="test" then return "DENIED" end
 if op=="player" and arg=="19630" then
  return string.format("OK %d %d %d %d %d %d",API_GetActorMapID(actor),API_GetActorPosX(actor),API_GetActorPosY(actor),API_GetActorExpLevel(actor),API_ActorGetPropNum(actor,2),API_ActorGetPropNum(actor,3))
 elseif op=="count" and arg=="19630 102" then
  return string.format("OK %d",API_ActorGetGoodsNum(actor,102))
 elseif op=="message" then
  local _,_,hex=string.find(arg,"^19630 ([a-f%d]+)$")
  if not hex or string.len(hex)>240 or math.mod(string.len(hex),2)~=0 then return "INVALID" end
  local text=string.gsub(hex,"..",function(pair) return string.char(tonumber(pair,16)) end)
  if string.find(text,"[%z%c<>]") then return "INVALID" end
  API_ActorSendMsg(actor,3,text)
  return "OK"
 elseif op=="spawn" and arg=="19630 806003" then
  return SkyV2Spawn(actor,now)
 elseif op=="give" then
  local _,_,key,via=string.find(arg,"^19630 102 1 ([a-z0-9%-]+) (%a+)$")
  if not key or string.len(key)>40 or (via~="bag" and via~="mail") then return "INVALID" end
  local status,before,after=SkyV2Deliver(key,via)
  return string.format("%s %d %d",status,before or -1,after or -1)
 end
 return "INVALID"
end
return function()
 local ok,err=pcall(observe)
 if not ok and not SkyV2ObserverError then SkyV2ObserverError=true;API_TraceError(tostring(err)) end
 local f=io.open(dir.."v2-request.txt","r")
 if not f then return end
 local line=f:read(384)
 f:close()
 if not line then return end
 local _,_,seq,op,stamp,arg=string.find(line,"^V2 (%d+) (%l+) (%d+) ([%w %-]+) END$")
 if not seq or string.len(seq)>10 or string.len(stamp)>10 or seq==SkyV2Last then return end
 local now=os.time()
 if now-tonumber(stamp)<0 or now-tonumber(stamp)>4 then return end
 -- Reserve before a side effect so a restart cannot repeat the last command.
 if op=="spawn" or op=="message" then
  local prev=io.open(dir.."v2-used.txt","r")
  if prev then
   local old=prev:read(384)
   prev:close()
   if old==line then SkyV2Last=seq;return end
  end
  local used=io.open(dir.."v2-used.txt","w")
  if not used then return end
  local ok=used:write(line)
  if not used:close() or not ok then return end
 end
 SkyV2Last=seq
 local good,result=pcall(dispatch,op,arg,now)
 if not good then result="UNCONFIRMED" end
 local out=io.open(dir.."v2-response.txt","w")
 if out then out:write("V2 "..seq.." "..op.." "..result.." END");out:close() end
end
