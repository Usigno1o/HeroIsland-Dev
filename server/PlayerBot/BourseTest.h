
// Local integration test, disabled unless explicitly staged. Never handles human sessions.
namespace exchangeTest {
constexpr int item=6000,price=137;
struct State {
 bool enabled=false,visited=false,listed=false,confirmed=false,ordered=false,claimed=false;
 int key=0,mail=0,verified=0,letters=0,candidate=0;bool complete=false;DWORD last=0;
} states[2];
bool pairSlot(){int i=currentBot->slotNumber;return (i==2||i==3)&&currentBot->botId==19630+i;}
State& state(){return states[currentBot->slotNumber-2];}
bool active(){return pairSlot()&&state().enabled;}
bool seller(){return currentBot->slotNumber==3;}
void setup(){
 if(!pairSlot())return;
 state()={};
 if(fieldTrial::active()||GetFileAttributesA("PlayerBot.bourse")==INVALID_FILE_ATTRIBUTES)return;
 state().enabled=true;worldState().mapId=2;
}
auto pack(IActor* a){return static_cast<IContainerHolder*>(a->GetPart(enThingPart_Actor_Packet));}
void snapshot(IActor* a){
 auto bag=pack(a);if(!bag)return;
 record("exchange snapshot map=%d gold=%d item=%d count=%lu",a->GetMapID(),buddy::balance(a),item,bag->GetNumByGoodsID(item));
}
int num(const char* p){int i;memcpy(&i,p,4);return i;}
void receive(const char* p,int n){
 if(!p||n<2)return;
 auto& s=state();WORD root;memcpy(&root,p,2);
 if(root==CMD_ROOT_EMAIL&&n>=2+sizeof(SEmailMsgHeader)){
  p+=2;n-=2;
  SEmailMsgHeader h;memcpy(&h,p,sizeof h);
  record("exchange mail cmd=%d ret=%d size=%d",int(h.sSubCmdId),int(h.sRet),n);
  if(h.sSubCmdId==sc_eMail_Msg&&n==sizeof(SEmailMsg)){
   SEmailMsg msg;memcpy(&msg,p,n);record("exchange notice %.127s",msg.msg);
  }
  if(h.lActorID!=currentBot->botId)return;
  if(h.sSubCmdId==cs_eMail_List&&h.sRet==1){s.letters=s.candidate=0;s.complete=false;}
  if(h.sSubCmdId==cs_eMail_List&&h.sRet==4)s.complete=true;
  if(h.sSubCmdId==cs_eMail_List&&n==sizeof(SEmailListRes)){
   SEmailListRes r;memcpy(&r,p,n);
   ++s.letters;
   if(r.email.lMoney==price&&!r.email.lGoodsID&&r.email.lSendActorID==-1)s.candidate=r.email.EmailID;
   record("exchange letter id=%ld goods=%ld gold=%ld sender=%ld",r.email.EmailID,r.email.lGoodsID,r.email.lMoney,r.email.lSendActorID);
  }
  if(h.sSubCmdId==sc_eMail_Open&&n==sizeof(SEmailOpenRes)){
   SEmailOpenRes r;memcpy(&r,p,n);
   SGoodsGet_GetSet g;if(r.GoodsNum==1)memcpy(&g,r.bGoodsData,sizeof g);
   bool match=seller()?(r.lMoney==price&&!r.GoodsNum):(!r.lMoney&&r.GoodsNum==1&&g.lGoodsID==item&&g.lNum==1);
   s.verified=match&&s.mail==r.EmailID?r.EmailID:0;
   record("exchange open id=%ld gold=%ld goods=%d item=%ld verified=%d",r.EmailID,r.lMoney,int(r.GoodsNum),r.GoodsNum==1?g.lGoodsID:0L,s.verified);
  }
  return;
 }
 SC_THING_ACTION_HEAD h;
 if(root!=CMD_ROOT_THING||n<=int(sizeof h))return;
 memcpy(&h,p,sizeof h);
 if(h.m_wKeyMain!=ROOTTHING_SC_MAIN_ACTION||h.m_wKeySub!=MAKE_MSGID(MAINACTION_CIRCULTYPE_CSC,MAINACTION_MSGID_SYSTEMSALE))return;
 p+=sizeof h;n-=sizeof h;
 record("exchange response cmd=%d bytes=%d",int(BYTE(p[0])),n);
 if(p[0]==16&&n>=2)s.visited=p[1]==1;
 if(p[0]==6&&n>=29){
  record("exchange bill item=%d price=%d key=%d qty=%d",num(p+8),num(p+12),num(p+25),num(p+17));
  if(s.listed&&p[7]==1&&num(p+8)==item&&num(p+12)==price&&num(p+17)==1)s.key=num(p+25);
 }
 if(p[0]==10&&n==17){
  s.confirmed=s.listed&&num(p+1)==item&&num(p+5)==price&&num(p+9)==1;
  record("exchange listed item=%d price=%d fee=%d",num(p+1),num(p+5),num(p+13));
 }
 if(p[0]==11&&n>=14)record("exchange settled buyer=%d item=%d amount=%d key=%d",int(p[1]),num(p+2),num(p+6),num(p+10));
}
void send(IActor* a,void* msg,int size){
 currentBot->host->GetEventServer()->FireAction((BYTE*)msg,size,MAKE_MSGID(MAINACTION_CIRCULTYPE_CSC,MAINACTION_MSGID_SYSTEMSALE),a->GetEventSrcTypeID(),(DWORD)a);
}
void tick(IActor* a){
 auto& s=state();DWORD now=GetTickCount();
 if(now-s.last<400||a->GetMapID()!=2||a->GetActorDBID()!=currentBot->botId)return;
 s.last=now;
 char path[64],used[72];sprintf_s(path,"PlayerBot%d.btest",currentBot->slotNumber);sprintf_s(used,"%s.used",path);
 if(!MoveFileExA(path,used,MOVEFILE_REPLACE_EXISTING))return;
 auto f=fopen(used,"r");if(!f)return;
 int cmd=0,id=0;int fields=fscanf(f,"%d%d",&cmd,&id);fclose(f);
 if(fields<1)return;
 auto b=pack(a);if(!b)return;
 record("exchange request=%d id=%d visited=%d",cmd,id,int(s.visited));
 if(cmd==1){BYTE v[]={16,1};send(a,v,sizeof v);}
 if(cmd==2&&seller()&&s.visited&&!s.listed&&!b->GetNumByGoodsID(item)){
  HANDLE once=CreateFileA("PlayerBot.bourse.seeded",GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
  if(once==INVALID_HANDLE_VALUE)return;CloseHandle(once);
  SGoods_OSS ctx{};ctx.lFrom=EN_TRANS_SYSTEM_OUTOF_WORLD;ctx.enFromIDType=EN_TRANSFER_ID_SYSTEM;
  ctx.lTo=currentBot->botId;ctx.enToIDType=EN_TRANSFER_ID_PLAYER;ctx.dwApproach=RES_TRANSFER_TASK_GIVE;
  ctx.pszAssocID="";ctx.pszDesc="Bourse test";
  record("exchange sample=%d",int(b->AddGoodsPacket(item,1,-1,ctx)));
 }
 if(cmd==3&&seller()&&s.visited&&!s.listed&&b->GetNumByGoodsID(item)==1&&buddy::balance(a)>=5){
  for(int k=0;k<=enC_KitBag4&&!s.listed;k++){
   if(k==enC_Temp||k==enC_Bags)continue;
   auto c=b->GetContainer((EHOLDER_C)k);if(!c)continue;
   for(int i=0;i<c->GetSize();i++){
    auto cell=c->GetGoods(i);if(!cell||cell->GetGoodsID()!=item)continue;
    UID uid=cell->GetUID();auto g=cell->GetGodds();
    if(!g||!b->CanRemoveGoods(currentBot->botId,uid)||g->GetGoodsClass()!=enGoods_Equipment||(g->GetPropNum(enGoodsProp_BindType)&enBind_Trade))continue;
    BYTE v[14]={10};memcpy(v+1,&uid,8);memcpy(v+9,&price,4);v[13]=1;
    s.listed=true;send(a,v,sizeof v);break;
   }
  }
 }
 if(cmd==4&&!seller()&&s.visited&&!s.ordered&&states[1].confirmed&&id>0&&id==states[1].key&&buddy::balance(a)>=price){
  BYTE v[9]={11};memcpy(v+1,&id,4);memcpy(v+5,&price,4);s.ordered=true;send(a,v,sizeof v);
 }
 if(cmd==5){
  auto plugin=static_cast<IEmailPlugin*>(currentBot->host->GetPlugin(eEMailPlugin));
  if(plugin)plugin->GetEmailList(currentBot->botId,0,TRUE);
 }
 if(cmd==6&&id>0){
  s.mail=id;s.verified=0;SEmailOpen r;r.head.sSubCmdId=cs_eMail_Open;r.head.lActorID=r.ActorID=currentBot->botId;r.EmailID=id;
  currentBot->host->GetMessageDispatch()->DispatchRootCmd(CMD_ROOT_EMAIL,a,(char*)&r,sizeof r);
 }
 if(cmd==7&&id>0&&id==s.verified&&!s.claimed){
  s.claimed=true;SEmailUpdate r;r.head.sSubCmdId=cs_eMail_Update;r.head.lActorID=currentBot->botId;r.EmailID=id;
  currentBot->host->GetMessageDispatch()->DispatchRootCmd(CMD_ROOT_EMAIL,a,(char*)&r,sizeof r);
 }
 if(cmd==9&&seller()&&id>0&&s.complete&&s.letters==1&&s.candidate==id&&s.verified==id&&buddy::balance(a)+price<5000000){
  s.complete=false;
  SEmailMsgHeader r;r.sSubCmdId=cs_email_GetMoney;r.lActorID=currentBot->botId;
  currentBot->host->GetMessageDispatch()->DispatchRootCmd(CMD_ROOT_EMAIL,a,(char*)&r,sizeof r);
 }
 if(cmd==8&&s.visited){BYTE v=6;send(a,&v,1);}
 snapshot(a);
}
}
