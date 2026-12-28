-- Only the designated test server can answer. No code or paths from messages.
local sample = SkyJsSample
local dir = "JavaScript/run/"
local previous, label, labelFast, expires
function SkyV2Boss(now,fast,hex)
 local data,id=sample(now)
 local accepted=0
 if hex~="-" and fast==id then
  label,labelFast,expires=hex,id,now+10
  accepted=1
 else label=nil end
 return string.format("%s %d %d 1",data,id,accepted)
end
local function read()
 local input=io.open(dir.."request.txt","r")
 if not input then return end
 local line=input:read(128)
 input:close()
 if not line or line==previous then return end
 local _,_,seq,stamp,fast,hex=string.find(line,"^JS1 (%d+) (%d+) 850022 (%d+) ([%da-f%-]+) END$")
 if not seq or string.len(seq)>10 or string.len(stamp)>10 or string.len(fast)>10 then return end
 local now=os.time()
 if tonumber(stamp)<now-6 or tonumber(stamp)>now+2 then return end
 if hex~="-" and (string.len(hex)>24 or string.find(hex,"%-") or math.mod(string.len(hex),2)~=0) then return end
 local data,id=sample(now)
 local accepted=0
 if hex~="-" and tonumber(fast)==id then
  label,labelFast,expires=hex,id,now+10
  accepted=1
 else
  label=nil
 end
 local out=io.open(dir.."response.txt","w")
 if not out then return end
 out:write(string.format("JS1 %s %s %d %d 1 END",seq,data,id,accepted))
 out:close()
 previous=line
end
function SkyJsLabel(id,now)
 if label and labelFast==id and now<expires then return label end
 return ""
end
local loaded,itemTick=pcall(dofile,"JavaScript/Items.lua")
local killLoaded,killTick=pcall(dofile,"JavaScript/Kill.lua")
local daily,taskTicks=pcall(dofile,"JavaScript/daily/out/Forest.lua")
local function dailyError(reason)
 local file=io.open(dir.."daily.log","a")
 if file then file:write("daily error ",tostring(reason),"\n");file:close() end
end
if not daily then dailyError(taskTicks) end
local v2,gateway=pcall(dofile,"JavaScript/Gateway.lua")
if not v2 then dailyError(gateway) end
local checked=false
function SkyJsTick(a,b)
 if v2 then
  local good,reason=pcall(gateway)
  if not good then dailyError(reason);v2=false end
 end
 if daily and type(taskTicks)=="table" then
  for id,tick in pairs(taskTicks) do
   if not checked then
    local ok,found=pcall(API_FindTask,id)
    local file=io.open(dir.."daily.log","a")
    if file then file:write("native ",id," ",tostring(ok and found),"\n");file:close() end
    if not ok or not found then taskTicks[id]=nil end
   end
   if taskTicks[id] then
    local good,reason=pcall(tick)
    if not good then dailyError(id.." "..tostring(reason));taskTicks[id]=nil end
   end
  end
  checked=true
 end
 if killLoaded and type(killTick)=="function" then
  local good,reason=pcall(killTick)
  if not good then
   killLoaded=false
   local f=io.open(dir.."kill.log","a")
   if f then f:write(tostring(reason),"\n");f:close() end
  end
 end
 if loaded and type(itemTick)=="function" then pcall(itemTick) end
 local ok,err=pcall(read)
 if not ok and not SkyJsLastError then
  SkyJsLastError=err
  local out=io.open(dir.."error.log","a")
  if out then out:write(tostring(err),"\n");out:close() end
 end
end
if API_GetServerID()==1 and not API_IsEctypeServer() and not SkyJsTimer then
 local id=API_CreateTimerTriggerG(0,0,1,-1,"SkyJsTick")
 if id and id>0 then SkyJsTimer=id end
end
