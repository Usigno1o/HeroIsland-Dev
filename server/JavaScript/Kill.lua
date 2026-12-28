-- Single test objective. Do not use party credit or overwrite an existing event.
local dir="JavaScript/run/"
local function note(state)
 local f=io.open(dir.."kill.log","a")
 if f then f:write(os.time()," ",state,"\n");f:close() end
end
local function eligible()
 return API_GetServerID()==1 and not API_IsEctypeServer() and API_ActorIsOnline(19630) and API_GetActorName(19630)=="test"
end
local old=io.open(dir.."kill-one.txt","r")
if old then old:close();SkyJsKillDone=true end

function SkyJsKilled(actor,task,monster,map,x,y)
 if SkyJsKillDone or actor~=19630 or task~=-1 or monster~=806003 or not eligible() then return end
 local line=string.format("K1 %d %d %d %d %d %d END",os.time(),actor,monster,map or 0,x or 0,y or 0)
 local f=io.open(dir.."kill-one.txt","w")
 if not f then note("write failed");return end
 local ok=f:write(line)
 local closed=f:close()
 if not ok or not closed then note("write failed");return end
 SkyJsKillDone=true
 note(line)
end

return function()
 if SkyJsKillDone then
  if SkyJsKillTrigger then
   local id=SkyJsKillTrigger
   SkyJsKillTrigger=nil
   if eligible() then API_DestroyTrigger(19630,-1,id) end
  end
  return
 end
 if not eligible() then
  SkyJsKillTrigger=nil
  return
 end
 if SkyJsKillTrigger then return end
 local id=API_CreateKillMonsterTrigger(19630,806003,-1,0,0,-1,"SkyJsKilled")
 if id and id>0 then
  SkyJsKillTrigger=id
  note("armed actor=19630 monster=806003 trigger="..id)
 end
end
