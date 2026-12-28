// All actions run on the scene timer. Resolve IDs again after every tick.
namespace combat {

struct Battle {
 int instant=75;
 bool pending=false;
 bool trial=false,conserve=false;
 unsigned cursor=0;
 DWORD hold=0;
 DWORD start=0,lastScan=0,lastSwing=0,action=0,lastEnemy=0,lastCancel=0;
 UID watched=0,focus=0;
 int before=0;
 DWORD castTime=0;
 WORD sequence=0,damageSkill=0;
};
inline Battle& battle(){return part<Battle>();}

#include "Facing.h"
enum Aim {Self,Enemy,Ground};

unsigned indexAt(unsigned first,unsigned offset){return (first+offset)%_countof(loadout::loadState().skills);}
bool toggle(const loadout::Skill &s){return s.program==4;}
Aim aimOf(const loadout::Skill &s){
 if(s.attack==2)return Self;
 if(s.attack==1)return Ground;
 return s.camp==1?Self:Enemy;
}

bool due(DWORD now,DWORD stamp,DWORD ms){return !stamp||now-stamp>=ms;}
void observe(IGameWorld *world,DWORD now){
 timing::Scope perfScope(timing::Combat);
 if(!battle().watched)return;
 auto p=world->GetThing(battle().watched);
 int hp=p&&(p->GetThingClass()==enThing_Class_NPC||(p->GetThingClass()==enThing_Class_Actor&&battle().watched==battle().focus))?static_cast<ICreature*>(p)->GetCrtPropNum(enPROP_HP):-1;
 if(hp!=battle().before||now-battle().castTime>=1200){
  record("hit check skill=%d uid=%lld hp=%d->%d (-1=gone)",battle().damageSkill,battle().watched,battle().before,hp);
  battle().watched=0;
 }
}
void send(ICreature *c,SUseSkillContext &cast){
 timing::Scope perfScope(timing::Cast);
 cast.wCheckId=++battle().sequence;
 c->OnMessage(MAKE_MSGID(MAINACTION_CIRCULTYPE_CSC,MAINACTION_MSGID_SKILL_NOPRE_ATTACK_START),
              (LPCSTR)&cast,sizeof(cast));
}
ISkillControl *skills(ICreature *c){
 auto p=c->GetPart(enThingPart_Crt_Skill);
 return p&&p->GetPartID()==enThingPart_Crt_Skill?static_cast<ISkillControl*>(p):nullptr;
}
void cooldown(ICreature *c,DWORD now){
 timing::Scope perfScope(timing::Combat);
 if(battle().trial){
  if(!battle().start){battle().start=now;movement().home=c->GetLoc();}
  if(now-battle().start>=42000){battle().trial=false;record("hunt trace done at %d,%d",c->GetLoc().x,c->GetLoc().y);}
 }
 if(!due(now,battle().action,battle().hold)||(!battle().conserve&&(!battle().lastEnemy||!due(now,battle().lastEnemy,4000)))||!due(now,battle().lastCancel,1500))return;
 auto s=skills(c);
 if(!s)return;
 for(auto slot:loadout::loadState().skills){
  if(!toggle(slot)||!s->GetSkillUseStatus(slot.id))continue;
  SUseSkillContext cast;cast.SkillData.wSkillID=slot.id;cast.SkillData.wLevel=s->GetSkillLevel(slot.id);
  cast.uidTarget=c->GetUID();cast.ptTargetTile=c->GetLoc();
  send(c,cast);battle().lastCancel=now;
  record("stop toggle=%d active=%d",slot.id,s->GetSkillUseStatus(slot.id));
  return;
 }
 if(!battle().conserve)battle().lastEnemy=0;
}
#include "Hunt.h"
#include "MobRisk.h"
void attack(IGameWorld *world,IThing *bot,DWORD now,ICreature *rival=nullptr){
 timing::Scope perfScope(timing::Combat);
 if(!due(now,battle().action,battle().hold)||battle().watched||(!battle().pending&&!due(now,battle().lastScan,400))||!due(now,battle().action,700))return;
 battle().lastScan=now;
 auto c=static_cast<ICreature*>(bot);
 if(c->GetCrtPropNum(enPROP_HP)<=0)return;
 auto skill=skills(c);auto mgr=currentBot->host->GetSkillManager();
 auto part=c->GetPart(enThingPart_Actor_Cold);
 if(!skill||!mgr||!part||part->GetPartID()!=enThingPart_Actor_Cold)return;
 auto cold=static_cast<IColdPart*>(part);
 auto from=c->GetLoc();
 UID previous=battle().focus;
 bool waited=battle().pending;
 battle().pending=false;
 auto target=rival?rival:choose(world,from,now);
 if(!target){
  if(distance(from,movement().home)>2&&due(now,movement().retry,2000)){movement().retry=now;step(c,movement().home,1,now);}
  return;
 }
 if(previous!=battle().focus){
  battle().pending=!waited&&int(transit::pick(100))>=battle().instant;
  if(!botlog::quiet)record("reaction tick=%lu instant=%d wait=%d",now,battle().instant,int(battle().pending));
  if(battle().pending)return;
 }
 int best=distance(from,target->GetLoc()),hp=target->GetCrtPropNum(enPROP_HP);
 int gap=rival?5:due(now,avoidance().changed,4500)?1:5;
 if(best>gap){
  if(rival)danger::move(world,c,target->GetLoc(),gap,false,now);
  else if(!step(c,target->GetLoc(),gap,now))abandon(now);
  return;
 }
 battle().lastEnemy=now;
 int mp=c->GetCrtPropNum(enPROP_MP);
 auto bag=static_cast<IContainerHolder*>(c->GetPart(enThingPart_Actor_Packet));
 auto status=static_cast<IStatusControl*>(c->GetPart(enThingPart_Crt_Status));
 // A successful cast advances the cursor. A short cooldown never resets it.
 if(!battle().conserve&&due(now,battle().action,1000)){
  for(unsigned offset=0;offset<_countof(loadout::loadState().skills);++offset){
   unsigned idx=indexAt(battle().cursor,offset);
   auto slot=loadout::loadState().skills[idx];WORD id=slot.id;
   if(!id||!slot.program||skill->GetSkillUseStatus(id))continue;
   int rank=skill->GetSkillLevel(id);
   if(rank<=0||rank>mgr->GetSkillMaxLevel(id))continue;
   SUseSkillContext cast;cast.SkillData.wSkillID=id;cast.SkillData.wLevel=WORD(rank);
   auto info=[&](enSkillInfo field){return mgr->GetSkillInfo(cast.SkillData,field);};
   Aim aim=aimOf(slot);
   long range=info(enSKILL_INFO_GUNSHOTMAX);
   if(range>0&&best>range)continue;
   long cost=info(enSKILL_INFO_CONSUMEMP),cd=info(enSKILL_INFO_COLDTIMEID);
   if(cost<0||cost>mp||cd<0||(cd&&!cold->CanOperate(CT_TYPE_SKILL,cd)))continue;
   long need=info(enSKILL_INFO_NEEDGOODS);
   if(need){
    long item=info(enSKILL_INFO_GOODSID),num=info(enSKILL_INFO_GOODSNUM);
    if(!bag||item<=0||num<=0|| (need==1?bag->GetRemoveNumByGoodsID(item):bag->GetNumByGoodsID(item))<DWORD(num))continue;
   }
   long buff=aim==Self?info(enSKILL_INFO_STATUSID):0;
   if(buff>0&&status&&status->FindStatus(buff,FALSE))continue;
   cast.uidTarget=aim==Self?c->GetUID():(aim==Enemy?battle().focus:INVALID_UID);
   cast.ptTargetTile=aim==Self?from:target->GetLoc();
   face(c,target->GetLoc());
   send(c,cast);
   bool locked=cd>0&&!cold->CanOperate(CT_TYPE_SKILL,cd);
   bool active=toggle(slot)&&skill->GetSkillUseStatus(id);
   int after=c->GetCrtPropNum(enPROP_MP);
   if(!locked&&!active&&after==mp&&cd>0&&!(buff>0&&status&&status->FindStatus(buff,FALSE)))continue;
   battle().action=now;battle().cursor=indexAt(idx,1);
   long channel=info(enSKILL_INFO_TIMECTRL);
   battle().hold=channel>0?DWORD(channel):0;
   record("tick=%lu key=%c skill=%d cd=%ld lock=%d mp=%d->%d active=%d",now,loadout::keys[idx],id,cd,locked,mp,after,active);
   if(aim==Enemy){battle().watched=battle().focus;battle().before=hp;battle().damageSkill=id;battle().castTime=now;}
   return;
  }
 }
 SUseSkillContext swing;swing.SkillData.wSkillID=loadout::basicAttack;swing.SkillData.wLevel=1;
 int reach=mgr->GetSkillInfo(swing.SkillData,enSKILL_INFO_GUNSHOTMAX);
 if(reach<1)reach=1;
 if(best>reach){if(rival)danger::move(world,c,target->GetLoc(),reach,false,now);else if(!step(c,target->GetLoc(),reach,now))abandon(now);return;}
 int interval=c->GetCrtPropNum(enPROP_CommA_Time);
 if(interval<=0||!due(now,battle().lastSwing,interval))return;

 swing.uidTarget=battle().focus;swing.ptTargetTile=target->GetLoc();
 face(c,swing.ptTargetTile);
 send(c,swing);
 battle().lastSwing=now;battle().watched=battle().focus;battle().before=hp;battle().damageSkill=loadout::basicAttack;battle().castTime=now;
 record("tick=%lu swing interval=%d distance=%d attack=%d",now,interval,best,c->GetCrtPropNum(enPROP_Magic_A));
}
}
