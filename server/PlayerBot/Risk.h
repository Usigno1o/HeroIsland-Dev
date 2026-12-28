// Per-slot memory. Tick differences use unsigned arithmetic across GetTickCount wrap.
namespace risk {
constexpr DWORD rest=15*60000;
struct History {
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
  if(actor<0)return false;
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
 int killer=-1;bool seen=false;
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
  killer=-1;seen=true;
  if(!t||t==a)return;
  if(t->GetThingClass()==enThing_Class_Actor){
   int id=static_cast<IActor*>(t)->GetActorDBID();
   if(id>0&&id!=currentBot->botId)killer=id;
  }else if(t->GetThingClass()==enThing_Class_NPC){
   auto c=static_cast<ICreature*>(t);
   int type=c->GetCrtPropNum(enPROP_NPC_Type);
   if(type==enNPCType_wild||type==enNPCType_Camp)killer=0;
  }
 }
};

struct RiskState {
 bool change=false;
 History history;
 Listener listener;
};
inline RiskState& riskState(){return part<RiskState>();}

void note(POINTS p,DWORD now,bool huntingHere){
 int id=riskState().listener.seen?riskState().listener.killer:-1;
 riskState().listener.seen=false;
 riskState().change=huntingHere&&riskState().history.died(id,worldState().mapId,p,now);
 record("risk death map=%d killer=%d hunting=%d change=%d",worldState().mapId,id,huntingHere,riskState().change);
}
}
