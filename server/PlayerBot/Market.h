namespace market {

struct MarketState {
 int setup=-1,opened=-1,closed=-1;
 bool live=false,sample=false;
};
inline MarketState& marketState(){return part<MarketState>();}

void giveSample(IActor* a){
 if(currentBot->slotNumber!=3||a->GetActorDBID()!=19633)return;
 auto bag=static_cast<IContainerHolder*>(a->GetPart(enThingPart_Actor_Packet));
 if(!bag||bag->GetNumByGoodsID(80037)||GetFileAttributesA(currentBot->archive_sample_claim)!=INVALID_FILE_ATTRIBUTES)return;
 HANDLE file=CreateFileA(currentBot->archive_sample_claim,GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
 if(file==INVALID_HANDLE_VALUE)return;
 CloseHandle(file);
 SGoods_OSS ctx{};
 ctx.lFrom=EN_TRANS_SYSTEM_OUTOF_WORLD;ctx.enFromIDType=EN_TRANSFER_ID_SYSTEM;
 ctx.lTo=currentBot->botId;ctx.enToIDType=EN_TRANSFER_ID_PLAYER;ctx.dwApproach=RES_TRANSFER_TASK_GIVE;
 ctx.pszAssocID="";ctx.pszDesc="Bot stall sample";
 int added=bag->AddGoodsPacket(80037,1,-1,ctx);
 record("showcase item=80037 added=%d inventory=%lu",added,bag->GetNumByGoodsID(80037));
}
void receive(const char* buf,int n){
 SC_THING_ACTION_HEAD h{};
 if(!buf||n<int(sizeof h)+2)return;
 memcpy(&h,buf,sizeof h);
 if(h.m_wKeyRoot!=CMD_ROOT_THING||h.m_wKeyMain!=ROOTTHING_SC_MAIN_ACTION||
    h.m_wKeySub!=MAKE_MSGID(MAINACTION_CIRCULTYPE_CSC,MAINACTION_MSGID_BTSALE))return;
 auto bytes=(const BYTE*)(buf+sizeof h);n-=sizeof h;
 if(bytes[0]==1&&n>=6)marketState().setup=bytes[5];
 if(bytes[0]==9)marketState().opened=bytes[1];
 if(bytes[0]==10&&n>=6)marketState().closed=bytes[5];
}
void send(IActor* a,BYTE cmd,const void* body=nullptr,int size=0){
 BYTE msg[64]={cmd};
 if(size)memcpy(msg+1,body,size);
 currentBot->host->GetEventServer()->FireAction(msg,size+1,MAKE_MSGID(MAINACTION_CIRCULTYPE_CSC,MAINACTION_MSGID_BTSALE),a->GetEventSrcTypeID(),(DWORD)a);
}
bool close(IActor* a){
 timing::Scope perfScope(timing::Stall);
 if(!marketState().live)return true;
 marketState().closed=-1;send(a,10);
 record("schedule stall close=%d",marketState().closed);
 if(marketState().closed==0||marketState().closed==200)marketState().live=false;
 return !marketState().live;
}
bool open(IActor* a){
 timing::Scope perfScope(timing::Stall);
 int rank=a->GetCrtPropNum(enPROP_Actor_Peerage_Level);
 record("schedule stall eligibility rank=%d gold=%d",rank,buddy::balance(a));
 if(rank<2)return false;
 buddy::Offer offer{};
 buddy::trade(a,static_cast<IContainerHolder*>(a->GetPart(enThingPart_Actor_Packet)),&offer);
 if(!offer.quantity&&(rank<4||buddy::balance(a)<1))return false;
 marketState().setup=marketState().opened=-1;
 char data[32]={1,0,0,0};strcpy(data+4,offer.quantity?"Materials":"Buying MP");
 send(a,1,data,14);
 if(marketState().setup==0){
  if(offer.quantity){
   static_assert(sizeof(offer)==16,"stall sale layout");
   send(a,3,&offer,sizeof offer);
   record("schedule offer quantity=%d price=%d",offer.quantity,offer.price);
  }else{int order[]={202,1,1};send(a,6,order,sizeof order);}
  send(a,9);
 }
 record("schedule stall setup=%d open=%d",marketState().setup,marketState().opened);
 if(marketState().opened==0)return marketState().live=true;
 BOOL cancel=FALSE;send(a,1,&cancel,sizeof cancel);
 return false;
}
}
