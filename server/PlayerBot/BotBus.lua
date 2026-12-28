-- Test-only bridge. No changes to player requests or fare handlers.
local imperialPB = {[9]=12015,[23]=12016,[99]=12017,[91]=12366}
local federalPB = {[25]=12012,[10]=12013,[98]=12014,[91]=12365}
local function isPB(a)
 if not a or a<19631 or a>19830 or API_GetServerID()~=1 or API_IsEctypeServer() then return false end
 local name="PlayerBot"
 if a>19631 then name=name..(a-19630) end
 return API_GetActorName(a)==name and API_GetActorCamp(a)==(a>=19731 and 0 or 1)
end

function PBTransitTimer(a,b)
 local t=API_GetCurTriggerID()
 if not isPB(a) or t~=API_VarDataGetNumber(a,1,11814) then return end
 -- Reuse the stock countdown. No client socket for its last NEXTMAP action.
 if API_VarDataGetNumber(a,1,11815)>1 then
  GongJiaoChe_TimerTriggerCallFunc(a,b)
 else
  API_VarDataSetNumber(a,1,11815,0)
  API_VarDataSetNumber(a,1,11814,0)
  API_DestroyTrigger(a,-1,t)
 end
end

function PBTransit(a,from,to,op)
 if not isPB(a) then return -1 end
 if op==5 then
  if API_ActorFindStatus(a,726) or API_VarDataGetNumber(a,1,11816)~=0 then return 1 end
  return 0
 end
 if op==4 then
  local t=API_VarDataGetNumber(a,1,11814)
  if t>0 then API_DestroyTrigger(a,-1,t) end
  for i=11811,11816 do API_VarDataSetNumber(a,1,i,0) end
  API_ActorRemoveStatus(a,726001)
  return 1
 end
 if op==3 then
  if API_VarDataGetNumber(a,1,11813)~=from*10000+to or not API_ActorFindStatus(a,726) then return -1 end
  return API_VarDataGetNumber(a,1,11815)
 end
 local side=API_GetActorCamp(a)
 local stationsPB=side==0 and imperialPB or federalPB
 local bits=side==0 and GongJiaoChe_DGNPCIDTable or GongJiaoChe_LBNPCIDTable
 local npc=stationsPB[from]
 if not npc or not stationsPB[to] or GongJiaoChe_NPCCampTable[npc]~=side then return -2 end
 local routes=side==0 and GongJiaoChe_DGMapTable or GongJiaoChe_LBMapTable
 local rows=routes[from]
 if not rows then return -3 end
 for i=1,table.getn(rows) do
  local r=rows[i]
  if r.MapID==to and r.NPCID==stationsPB[to] then
   local flags=API_VarDataGetNumber(a,1,11810)
   local bit=bits[r.NPCID]
   if bit and API_DataGetBit(flags,bit)==0 and API_GetActorExpLevel(a)<r.LV then return -4 end
   local code=r.X*1000000+r.Y*1000+r.GongJiaoChe_Time
   if op==0 then return code end
   if from~=API_GetMapConfigID(API_GetActorMapID(a)) or API_ActorIsDying(a) or
     API_VarDataGetNumber(a,1,11816)~=0 or API_ActorFindStatus(a,519) or
     API_VarDataGetNumber(a,1,101)>0 or API_VarDataGetNumber(a,1,102)>0 then return -5 end
   local here=bits[npc]
   if here then API_VarDataSetNumber(a,1,11810,API_DataSetBit(flags,here,1)) end
   if op==2 then return code end
   if op~=1 or from==91 or to==91 or API_IsVehicalConjuring(a) then return -6 end
   API_ActorAddStatus(a,726001,0)
   if not API_ActorFindStatus(a,726) then API_ActorRemoveStatus(a,726001) return -7 end
   local timer=API_CreateTimerTrigger(a,1,-1,-1,'PBTransitTimer')
   if not timer or timer<=0 then API_ActorRemoveStatus(a,726001) return -8 end
   API_VarDataSetNumber(a,1,11811,os.time())
   API_VarDataSetNumber(a,1,11813,from*10000+to)
   API_VarDataSetNumber(a,1,11814,timer)
   API_VarDataSetNumber(a,1,11815,r.GongJiaoChe_Time)
   API_VarDataSetNumber(a,1,11816,1)
   return code
  end
 end
 return -9
end
