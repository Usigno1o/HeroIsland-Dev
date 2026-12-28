// Called from follow::update on the scene timer. No cached target pointers.
#include "Tactics.h"
namespace recovery {
enum Phase {Normal,Run,Rest,Resume,Quit};
Phase decide(bool active,bool targeted,DWORD quiet,int percent,DWORD elapsed){
 if(!active&&!targeted)return Normal;
 if(targeted||quiet<1600)return Run;
 if(quiet<3500)return Rest;
 if(percent>=65)return Resume;
 return elapsed>=12000?Quit:Rest;
}
bool tick(IGameWorld* w,IActor* a,DWORD now,int hp){
 auto& s=fieldTrial::self();
 if(!s.mode||hp<=0||a->IsDying()||!s.dangerAt)return false;
 auto pos=a->GetLoc();
 if(combat::due(now,s.probe,350)){
  s.probe=now;
  static IMonster* list[8192];int n=_countof(list);
  ++telemetry::scans;
  if(timing::measure(timing::MonsterList,[&]{return w->GetMonsterList(list,n);})&&n>=0&&n<=_countof(list)){
   int nearest=17,locks=0;
   for(int i=0;i<n;i++){
    auto c=reinterpret_cast<ICreature*>(list[i]);
    if(!c||c->GetThingClass()!=enThing_Class_NPC||distance(pos,c->GetLoc())>16||c->IsDying()||c->GetCrtPropNum(enPROP_HP)<=0)continue;
    int type=c->GetCrtPropNum(enPROP_NPC_Type);
    if(type!=enNPCType_wild&&type!=enNPCType_Camp)continue;
    auto ai=c->GetPart(enThingPart_Crt_AI);
    if(!ai||ai->GetPartID()!=enThingPart_Crt_AI||static_cast<IAIControl*>(ai)->GetCurEnemy()!=a->GetUID())continue;
    ++locks;
    int d=distance(pos,c->GetLoc());
    if(d<nearest){nearest=d;s.source=c->GetLoc();s.dangerAt=now;}
   }
   if(locks!=s.locks)record("aggro tick=%lu locks=%d nearest=%d hp=%d",now,locks,nearest,hp);
   s.locks=locks;
  }
 }
 if(!s.dangerAt)return false;
 int cap=a->GetCrtPropNum(enPROP_HP_Max);
 if(!s.breakAt){
  s.breakAt=now;combat::battle().focus=0;combat::battle().watched=0;
  record("aggro break tick=%lu hp=%d at=%d,%d done=%d",now,hp,pos.x,pos.y,int(s.done));
 }
 auto phase=decide(true,s.locks>0,now-s.dangerAt,int(100LL*hp/max(cap,1)),now-s.breakAt);
 if(supply::below(hp,cap,75))supply::drink(a,supply::supplies().red,now);
 if(movement().waiting){
  if(!same(pos,movement().end)&&now-movement().progress<2000)return true;
  record("aggro position tick=%lu at=%d,%d hp=%d",now,pos.x,pos.y,hp);
  movement().waiting=false;
 }
 if(phase==Run){
  if(combat::due(now,s.evade,450)&&combat::due(now,combat::battle().action,combat::battle().hold)){
   s.evade=now;
   combat::danger::move(w,a,s.source,0,true,now,true);
  }
  return true;
 }
 if(phase==Rest){
  if(!s.resting)record("aggro rest tick=%lu hp=%d",now,hp);
  s.resting=true;return true;
 }
 if(phase==Quit)s.done=true;
 bool resume=!s.done&&phase==Resume;
 record("aggro clear tick=%lu quiet=%lu hp=%d resume=%d",now,now-s.dangerAt,hp,int(resume));
 s.resting=false;s.breakAt=s.dangerAt=0;s.decision=-1;s.flee=0;s.turned=false;
 return !resume;
}
}
#include "Relief.h"
namespace duel {
void rotate(IGameWorld* w,IActor* a,IActor* b,DWORD now,int d,int hp,int friends,int foes){
 using namespace tactics;
 auto& s=fieldTrial::self();
 auto from=a->GetLoc(),to=b->GetLoc();
 auto& battle=combat::battle();
 if(!combat::due(now,battle.action,battle.hold))return;
 auto pct=[](IActor* p){return int(100LL*p->GetCrtPropNum(enPROP_HP)/max(1,p->GetCrtPropNum(enPROP_HP_Max)));};
 View v={pct(a),pct(b),int(a->GetCrtPropNum(enPROP_Actor_Exploit_Level)),int(b->GetCrtPropNum(enPROP_Actor_Exploit_Level)),
  friends,foes,d,s.profile,s.decision==Flee};
 auto choice=tactics::choose(v);
 if(s.decision!=choice.action){
  record("duel decide tick=%lu action=%s profile=%s hp=%d/%d level=%d/%d count=%d/%d distance=%d score=%d",now,label[choice.action],v.profile,v.hp,v.other,v.level,v.rival,friends,foes,d,choice.score);
  s.decision=choice.action;
 }
 if(choice.action==Disengage){s.done=true;battle.focus=0;record("duel escaped distance=%d",d);return;}
 if(choice.action==Flee){
  if(!v.fleeing){s.flee=now;s.turned=false;record("duel flee tick=%lu hp=%d distance=%d",now,hp,d);}
  if(combat::danger::move(w,a,to,0,true,now))return;
  record("duel cornered distance=%d",d);
  if(d>5)return;
 }
 if(v.fleeing){
  s.turned=true;record("duel turn tick=%lu hp=%d distance=%d",now,hp,d);
 }
 if(choice.action==Chase){
  if(combat::danger::move(w,a,to,4,false,now))record("duel chase tick=%lu distance=%d",now,d);
  return;
 }
 battle.focus=b->GetUID();
 combat::attack(w,a,now,b);
}

bool tick(IGameWorld* w,IActor* a,DWORD now){
 auto& s=fieldTrial::self();auto& battle=combat::battle();
 bool mine=fieldTrial::active();
 auto clear=[&](){if(s.opponent)battle.focus=0;s.opponent=0;s.decision=-1;s.done=false;s.met=0;};
 if(!fieldTrial::enabled()){clear();return mine;}
 if(!combat::due(now,s.scan,200))return mine||s.opponent;
 s.scan=now;
 if(s.done){clear();s.rest=now;}
 if(!combat::due(now,s.rest,2400))return true;
 auto from=a->GetLoc();
 int hp=a->GetCrtPropNum(enPROP_HP);
 if(mine&&recovery::tick(w,a,now,hp))return true;
 int side=a->GetCrtPropNum(enPROP_CampID);
 if(mine&&relief::relocate(a,now)){clear();return true;}
 auto allyTarget=relief::assist(w,a,side,now);
 int friends=1,foes=0,best=10000;
 IActor* target=nullptr;
 UID ids[1024]={};int n=sizeof(ids);
 if(w->Get9GridActor(from,(LPCSTR)ids,n)&&n>=0&&n<=1024){
  for(int i=0;i<n;i++){
   UID id=ids[i];if(!id||id==a->GetUID())continue;
   auto t=w->GetThing(id);if(!t||t->GetThingClass()!=enThing_Class_Actor)continue;
   auto b=static_cast<IActor*>(t);int d=distance(from,b->GetLoc());
   if(d>16||b->GetMapID()!=a->GetMapID()||b->IsDying()||b->GetCrtPropNum(enPROP_HP)<=0||!knownBot(b->GetActorDBID()))continue;
   int other=b->GetCrtPropNum(enPROP_CampID);
   if(side==other){if(d<=12)++friends;continue;}
   if(!fieldTrial::hostile(side,other))continue;
   if(d<=12)++foes;
   if((d>10&&id!=s.opponent)||combat::avoid(id,now))continue;
   int score=d*4-(id==s.opponent?12:0)-(id==s.attacker&&!combat::due(now,s.recent,3000)?9:0);
   if(score<best){best=score;target=b;}
  }
 }
 if(allyTarget){
  auto& job=risk::riskState().aid;
  if(distance(from,allyTarget->GetLoc())>5){
   clear();
   if(combat::due(now,job.nextTry,650)&&combat::due(now,battle.action,battle.hold)){
    job.nextTry=now;
    if(relief::move(a,allyTarget->GetLoc(),now))record("aid moving serial=%u distance=%d",job.job,distance(from,allyTarget->GetLoc()));
    else job.job=0;
   }
   return true;
  }
  target=allyTarget;
 }
 if(!target){
  clear();
  if(mine&&distance(from,movement().home)>3&&combat::due(now,movement().retry,1100)){
   movement().retry=now;combat::step(a,movement().home,2,now,true);
  }
  return mine;
 }
 if(target->GetUID()!=s.opponent){
  clear();s.opponent=target->GetUID();s.met=now;
  record("pvp target enemy=%d sides=%d/%d",target->GetActorDBID(),side,target->GetCrtPropNum(enPROP_CampID));
  if(int(transit::pick(100))>=battle.instant)return true;
 }
 if(now-s.met>18000){battle.focus=s.opponent;combat::abandon(now);clear();return true;}
 auto before=battle.castTime;int enemy=target->GetActorDBID();
 rotate(w,a,target,now,distance(from,target->GetLoc()),hp,friends,max(1,foes));
 if(allyTarget){
  auto& job=risk::riskState().aid.job;
  if(before!=battle.castTime)record("aid attack serial=%u enemy=%d skill=%d",job,enemy,int(battle.damageSkill));
  if(s.done||s.decision==tactics::Flee)job=0;
 }
 return true;
}
}
