// Per-slot memory. Tick differences use unsigned arithmetic across GetTickCount wrap.
namespace risk {
constexpr DWORD rest=15*60000;
struct Streak {
 int id=0,map=0,count=0;DWORD last=0;
 int add(int who,int where,DWORD now){
  count=who<=0?0:(id==who&&map==where&&now-last<600000?min(count+1,99):1);
  id=who;map=where;last=now;return count;
 }
};
struct History {
 Streak streak;
 void exclude(int map,POINTS p,DWORD now,int size){zones[index++%4]={map,p,size,now};}

 struct Spot {int map;POINTS at;int radius;DWORD start;};
 Spot zones[4]{};
 struct Hit {int actor,map;DWORD at;};
 Hit hits[8]{};
 int index=0,head=0,penalty=0;
 DWORD eased=0;
 bool avoid(int map,POINTS p,DWORD now)const{
  for(auto& z:zones)if(z.map==map&&now-z.start<rest&&distance(p,z.at)<=z.radius)return true;
  return false;
 }
 int grade(int level,DWORD now)const{
  return now-eased<rest?max(1,level-penalty):level;
 }
 int ceiling(int level,DWORD now)const{
  int target=grade(level,now);return target<level?target:level+2;
 }
 // Positive attacker IDs are confirmed players. Zero denotes a monster, -1 unknown.
 bool died(int actor,int map,POINTS p,DWORD now){
  if(streak.add(actor,map,now)>=2){exclude(map,p,now,60);return true;}
  if(actor!=0)return false;
  for(auto& hit:hits)if(hit.map==map&&hit.actor==actor&&now-hit.at<(actor?600000u:300000u)){
   hit={};
   zones[index++%4]={map,p,actor?60:32,now};
   if(!actor){
    penalty=now-eased<rest?min(6,penalty+2):2;eased=now;
   }
   return true;
  }
  hits[head++%8]={actor,map,now};return false;
 }
};
constexpr WORD eventId=MAKE_MSGID(MAINACTION_CIRCULTYPE_SS,MAINACTION_MSGID_DIE);
struct Listener final:IEventResponseListener {
 int killer=-1;bool seen=false,enemy=false;
 Identity* owner=nullptr;
 void OnResponse(IEvent* ev) override {
  Bind bind(owner);
  auto a=actorState().session.actor;
  if(!a||!ev||ev->GetID()!=eventId||ev->GetSrcPointer()!=(DWORD)a||a->GetActorDBID()!=currentBot->botId)return;
  int size=0;auto buf=ev->GetContext(size);
  if(!buf||size!=sizeof(SS_DIE_RESPONSP_CONTEXT))return;
  SS_DIE_RESPONSP_CONTEXT info;memcpy(&info,buf,sizeof info);
  auto w=currentBot->host->GetGameWorld(worldState().mapId);
  auto t=w&&info.uidLastAttacker!=INVALID_UID?w->GetThing(info.uidLastAttacker):nullptr;
  killer=-1;seen=true;enemy=false;
  if(!t||t==a)return;
  if(t->GetThingClass()==enThing_Class_Actor){
   int id=static_cast<IActor*>(t)->GetActorDBID();
   if(id>0&&id!=currentBot->botId){
    killer=id;
    enemy=fieldTrial::hostile(a->GetCrtPropNum(enPROP_CampID),static_cast<IActor*>(t)->GetCrtPropNum(enPROP_CampID));
   }
  }else if(t->GetThingClass()==enThing_Class_NPC){
   auto c=static_cast<ICreature*>(t);
   int type=c->GetCrtPropNum(enPROP_NPC_Type);
   if(type==enNPCType_wild||type==enNPCType_Camp)killer=0;
  }
 }
};

#include "AidBoard.h"
struct RiskState {
 Aid aid;
 bool change=false;
 History history;
 Listener listener;
};
inline RiskState& riskState(){return part<RiskState>();}

void note(POINTS p,DWORD now,bool huntingHere){
 auto& r=riskState();auto& m=r.aid;
 board.remove(currentBot->botId);m.job=0;m.moving=false;m.nextTry=0;
 if(!huntingHere||!fieldTrial::enabled()||!r.listener.seen||!r.listener.enemy){
  r.history.streak={};
 }else{
  int killer=r.listener.killer,map=worldState().mapId;
  int times=r.history.streak.add(killer,map,now);
  r.listener.seen=false;r.change=false;
  if(times<2)return;
  int side=actorState().session.actor->GetCrtPropNum(enPROP_CampID);
  const char* profile=fieldTrial::self().profile;
  if(m.ask(times,now,transit::pick(100))){
   auto call=board.publish(currentBot->botId,killer,side,map,p,now);
   if(call){
    m.lastCall=now;
    auto a=actorState().session.actor;
    call->level=a->GetCrtPropNum(enPROP_Actor_Exploit_Level);
    radioAid::announce(a,side,map,p,killer,now,call->serial);
    record("aid call serial=%u victim=%d enemy=%d side=%d map=%d pos=%d,%d streak=%d profile=%s",call->serial,currentBot->botId,killer,side,map,p.x,p.y,times,profile);
    return;
   }
  }
  r.history.exclude(map,p,now,fieldTrial::active()?12:60);
  r.change=!fieldTrial::active();m.moving=fieldTrial::active();m.origin=p;m.since=now;
  record("aid relocate enemy=%d streak=%d profile=%s map=%d at=%d,%d",killer,times,profile,map,p.x,p.y);
  return;
 }
 int id=riskState().listener.seen&&riskState().listener.killer==0?0:-1;
 riskState().listener.seen=false;
 riskState().change=huntingHere&&riskState().history.died(id,worldState().mapId,p,now);
 record("risk death map=%d killer=%d hunting=%d change=%d",worldState().mapId,id,huntingHere,riskState().change);
}
}
