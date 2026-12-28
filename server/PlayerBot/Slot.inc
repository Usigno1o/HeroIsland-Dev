#include "Loadout.h"

struct WorldState {
 int mapId=25;
 bool empire=false;
 int homeMap() const{return empire?9:25;}
 const gates::Edge* crossing=nullptr;
 bool hunting=true;
 struct Dispatch {
  unsigned ticket=0;int destination=0;POINTS at{};DWORD check=0,cool=0;
  bool reserve=false,landed=false;gates::Edge shuttle{};
 } dispatch;
};
inline WorldState& worldState(){return part<WorldState>();}

static_assert(sizeof(SBuild_Actor)==28 && offsetof(SActorLogin_Get,lCurMapID)==158,"layout");

void record(const char *fmt,...){
 timing::Scope perfScope(timing::Log);
 char line[2048];
 int n=sprintf_s(line,"%lu ",GetCurrentProcessId());
 va_list ap;va_start(ap,fmt);
 int body=_vsnprintf_s(line+n,sizeof(line)-n-2,_TRUNCATE,fmt,ap);
 va_end(ap);
 if(body<0)body=sprintf_s(line+n,sizeof(line)-n,"log formatting failed or too long");
 n+=body;line[n++]='\r';line[n++]='\n';
 currentBot->log.append(currentBot->archive_txt,line,n);
}

#include "Social.h"

struct Bag {SGoodsGet_Get data; char reserved[65536];};
struct Inventory {
 Bag bags[3]{};
};
inline Inventory& inventory(){return part<Inventory>();}

#include "Companion.h"
#include "AutoGear.h"
#include "Growth.h"
#include "Transit.h"
#include "Market.h"
#include "CampRadio.h"
#include "FieldTrial.h"
#include "BourseTest.h"
#include "Life.h"
struct LocalSession final : IConnectSink {
 IActor *actor=nullptr;
 bool closed=false;
 char flags[65536]{};
 void OnRecv(LPCSTR,int) override {}
 void OnCloseConnect() override {closed=true;}
 DWORD GetSocketID() override {return INVALID_SOCKET;}
 CONN_STATE GetConnectSinkState() override {return closed?enConnState_Logout:enConnState_Running;}
 IActor* GetActor() override {return actor;}
 BOOL StartConnectSink(DWORD,DWORD) override {return FALSE;}
 BOOL Clean() override {closed=true;return TRUE;}
 BOOL IsHaveUsed() override {return !closed;}
 BOOL KickUser(DWORD,SC_ERRORCODE_MSGFORMAT&) override {return Clean();}
 Identity* owner=nullptr;
 BOOL SendData(LPCSTR buf,int n) override {Bind bind(owner);if(!closed&&actor&&exchangeTest::active())exchangeTest::receive(buf,n);if(!closed&&actor)radioAid::receive(actor,buf,n);if(!closed&&actor)market::receive(buf,n);if(!closed&&actor)social::socialState().inbox.receive(buf,n,GetTickCount());return !closed;}
 void OnMessage(DWORD m,LPCSTR,int) override {if(m==enConnSink_UserLogout)closed=true;}
 BOOL CloseConnect(CLOSE_CONN) override {return Clean();}
 BOOL GetClientInfo(char*,WORD&) override {return FALSE;}
 void OnRet(long,int,int,int,char*,int,char*,int) override {}
 void RegGetUserData(DWORD,BOOL,BOOL) override {}
 void SetCanOpt(BOOL) override {}
 char* GetActorFlags(int) override {return flags;}
};
// Retain the whole input for the lifetime of the scene. Packed equipment records follow the 133-byte header.
struct Role {SActorLogin_Get data; char reserved[262144];};

struct ActorState {
 SBuild_Actor args;
 LocalSession session;
 Role role{};
};
inline ActorState& actorState(){return part<ActorState>();}

