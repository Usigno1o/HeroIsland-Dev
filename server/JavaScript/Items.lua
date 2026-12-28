-- Called only by the isolated Server1 timer. The ledger must already exist.
local dir="JavaScript/run/item-"
local last
local function append(line)
 local f=io.open(dir.."ledger.txt","a")
 if not f then return false end
 local ok=f:write(line.."\n")
 local done=f:close()
 return ok and done
end
local function lookup(key)
 local f=io.open(dir.."ledger.txt","r")
 if not f then return "LEDGER_ERROR" end
 local header=f:read("*l")
 local status
 if header~="G1" then status="LEDGER_ERROR" end
 while true do
  local line=f:read("*l")
  if not line then break end
  if string.sub(line,1,string.len(key)+1)==key.." " then status="DUPLICATE" end
 end
 f:close()
 return status
end
local function apply(via,before)
 if via=="mail" then
  local accepted=API_SendActorMail(19630,102,1,"JS test reward","Test delivery: one small health potion.")
  if accepted==true or accepted==1 then return "MAIL_ACCEPTED",-1 end
  return "MAIL_REJECTED",-1
 end
 local added=API_AddActorGoods(19630,102,1,"JS bag test")
 local after=API_ActorGetGoodsNum(19630,102)
 if added==1 and after==before+1 then return "BAG_VERIFIED",after end
 return "UNCONFIRMED",after or -1
end
local function deliver(key,via)
 if API_GetServerID()~=1 or API_IsEctypeServer() then return "DENIED" end
 local known=lookup(key)
 if known then return known end
 if not API_ActorIsOnline(19630) then return "OFFLINE" end
 if API_GetActorName(19630)~="test" then return "DENIED" end
 local before=-1
 if via=="bag" then
  local space=API_ActorCanAddGoods(19630,102,1,1,0)
  if not space or space<0 then return "BAG_FULL" end
  before=API_ActorGetGoodsNum(19630,102)
  if not before or before<0 then return "UNCONFIRMED" end
 end
 -- Reserve before touching inventory. A lost reply must not cause a second grant.
 local prefix=key.." "..via.." "
 if not append(prefix.."CLAIM "..os.time()) or lookup(key)~="DUPLICATE" then return "LEDGER_ERROR" end
 local ok,status,after=pcall(apply,via,before)
 if not ok then status,after="UNCONFIRMED",-1 end
 if not append(prefix..status.." "..before.." "..after.." "..os.time()) then return "UNCONFIRMED" end
 return status,before,after
end
SkyV2Deliver=deliver
return function()
 local f=io.open(dir.."request.txt","r")
 if not f then return end
 local line=f:read(192)
 f:close()
 if not line or last==line then return end
 local _,_,seq,stamp,key,via=string.find(line,"^G1 (%d+) (%d+) ([a-z0-9%-]+) (%a+) 19630 102 1 END$")
 if not seq or string.len(seq)>10 or string.len(key)>40 or string.len(stamp)>10 or (via~="mail" and via~="bag") then return end
 last=line
 local age=os.time()-tonumber(stamp)
 if age<0 or age>4 then return end
 local ok,status,before,after=pcall(deliver,key,via)
 if not ok then status="UNCONFIRMED" end
 local out=io.open(dir.."response.txt","w")
 if out then
  out:write(string.format("G1 %s %s %s 19630 102 1 %s %d %d END",seq,key,via,status,before or -1,after or -1))
  out:close()
 end
end
