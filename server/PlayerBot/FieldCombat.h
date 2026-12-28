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
 if(!s.mode||s.reported||hp<=0||a->IsDying()||now-s.started>45000||
    controls::attributes("PlayerBot.duel")==INVALID_FILE_ATTRIBUTES)return false;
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
 bool resume=!s.done&&!fieldTrial::peer().done&&phase==Resume;
 record("aggro clear tick=%lu quiet=%lu hp=%d resume=%d",now,now-s.dangerAt,hp,int(resume));
 s.resting=false;s.breakAt=s.dangerAt=0;s.decision=-1;s.flee=0;s.turned=false;
 return !resume;
}
}
namespace duel {
bool nearby(IGameWorld* w,IActor* a,IActor* b,int& friends,int& foes){
 friends=foes=1;
 for(auto center:{a,b}){
  UID ids[1024]={};int n=sizeof(ids);
  if(!w->Get9GridActor(center->GetLoc(),(LPCSTR)ids,n)||n<=0||n>1024)return false;
  for(int i=0;i<n;i++){
   if(ids[i]==a->GetUID()||ids[i]==b->GetUID())continue;
   auto thing=w->GetThing(ids[i]);
   if(!thing||thing->GetThingClass()!=enThing_Class_Actor)return false;
   auto p=static_cast<IActor*>(thing);
   int id=p->GetActorDBID(),gap=distance(p->GetLoc(),center->GetLoc());
   if(id==social::testId&&!strcmp(p->GetName(),"test")){
    if(gap<6)return false;
    continue;
   }
   if(!knownBot(id))return false;
   if(center!=a||gap>12||p->IsDying()||p->GetCrtPropNum(enPROP_HP)<=0)continue;
   int camp=p->GetCrtPropNum(enPROP_CampID);
   if(camp==a->GetCrtPropNum(enPROP_CampID))friends++;
   if(camp==b->GetCrtPropNum(enPROP_CampID))foes++;
  }
 }
 return true;
}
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
void tick(IGameWorld* w,IActor* a,DWORD now){
 using namespace fieldTrial;
 auto& s=self();auto& enemy=peer();
 int hp=a->GetCrtPropNum(enPROP_HP);
 if(hp!=s.lastHp){
  record("duel hp tick=%lu from=%d to=%d received=%d",now,s.lastHp,hp,int(s.hit));s.lastHp=hp;
 }
 auto& death=risk::riskState().listener;
 if(s.mode&&death.seen&&!s.reported){
  record("duel death tick=%lu killer=%d hp=%d",now,death.killer,hp);s.reported=true;
 }
 if(recovery::tick(w,a,now,hp))return;
 if(s.done)return;
 if(s.mode)combat::observe(w,now);
 if(now-s.started>45000||controls::attributes("PlayerBot.duel")==INVALID_FILE_ATTRIBUTES||hp<=(s.mode?0:a->GetCrtPropNum(enPROP_HP_Max)/2)||a->IsDying()||
    (s.met&&(!enemy.me||enemy.done||enemy.uid!=s.opponent||now-s.met>(s.mode?40000u:25000u)))){
  record("duel stop tick=%lu hp=%d swings=%d received=%d",now,hp,s.swings,int(s.hit));
  s.done=true;combat::battle().focus=0;return;
 }
 if(!enemy.me||enemy.done||enemy.mode!=s.mode||enemy.map!=s.map||!enemy.uid)return;
 auto p=w->GetThing(enemy.uid);
 if(!p||p->GetThingClass()!=enThing_Class_Actor)return;
 auto b=static_cast<IActor*>(p);
 int id=b->GetActorDBID(),side=a->GetCrtPropNum(enPROP_CampID),other=b->GetCrtPropNum(enPROP_CampID);
 if(b!=enemy.me||!pair(a->GetActorDBID(),id,side,other)||w->GetActorByActorID(id)!=b||b->GetMapID()!=a->GetMapID()||b->IsDying()||
    b->GetCrtPropNum(enPROP_HP)<=(s.mode?0:b->GetCrtPropNum(enPROP_HP_Max)/2))return;
 int d=distance(a->GetLoc(),b->GetLoc());
 if(d>(s.mode&&s.met?24:10))return;
 int friends=1,foes=1;
 if(s.mode&&!nearby(w,a,b,friends,foes)){
  s.done=true;record("duel stop occupied");return;
 }
 if(!s.met){
  s.met=now;s.opponent=b->GetUID();
  record("duel detect tick=%lu enemy=%d sides=%d/%d distance=%d",now,id,side,other,d);
 }
 bool counter=side!=((s.mode==2||s.mode==3)?1:0);
 if(!counter&&now-s.met<500)return;
 if(counter&&!s.hit)return;
 if(!s.responding){
  s.responding=true;combat::battle().focus=b->GetUID();
  record("duel engage tick=%lu role=%s enemy=%d",now,counter?"counter":"first",id);
  if(int(transit::pick(100))>=combat::battle().instant)return;
 }
 if(s.swings>=8)return;
 if(movement().waiting){
  if(!same(a->GetLoc(),movement().end)&&now-movement().progress<2000)return;
  if(s.mode)record("duel moved tick=%lu action=%s from=%d,%d to=%d,%d distance=%d",now,
   s.flee&&!s.turned?"flee":"chase",movement().last.x,movement().last.y,a->GetLoc().x,a->GetLoc().y,d);
  movement().waiting=false;
 }
 if(s.mode){rotate(w,a,b,now,d,hp,friends,foes);return;}
 SUseSkillContext swing;swing.SkillData.wSkillID=loadout::basicAttack;swing.SkillData.wLevel=1;
 auto mgr=currentBot->host->GetSkillManager();if(!mgr)return;
 int range=mgr->GetSkillInfo(swing.SkillData,enSKILL_INFO_GUNSHOTMAX);
 if(d>max(1,range)){combat::step(a,b->GetLoc(),max(1,range),now);return;}
 int interval=a->GetCrtPropNum(enPROP_CommA_Time);
 if(interval<=0||!combat::due(now,s.last,interval))return;
 swing.uidTarget=b->GetUID();swing.ptTargetTile=b->GetLoc();
 combat::face(a,swing.ptTargetTile);
 s.last=now;s.swings++;
 record("duel swing tick=%lu target=%d distance=%d interval=%d hp=%d",now,id,d,interval,b->GetCrtPropNum(enPROP_HP));
 combat::send(a,swing);
}
}