static_assert(offsetof(Bag,reserved)==sizeof(SGoodsGet_Get),"bag alignment");
void inspectLoadout(IThing *p){
 auto c=static_cast<ICreature*>(p);
 const int hp=c->GetCrtPropNum(enPROP_HP_Max), mp=c->GetCrtPropNum(enPROP_MP_Max);
 if(life::lifeState().phase==life::Idle&&hp>0&&mp>0&&c->GetCrtPropNum(enPROP_Actor_Exploit_Level)==loadout::level){
  c->AddCrtPropNum(enPROP_HP,hp-c->GetCrtPropNum(enPROP_HP),enCrtProp_Update_NoSync);
  c->AddCrtPropNum(enPROP_MP,mp-c->GetCrtPropNum(enPROP_MP),enCrtProp_Update_NoSync);
 }
 record("level=%d hp=%d/%d mp=%d/%d magic=%d",c->GetCrtPropNum(enPROP_Actor_Exploit_Level),c->GetCrtPropNum(enPROP_HP),c->GetCrtPropNum(enPROP_HP_Max),c->GetCrtPropNum(enPROP_MP),mp,c->GetCrtPropNum(enPROP_Magic_A));
 auto gear=c->GetPart(enThingPart_Actor_Equip);
 auto skill=c->GetPart(enThingPart_Crt_Skill);
 if(!gear||!skill||gear->GetPartID()!=enThingPart_Actor_Equip||skill->GetPartID()!=enThingPart_Crt_Skill){record("part mismatch");return;}
 int appearance[64]={};static_cast<IContainerHolder*>(gear)->GetAppearRes(appearance);
 int visible=0;for(int i=3;i<22;i++)if(appearance[i])visible++;
 record("appearance non-hair parts=%d defense=%d",visible,c->GetCrtPropNum(enPROP_Close_D));
 SGoodsUpdate_Set out;
 int size=sizeof(out);
 if(gear->OnGetDBContext((char*)&out,size))
  record("equipped=%d starterMatch=%d",out.lGoodsNum,loadout::checkItems(out.GoodsBuf,out.lGoodsNum));
 BYTE snapshot[4096]={};size=sizeof(snapshot);
 if(skill->OnGetDBContext((char*)snapshot,size))
  record("heroes=%d,%d active=%d,%d eight skills verified=%d",snapshot[0],snapshot[1],snapshot[18],snapshot[19],loadout::checkSkills(snapshot));
}
void prepareRole(bool init=true){
 auto &r=actorState().role.data;
 if(init){
 r.lReturn=1;
 for(auto &b:inventory().bags){b.data.lReturn=1;b.data.lGoodsNum=0;}
 strcpy(r.szName,currentBot->botName);
 r.lSex=1;r.lCampID=1;r.lFaceID=1;r.lHairStyle=1;
 r.lCurMapID=r.lBackMapID=worldState().mapId;
 r.lCurMapLocX=r.lBackMapLocX=140;r.lCurMapLocY=r.lBackMapLocY=310;
 r.lCurHP=100;r.lCurPW=50;r.lCurJE=100;loadout::fill(r,inventory().bags[0].data,inventory().bags[0].reserved,currentBot->botId);
 }else r=life::lifeState().original;
 actorState().args.pData=&r;actorState().args.pConnectSink=&actorState().session;
 actorState().args.nActorDBID=currentBot->botId;actorState().args.nUserDBID=currentBot->botUserId;
 actorState().args.pEquip_Packet=&inventory().bags[0].data;actorState().args.pArray_Bags1_2=&inventory().bags[1].data;actorState().args.pArray_Bags3_4=&inventory().bags[2].data;
}
#include "SkillBar.h"
#include "Follow.h"
#include "Identity.h"
void spawn(){
 fieldTrial::setup();exchangeTest::setup();
 timing::Scope perfScope(timing::Login);
 IGameWorld *world=currentBot->host->GetGameWorld(worldState().mapId);
 IThingFactory *factory=currentBot->host->GetThingFactory(worldState().mapId);
 if(!world||!factory||factory->GetMapID()!=worldState().mapId){record("map not ready");return;}
 record("map ready");
 auto users=currentBot->host->GetUserListManager();
 if(!users||world->GetActorByActorID(currentBot->botId)||!available(users,currentBot->botId,currentBot->botUserId,currentBot->botName)){
  record("identity occupied or global list unavailable");return;
 }
 if(life::lifeState().phase!=life::Ready)return;
 auto option=[](const char* k){return (int)GetPrivateProfileIntA("bot",k,-1,currentBot->file_profile_ini);};
 int range=option("radius"),hunt=option("hunt");
 if(option("slot")!=currentBot->slotNumber||range<1||range>24||hunt<0||hunt>1){record("invalid profile");return;}
 int camp=option("camp"),instant=option("instant");
 if(camp!=life::lifeState().original.lCampID||instant<0||instant>100){record("camp/profile mismatch");return;}
 auto& pref=follow::risk::riskState().aid;
 pref.chance=option("aidChance");pref.radius=option("aidRadius");
 if(pref.chance<0||pref.chance>100)pref.chance=50;
 if(pref.radius<0||pref.radius>48)pref.radius=20;
 follow::combat::battle().instant=instant;
 follow::combat::battle().pending=false;
 follow::combat::targets().radius=range;worldState().hunting=hunt!=0;
 auto b=life::lifeState().original.BattSkillBuffer;
 bool fresh=!b[MAX_ACTOR_HERO_NUM]&&!b[MAX_ACTOR_HERO_NUM+1];
 bool bootstrap=timing::measure(timing::Files,[&]{return GetFileAttributesA(currentBot->file_init);})!=INVALID_FILE_ATTRIBUTES;
 bool empty=!inventory().bags[0].data.lGoodsNum&&!inventory().bags[1].data.lGoodsNum&&!inventory().bags[2].data.lGoodsNum;
 if(fresh&&(!bootstrap||currentBot->slotNumber<6||!empty)){record("missing saved skills, not resetting");return;}
 for(int h=0;h<2;h++)loadout::loadState().heroes[h]=fresh?option(h?"second":"first"):b[MAX_ACTOR_HERO_NUM+h];
 if(fresh)for(int i=0;i<8;i++){
  char key[]="rank0";key[4]+=i;
  int rank=option(key);if(rank<1||rank>10)return;
  loadout::loadState().ranks[i]=BYTE(rank);
 }
 if(!loadout::load()){record("invalid skill bar, spawn cancelled");return;}
 if(!fresh){
  for(auto &skill:loadout::loadState().skills){
   skill.rank=0;
   for(int off=MAX_ACTOR_HERO_NUM+MAX_ACTOR_ENABLE_HERO_NUM;off+4<=sizeof life::lifeState().original.BattSkillBuffer&&b[off];off+=4)
    if(b[off]==skill.id){skill.rank=b[off+1];break;}
  }
 }
 prepareRole(false);
 auto &r=actorState().role.data;
 if(bootstrap&&empty){
  int red=option("red"),blue=option("blue");if(red<0||red>10||blue<0||blue>10)return;
  loadout::loadState().amounts[1]=red;loadout::loadState().amounts[2]=blue;
  SActorLogin_Get seed;
  loadout::fill(seed,inventory().bags[0].data,inventory().bags[0].reserved,currentBot->botId);
  if(fresh)memcpy(r.BattSkillBuffer,seed.BattSkillBuffer,sizeof r.BattSkillBuffer);
 }
 record("profile fresh=%d seed=%d items=%d/%d/%d heroes=%d,%d",fresh,bootstrap&&empty,inventory().bags[0].data.lGoodsNum,inventory().bags[1].data.lGoodsNum,inventory().bags[2].data.lGoodsNum,loadout::loadState().heroes[0],loadout::loadState().heroes[1]);
 if(!fieldTrial::place(r)){record("duel no free tile");return;}
 if(exchangeTest::active()){r.lCurMapID=2;r.lCurMapLocX=245+currentBot->slotNumber;r.lCurMapLocY=155;}
 if(r.lCurHP<=0)r.lCurHP=1;
 buddy::petState().enabled=option("buddy")==1;
 if(buddy::petState().enabled)buddy::seed(r);
 record("creating");
 IThing *p=timing::measure(timing::ActorCreate,[&]{return factory->CreateThing(enThing_Class_Actor,(LPCSTR)&actorState().args,sizeof(actorState().args));});
 if(!p||p->GetThingClass()!=enThing_Class_Actor){record("factory failed");return;}
 actorState().session.actor=world->GetActorByActorID(currentBot->botId);
 if((void*)p!=actorState().session.actor||world->GetThing(p->GetUID())!=p){record("registry failed");return;}
 POINTS loc=p->GetLoc();
 record("actor %s uid=%lld map=%d x=%d y=%d",p->GetName(),p->GetUID(),p->GetMapID(),loc.x,loc.y);
 UID ids[1024]={};int n=sizeof(ids);
 if(world->Get9GridActor(loc,(LPCSTR)ids,n)&&n<=1024)
  for(int i=0;i<n;i++)if(ids[i]==p->GetUID()){record("grid verified");
   inspectLoadout(p);
   auto holder=static_cast<IContainerHolder*>(actorState().session.actor->GetPart(enThingPart_Actor_Packet));
   if(!holder)return;
   record("inventory live red=%lu blue=%lu",holder->GetNumByGoodsID(102),holder->GetNumByGoodsID(202));
   if(MoveFileExA(currentBot->file_supply,currentBot->archive_supply_used,MOVEFILE_REPLACE_EXISTING)){
    auto c=static_cast<ICreature*>(p);
    c->AddCrtPropNum(enPROP_HP,-c->GetCrtPropNum(enPROP_HP)*2/3,enCrtProp_Update_NoSync);
    c->AddCrtPropNum(enPROP_MP,-c->GetCrtPropNum(enPROP_MP)*4/5,enCrtProp_Update_NoSync);
    follow::supply::supplies().probeAt=GetTickCount();
   }
   // The local actor lives until the scene server stops. UnLoadAllModules clears the list.
   auto a=actorState().session.actor;
   if(a->GetActorDBID()!=currentBot->botId||a->GetUserDBID()!=currentBot->botUserId||strcmp(a->GetName(),currentBot->botName)||
      !available(users,currentBot->botId,currentBot->botUserId,currentBot->botName)){record("identity conflict before publish");return;}
   int count=users->CountActorNumber();
   users->AddActor(a);
   record("identity published before=%d after=%d duplicateBlocked=%d",count,users->CountActorNumber(),
     !available(users,currentBot->botId,currentBot->botUserId,currentBot->botName));
   inspectIdentity(p);
   if(users->GetActorByActorID(currentBot->botId)!=a||users->GetActorByUserID(currentBot->botUserId)!=a||
      users->GetActor(currentBot->botName)!=a){record("identity publish failed");return;}
   record("faction db=%d live=%d map=%d instant=%d",camp,a->GetCrtPropNum(enPROP_CampID),worldState().mapId,instant);
   social::publish(a);
   follow::movement().uid=p->GetUID();
   follow::risk::riskState().listener.seen=false;
   follow::risk::riskState().change=false;
   record("risk subscribed=%d",a->SubscibeMessage(follow::risk::eventId,&follow::risk::riskState().listener,"PlayerBot death"));
   follow::movement().home=loc;
   life::enter(a);
   growth::init(a,option("levelCap"));
   autoGear::snapshot(a,"login");
   autoGear::init(option("gear"));
   if(exchangeTest::active()){exchangeTest::snapshot(a);return;}
   if(buddy::petState().enabled)buddy::begin(a);
   if(fieldTrial::active()){fieldTrial::enter(a);return;}
   if(gates::field(worldState().mapId))follow::outing::init(a);
   follow::travel::init(a);
   follow::schedule::configure(option);
   follow::schedule::init(worldState().hunting&&option("schedule")==1);
   return;}
 record("grid missing");
}
#include "Whisper.h"
#include "Detach.h"
void runStep(){
 if(life::lifeState().waitingForLogin){life::begin();return;}
 if(life::lifeState().phase==life::Offline){detach();
  if(worldState().crossing&&life::lifeState().phase==life::Idle){
   worldState().crossing=nullptr;actorState().session.closed=false;follow::movement().attempted=true;life::begin();
  }
  return;}
 if(life::lifeState().phase==life::Ready){
  if(!life::prepare()||!admission.take(currentBot->slotNumber))return;
  spawn();
  if(life::lifeState().phase==life::Ready)life::lifeState().phase=life::Failed;
  return;
 }
 if(follow::movement().uid&&(life::lifeState().phase==life::Active||life::lifeState().phase==life::Stopping)){
  if((actorState().session.closed&&life::lifeState().phase!=life::Stopping)||!life::tick(actorState().session.actor))return;
  if(exchangeTest::active()){exchangeTest::tick(actorState().session.actor);return;}
  growth::tick(actorState().session.actor);
  if(buddy::petState().enabled&&!transit::transitState().riding&&!market::marketState().live)buddy::update(actorState().session.actor);
  if(worldState().hunting)follow::update();
  if(follow::movement().uid&&!actorState().session.closed){social::tick(actorState().session.actor);social::whisperTick(actorState().session.actor);}
  if(follow::movement().uid&&!actorState().session.closed&&timing::measure(timing::Files,[&]{return controls::attributes(currentBot->file_identity);})!=INVALID_FILE_ATTRIBUTES&&
     MoveFileExA(currentBot->file_identity,currentBot->archive_identity_used,MOVEFILE_REPLACE_EXISTING))
   inspectIdentity(actorState().session.actor);
  return;
 }
 if(life::lifeState().phase==life::Idle&&follow::schedule::wake(GetTickCount())){actorState().session.closed=false;follow::movement().attempted=true;life::begin();return;}
 if(follow::movement().attempted||timing::measure(timing::Files,[&]{return controls::attributes(currentBot->file_once);})==INVALID_FILE_ATTRIBUTES)return;
 follow::schedule::scheduleState().sleeping=false;
 if(!MoveFileExA(currentBot->file_once,currentBot->archive_used,MOVEFILE_REPLACE_EXISTING))return;
 actorState().session.closed=false;follow::movement().attempted=true;life::begin();
}
void snapshot(telemetry::Row& r){
 r.slot=currentBot->slotNumber;r.id=currentBot->botId;r.phase=int(life::lifeState().phase);r.map=worldState().mapId;
 r.state=follow::schedule::scheduleState().sleeping?5:int(follow::schedule::scheduleState().mode);
 if(life::lifeState().phase!=life::Active||!actorState().session.actor||actorState().session.closed)return;
 auto w=currentBot->host->GetGameWorld(worldState().mapId);auto a=actorState().session.actor;
 if(!w||w->GetActorByActorID(currentBot->botId)!=a)return;
 auto pos=a->GetLoc();r.x=pos.x;r.y=pos.y;r.hp=a->GetCrtPropNum(enPROP_HP);r.mp=a->GetCrtPropNum(enPROP_MP);
 r.level=a->GetCrtPropNum(enPROP_Actor_Exploit_Level);r.target=follow::combat::battle().focus!=0;
}
void step(){runStep();timing::Scope log(timing::Log);currentBot->log.flush();}
