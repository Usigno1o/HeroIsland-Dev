
// Only the registered test account; native DB callbacks never mutate the scene.
namespace life {
enum Phase { Idle, Loading, Ready, Active, Stopping, AwaitLogout, Offline, Failed };

struct LifeState {
 Phase phase=Idle;
 SActorLogin_Get original;
 int loaded=0,goodsPending=0;
 bool reading=false,actorPending=false,saveError=false;
 DWORD started=0,saved=0;
 bool requested=false;
 bool waitingForLogin=false;
 unsigned retries=0;
 DWORD retryAt=0;
 bool restRequest=false;
 SGoodsUpdate_Set goods[3];
};
inline LifeState& lifeState(){return part<LifeState>();}

const BYTE containerIds[]={enBag_Equip_Packet,enBag_Kitbag1_2,enBag_Kitbag3_4};

bool acceptBag(int index,const char* out,int len){
 if(index<0||index>=3||!out||len<sizeof(SGoodsGet_Get))return false;
 SGoodsGet_Get h;memcpy(&h,out,sizeof h);
 size_t bytes=h.lGoodsNum*sizeof(SGoodsGet_GetSet);
 if(h.lReturn!=1||bytes>sizeof(SGoodsUpdate_Set::GoodsBuf)||len<sizeof h+bytes)return false;
 for(int n=0;n<h.lGoodsNum;n++){
  SGoodsGet_GetSet item;memcpy(&item,out+sizeof h+n*sizeof item,sizeof item);
  if(item.lContainerID!=containerIds[index]||item.lNum<=0||item.lGoodsID<=0)return false;
 }
 inventory().bags[index].data=h;memcpy(inventory().bags[index].reserved,out+sizeof h,bytes);
 return true;
}

bool valid(const SActorLogin_Get& r){
 return r.lReturn==1&&!strncmp(r.szName,currentBot->botName,sizeof r.szName)&&
   r.lExploitLevel>=1&&(r.lCampID==1||r.lCampID==0)&&gates::allowed(r.lCurMapID)&&r.lGMPurview==0;
}
struct Sink final:IVestibuleSink {
 Identity* owner=nullptr;
 void OnRet(long idx,int ret,int user,int req,char* out,int len,char*,int) override {
  Bind bind(owner);
  if(user!=currentBot->botUserId||idx!=currentBot->botId)return;
  long result=-1;if(out&&len>=4)memcpy(&result,out,4);
  record("life reply request=%d ret=%d result=%ld bytes=%d",req,ret,result,len);
  if(req==REQUESTID_ACTOR_LOGIN&&lifeState().phase==Loading){
   if((ret==-1||ret==VESTIBULE_RET_REQ_FAILED)&&lifeState().retries<3){
    DWORD delay=1000u<<lifeState().retries++;
    lifeState().retryAt=GetTickCount()+delay;
    lifeState().waitingForLogin=true;
    record("life login retry delay=%lu",delay);
    return;
   }
   lifeState().phase=Failed;
   if(ret!=VESTIBULE_RET_RECV_RESULT||!out||len<sizeof(lifeState().original))return;
   memcpy(&lifeState().original,out,sizeof lifeState().original);
   record("growth load level=%d total=%ld",lifeState().original.lExploitLevel,lifeState().original.lExploitAll);
   record("life load size=%u clan=%ld level=%d map=%d at=%d,%d hp=%d mp=%d",sizeof lifeState().original,lifeState().original.lClanID,lifeState().original.lExploitLevel,lifeState().original.lCurMapID,lifeState().original.lCurMapLocX,lifeState().original.lCurMapLocY,lifeState().original.lCurHP,lifeState().original.lCurPW);
   if(valid(lifeState().original)){worldState().empire=lifeState().original.lCampID==0;worldState().mapId=lifeState().original.lCurMapID;lifeState().phase=Ready;lifeState().retries=0;}
  }
  if(req==REQUESTID_GOODS_GET&&lifeState().phase==Ready&&lifeState().reading){
   lifeState().reading=false;
   if(ret!=VESTIBULE_RET_RECV_RESULT||!acceptBag(lifeState().loaded,out,len)){
    record("life invalid inventory %d",lifeState().loaded);lifeState().phase=Failed;return;
   }
   record("life bag=%d count=%d",lifeState().loaded,inventory().bags[lifeState().loaded].data.lGoodsNum);++lifeState().loaded;
  }
  if(req==REQUESTID_GOODS_UPDATE||req==REQUESTID_ACTOR_UPDATE){
   if(ret!=VESTIBULE_RET_RECV_RESULT||result!=1)lifeState().saveError=true;
   if(req==REQUESTID_GOODS_UPDATE&&lifeState().goodsPending>0)--lifeState().goodsPending;
   if(req==REQUESTID_ACTOR_UPDATE)lifeState().actorPending=false;
   if(!lifeState().goodsPending&&!lifeState().actorPending&&!lifeState().saveError){
    InterlockedIncrement(&telemetry::acks);record("life save acknowledged");
    if(timing::measure(timing::Files,[&]{return GetFileAttributesA(currentBot->file_init);})!=INVALID_FILE_ATTRIBUTES)
     MoveFileExA(currentBot->file_init,currentBot->archive_initialized,MOVEFILE_REPLACE_EXISTING);
   }
  }
  if(req==REQUESTID_ACTOR_LOGOUT&&lifeState().phase==AwaitLogout)lifeState().phase=(ret==VESTIBULE_RET_RECV_RESULT&&result==1)?Offline:Failed;
 }
};
struct DbState {
 Sink sink;
};
inline DbState& dbState(){return part<DbState>();}

template<class T> bool send(int op,T &value){
 timing::Scope perfScope(timing::DbSubmit);
 auto v=currentBot->host->GetVestibuleClient();
 return v&&v->Request(currentBot->botId,op,currentBot->botUserId,(char*)&value,sizeof value,&dbState().sink);
}
void begin(){
 timing::Scope perfScope(timing::Login);
 // Only start the DB timeout after admission. This also covers transfers and wakeups.
 lifeState().phase=Loading;
 if(lifeState().retryAt&&LONG(GetTickCount()-lifeState().retryAt)<0)return;
 lifeState().retryAt=0;
 lifeState().waitingForLogin=!loginRequests.take(currentBot->slotNumber);
 if(lifeState().waitingForLogin)return;
 auto users=currentBot->host->GetUserListManager();
 if(!users||users->GetActorByActorID(currentBot->botId)||users->GetActorByUserID(currentBot->botUserId)||users->GetActor(currentBot->botName)){
  record("life identity unavailable");lifeState().phase=Failed;return;
 }
 SActorLogin_Set_MyEx req;
 req.lActorID=currentBot->botId;req.lUserID=currentBot->botUserId;strcpy(req.szIP,"127.0.0.1");
 lifeState().phase=Loading;lifeState().started=GetTickCount();
 if(!send(REQUESTID_ACTOR_LOGIN,req))lifeState().phase=Failed;
 record("life login request state=%d expected=%u",lifeState().phase,sizeof lifeState().original);
}

bool prepare(){
 timing::Scope perfScope(timing::Login);
 if(lifeState().loaded<3){
  if(GetTickCount()-lifeState().started>15000){lifeState().phase=Failed;record("life inventory timeout");return false;}
  if(!lifeState().reading){
   SGoodsGet_Set q;q.lActorID=currentBot->botId;q.lContainerID=containerIds[lifeState().loaded];lifeState().reading=true;
   if(!send(REQUESTID_GOODS_GET,q))lifeState().phase=Failed;
  }
  return false;
 }

 if(!lifeState().requested){
  auto vars=currentBot->host->GetInteractServer();
  if(!vars){lifeState().phase=Failed;return false;}
  lifeState().requested=true;lifeState().started=GetTickCount();
  // No socket. Index zero is reserved. Give the local asynchronous read time to finish.
  vars->VarDataLoad(0,0,currentBot->botUserId,currentBot->botId,0);
  record("life interaction requested");
  return false;
 }
 return GetTickCount()-lifeState().started>=2000;
}
void enter(IActor* a){
 timing::Scope perfScope(timing::LoginEvent);
 lifeState().phase=Active;lifeState().started=lifeState().saved=GetTickCount();
 SS_PLAYER_LOGIN_LOGOUT msg;
 msg.lJumpType=LOGIN_USER_JUMP_TYPE_FIRST_LOGIN;
 record("life PLAYERLOGIN start clan=%d",a->GetCrtPropNum(enPROP_Actor_ClanID));
 currentBot->host->GetEventServer()->FireResponse((BYTE*)&msg,sizeof msg,
  MAKE_MSGID(MAINACTION_CIRCULTYPE_SS,MAINACTION_MSGID_PLAYERLOGIN),a->GetEventSrcTypeID(),(DWORD)a);
 record("life PLAYERLOGIN returned");
 if(timing::measure(timing::Files,[&]{return GetFileAttributesA(currentBot->file_init);})!=INVALID_FILE_ATTRIBUTES)lifeState().saved-=29000;
}
static_assert(sizeof(SActorUpdate_Set)-offsetof(SActorUpdate_Set,szName)==
              sizeof(SActorLogin_Get)-offsetof(SActorLogin_Get,szName),"DB layouts changed");
bool save(IActor* a,bool final){
 timing::Scope perfScope(timing::Save);
 if(!a||a->GetActorDBID()!=currentBot->botId||a->GetUserDBID()!=currentBot->botUserId||a->GetMapID()!=worldState().mapId)return false;
 SActorUpdate_Set data;
 memcpy(&data.szName,&lifeState().original.szName,sizeof(data)-offsetof(SActorUpdate_Set,szName));
 data.lConfig=0;
 int len=sizeof data;
 if(!a->OnGetDBContext((char*)&data,len)||data.lActorID!=currentBot->botId||data.lUserID!=currentBot->botUserId||
    strncmp(data.szName,currentBot->botName,sizeof data.szName)||(data.lCurMapID!=worldState().mapId&&!(fieldTrial::active()&&worldState().mapId==122&&data.lCurMapID==103))||data.lGMPurview){record("life export rejected actor=%ld user=%ld map=%ld",data.lActorID,data.lUserID,data.lCurMapID);return false;}
 auto part=[&](THING_PART id,void* buf,int size){
  auto p=a->GetPart(id);return p&&p->GetPartID()==id&&p->OnGetDBContext((char*)buf,size);
 };
 #define EXPORT_PART(key,field) if(!part(key,data.field,sizeof data.field)){record("life missing " #field);return false;}
 EXPORT_PART(enThingPart_Crt_Skill,BattSkillBuffer)
 EXPORT_PART(enThingPart_Actor_WorkSkill,LiveSkillBuffer)
 EXPORT_PART(enThingPart_Crt_Status,StatusBuffer)
 EXPORT_PART(enThingPart_Actor_Cold,ColdTimeBuffer)
 EXPORT_PART(enThingPart_Actor_Pet,PetBuffer)
 if(buddy::petState().enabled)buddy::restore((BYTE*)data.PetBuffer);
 EXPORT_PART(enThingPart_Actor_Vehical,VehicalBuffer)
 #undef EXPORT_PART
 auto gear=static_cast<IContainerHolder*>(a->GetPart(enThingPart_Actor_Equip));
 auto pack=static_cast<IContainerHolder*>(a->GetPart(enThingPart_Actor_Packet));
 int sz=sizeof data.BagGoodsBuffer;
 if(!gear||!pack||!pack->OnGetDBContextEx((char*)data.BagGoodsBuffer,sz)){record("life pack export failed");return false;}
 gear->GetAppearRes((int*)data.AppearRes);
 if(final){
  autoGear::snapshot(a,"final");
  data.lLastTime=(long)time(nullptr);
  if(auto depot=a->GetPart(enThingPart_Actor_Depot))depot->OnMessage(IStoreKit::enmSTKMSG_SAVE,nullptr,0);
  if(auto house=a->GetPart(enThingPart_Actor_HouseStorage))house->OnMessage(enSKM_SAVE,nullptr,0);
 }
 record("growth save level=%d total=%ld",data.lExploitLevel,data.lExploitAll);
 if(fieldTrial::active()||exchangeTest::active()){
  auto& origin=lifeState().original;
  data.lCurMapID=origin.lCurMapID;data.lCurMapLocX=origin.lCurMapLocX;data.lCurMapLocY=origin.lCurMapLocY;
  data.lCurHP=origin.lCurHP;data.lCurPW=origin.lCurPW;
 }
 record("life save final=%d clan=%ld at=%d,%d hp=%d mp=%d",final,data.lClanID,data.lCurMapLocX,data.lCurMapLocY,data.lCurHP,data.lCurPW);
 if(lifeState().goodsPending||lifeState().actorPending||lifeState().saveError)return false;
 
 for(auto& g:lifeState().goods)g=SGoodsUpdate_Set();
 int bytes=sizeof lifeState().goods;
 if(!pack->OnGetDBContext((char*)lifeState().goods,bytes))return false;
 bytes=sizeof lifeState().goods[0];
 if(!gear->OnGetDBContext((char*)&lifeState().goods[0],bytes))return false;
 int red=0,blue=0;
 for(int i=0;i<3;i++){
  auto &g=lifeState().goods[i];
  if(g.lActorID!=currentBot->botId||g.lContainerID!=containerIds[i]||g.lGoodsNum*sizeof(SGoodsGet_GetSet)>sizeof g.GoodsBuf){
   record("life bad export bag=%d actor=%ld container=%d count=%d",i,g.lActorID,g.lContainerID,g.lGoodsNum);return false;
  }
  for(int j=0;j<g.lGoodsNum;j++){
   SGoodsGet_GetSet item;memcpy(&item,g.GoodsBuf+j*sizeof item,sizeof item);
   if(item.lGoodsID==102)red+=item.lNum;
   if(item.lGoodsID==202)blue+=item.lNum;
  }
 }
 record("life inventory save %d/%d/%d red=%d blue=%d",lifeState().goods[0].lGoodsNum,lifeState().goods[1].lGoodsNum,lifeState().goods[2].lGoodsNum,red,blue);
 if(final&&worldState().crossing&&worldState().crossing!=&worldState().dispatch.shuttle){
  if(worldState().crossing->from!=worldState().mapId)return false;
  data.lCurMapID=worldState().crossing->to;data.lCurMapLocX=worldState().crossing->landing.x;data.lCurMapLocY=worldState().crossing->landing.y;
 }
 InterlockedIncrement(&telemetry::saves);lifeState().goodsPending=3;lifeState().actorPending=true;
 for(auto &g:lifeState().goods)if(!send(REQUESTID_GOODS_UPDATE,g)){lifeState().saveError=true;return false;}
 if(!send(REQUESTID_ACTOR_UPDATE,data)){lifeState().saveError=true;return false;}
 return true;
}

bool tick(IActor* a){
 timing::Scope perfScope(timing::Session);
 auto w=currentBot->host->GetGameWorld(worldState().mapId);
 if(!w||!a||w->GetActorByActorID(currentBot->botId)!=a){lifeState().phase=Failed;record("life lost scene");return false;}
 buddy::maintain(a);
 DWORD now=GetTickCount();
 if(lifeState().goodsPending||lifeState().actorPending||lifeState().saveError)return false;
 if(lifeState().phase==Stopping){
  SActorLogout_Set req;req.lUserID=currentBot->botUserId;req.lActorID=currentBot->botId;
  lifeState().phase=AwaitLogout;
  bool submitted=send(REQUESTID_ACTOR_LOGOUT,req);
  if(!submitted){lifeState().phase=Failed;return false;}
  social::publish(a,true);
  record("life logout submitted=%d",submitted);
  return false;
 }
 if(!worldState().crossing&&now-lifeState().saved>=30000){lifeState().saved=now;if(!save(a,false))record("life autosave failed");return false;}
 if(!worldState().crossing&&!lifeState().restRequest&&(timing::measure(timing::Files,[&]{return controls::attributes(currentBot->file_logout);})==INVALID_FILE_ATTRIBUTES||
    !MoveFileExA(currentBot->file_logout,currentBot->archive_logout_used,MOVEFILE_REPLACE_EXISTING)))return true;
 if(transit::transitState().riding)transit::cancel();
 lifeState().restRequest=false;market::close(a);
 lifeState().phase=Stopping;
 SS_PLAYER_LOGIN_LOGOUT msg;
 msg.lJumpType=LOGIN_USER_JUMP_TYPE_NULL;
 record("life PLAYERLOGOUT start");
 a->OnMessage(MAKE_MSGID(MAINACTION_CIRCULTYPE_SS,MAINACTION_MSGID_PLAYERLOGOUT),(LPCSTR)&msg,sizeof msg);
 if(!save(a,true)){lifeState().phase=Failed;record("life final save failed");}
 return false;
}
}
