

namespace follow {

struct Route {int count; POINTS points[7];};
bool same(POINTS a,POINTS b){return a.x==b.x&&a.y==b.y;}
int distance(POINTS a,POINTS b){return max(abs(a.x-b.x),abs(a.y-b.y));}
bool segment(POINTS from,POINTS goal,const POINTS *path,int n,int gap,Route &out){
 if(!path||n<2||n>512||!same(path[0],from)||!same(path[n-1],goal)||n<=gap+1)return false;
 out.count=min(n-gap,7);
 memcpy(out.points,path,out.count*sizeof(POINTS));
 return true;
}

struct Movement {
 UID uid;
 bool attempted=false,waiting=false;
 POINTS last{},end{},home{};
 DWORD progress=0,retry=0;
};
inline Movement& movement(){return part<Movement>();}

#include "Risk.h"
#include "Combat.h"
#include "Supply.h"
#include "BuffPreview.h"
struct Recovery {
 bool dead=false,walking=false;
 POINTS goal{};
 DWORD failed=0;
 void died(POINTS pos){
  if(!walking&&!dead)goal=distance(pos,movement().home)<=combat::targets().radius?pos:movement().home;
  dead=true;failed=0;
 }
 bool arrived(POINTS pos)const{
  return distance(pos,goal)<=2&&distance(pos,movement().home)<=combat::targets().radius;
 }
};
struct ReturnState {
 Recovery recovery;
};
inline ReturnState& returnState(){return part<ReturnState>();}

namespace schedule {bool atShop(DWORD);}
#include "Outing.h"
#include "Travel.h"
#include "Schedule.h"
#include "FieldCombat.h"
#include "Reinforce.h"
void update(){
 timing::Scope perfScope(timing::Recovery);
 auto w=currentBot->host->GetGameWorld(worldState().mapId);
 if(!w||actorState().session.closed)return;
 auto bot=w->GetThing(movement().uid);
 if(!bot||static_cast<void*>(bot)!=actorState().session.actor||w->GetActorByActorID(currentBot->botId)!=actorState().session.actor){movement().uid=0;record("actor gone");return;}
 POINTS from=bot->GetLoc();
 DWORD now=GetTickCount();

 combat::observe(w,now);
 auto c=static_cast<ICreature*>(bot);
 if(c->GetCrtPropNum(enPROP_HP)<=0||c->IsDying()){
  if(fieldTrial::active()){
   auto& s=fieldTrial::self();
   if(!s.reported){record("pvp death killer=%d",risk::riskState().listener.killer);risk::note(from,now,true);}
   s.reported=true;s.dangerAt=s.breakAt=0;s.locks=0;s.attacker=s.opponent=0;s.decision=-1;
   movement().waiting=false;combat::battle().focus=combat::battle().watched=0;return;
  }
  if(transit::transitState().riding)transit::cancel();
  if(!returnState().recovery.dead&&schedule::scheduleState().mode!=schedule::Train){market::close(actorState().session.actor);schedule::train(now);}
  if(!returnState().recovery.dead)risk::note(from,now,!travel::travelState().goal&&gates::field(worldState().mapId));
  if(!returnState().recovery.dead)record("return death tick=%lu uid=%lld at=%d,%d",now,movement().uid,from.x,from.y);
  if(outing::active())outing::died();
  returnState().recovery.died(from);
  movement().waiting=false;combat::battle().focus=combat::battle().watched=0;
  return;
 }
 if(returnState().recovery.dead){
  returnState().recovery.dead=false;returnState().recovery.walking=!travel::travelState().goal;
  if(risk::riskState().change){
   risk::riskState().change=false;returnState().recovery.walking=false;
   outing::reset(outing::Hunt,now);DeleteFileA(outing::marker());
   movement().home=outing::outingState().camp=from;
   int lv=c->GetCrtPropNum(enPROP_Actor_Exploit_Level);
   travel::travelState().lastLevel=0;
   record("risk replan map=%d level=%d grade=%d",worldState().mapId,lv,risk::riskState().history.grade(lv,now));
   travel::consider(actorState().session.actor,now);
   if(!travel::travelState().goal)outing::selectZone(actorState().session.actor,w,now,true);
  }else if(returnState().recovery.walking&&gates::field(worldState().mapId)){
   returnState().recovery.walking=false;
   outing::outingState().camp=returnState().recovery.goal;outing::remember();
   outing::reset(outing::ToCamp,now);
  }
  record("return alive tick=%lu uid=%lld hp=%d at=%d,%d goal=%d,%d",now,movement().uid,c->GetCrtPropNum(enPROP_HP),from.x,from.y,returnState().recovery.goal.x,returnState().recovery.goal.y);
 }
 preview::update(c,now);
 supply::update(c,now);
 combat::cooldown(c,now);
 if(movement().waiting){
  if(!same(movement().last,from)){movement().last=from;movement().progress=now;}
  if(!same(from,movement().end)&&now-movement().progress<2200)return;
  movement().waiting=false;
  if(!same(from,movement().end))combat::abandon(now);
  if(!botlog::quiet)record("position %d,%d reached=%d",from.x,from.y,same(from,movement().end));
 }
 if(timing::measure(timing::Files,[&]{return controls::attributes("PlayerBot.pause");})!=INVALID_FILE_ATTRIBUTES){combat::battle().focus=0;return;}
 if(reinforce::tick(actorState().session.actor,w,now))return;
 if(fieldTrial::active()){
  auto& s=fieldTrial::self();
  if(s.reported){s.reported=false;s.rest=now;record("pvp revived at=%d,%d",from.x,from.y);}
  duel::tick(w,actorState().session.actor,now);return;
 }
 if(schedule::tick(actorState().session.actor,w,now))return;
 if(travel::tick(actorState().session.actor,w,now))return;
 if(returnState().recovery.walking){
  if(!returnState().recovery.arrived(from)){
   if(combat::due(now,returnState().recovery.failed,2000)){
    if(combat::step(c,returnState().recovery.goal,2,now,true))returnState().recovery.failed=0;
    else returnState().recovery.failed=now;
   }
   return;
  }
  returnState().recovery.walking=false;
  record("return arrived tick=%lu uid=%lld at=%d,%d",now,movement().uid,from.x,from.y);
 }
 if(outing::tick(actorState().session.actor,w,now))return;
 if(gates::field(worldState().mapId)&&duel::tick(w,actorState().session.actor,now))return;
 combat::attack(w,bot,now);
}
}
