namespace buddy {

struct PetState {
 bool enabled=false;
 DWORD scan=0;
 bool owned=false;
 bool reserveStock=false;
 UID held;
 DWORD check,retry;
};
inline PetState& petState(){return part<PetState>();}

int space(IContainerHolder* b){
 int size=b->GetContainer()->GetSize();
 for(int i=enC_KitBag1;i<=enC_KitBag4;i++){
  auto c=b->GetContainer((EHOLDER_C)i);if(c)size+=c->GetSize();
 }
 return size;
}

void restore(BYTE* p){
 if(!petState().owned||memcmp(p+33,"Buddy",5))return;
 auto &cfg=currentBot->host->GetPetSystem()->GetPetPubInfo();
 WORD life=WORD(cfg.lMaxLife);
 p[24]=BYTE(cfg.lMaxLoyalty);memcpy(p+26,&life,2);
}
void seed(SActorLogin_Get &r){
 static_assert(sizeof r.BagGoodsBuffer==4*sizeof(SGoodsGet_GetSet),"bag format");
 auto bags=(SGoodsGet_GetSet*)r.BagGoodsBuffer;
 for(int i=0;i<4;i++){
  auto &g=bags[i];
  if(g.lGoodsID)continue;
  g=SGoodsGet_GetSet();g.lGoodsID=9507;g.lContainerID=enBag_Equip_Packet;g.lPlace=i;
  g.lTime=-1;g.lNum=1;g.lFlag=1;
  memcpy(g.ItemName,"BOTBAG",6);memcpy(g.ItemName+6,&currentBot->botId,4);g.ItemName[12]=i;
 }
 auto p=(BYTE*)r.PetBuffer;
 static_assert(sizeof r.PetBuffer>=65,"pet format");
 if(!p[62]&&!p[63]){
  memset(p,0,65);
  auto word=[&](int k,WORD v){memcpy(p+k,&v,2);};
  for(int i=0;i<6;i++)word(2*i,5);
  auto &cfg=currentBot->host->GetPetSystem()->GetPetPubInfo();
  p[24]=BYTE(cfg.lMaxLoyalty);word(26,WORD(cfg.lMaxLife));
  word(28,150);memcpy(p+33,"Buddy",5);word(44,150);p[46]=1;
  memset(p+48,25,7);p[55]=1;word(62,3000);p[64]=1;
 }
 petState().owned=!memcmp(p+33,"Buddy",5);
 if(petState().owned){restore(p);p[64]=1;}
}
void maintain(IActor* a){
 timing::Scope perfScope(timing::Companion);
 auto gear=static_cast<IContainerHolder*>(a->GetPart(enThingPart_Actor_Equip));
 auto eq=gear?gear->GetContainer():nullptr;
 if(!eq)return;
 for(int i=0;i<eq->GetSize();i++){
  auto cell=eq->GetGoods(i);auto g=cell?cell->GetGodds():nullptr;
  if(!g||g->GetGoodsClass()!=enGoods_Equipment)continue;
  int diff=g->GetPropNum(enGoodsProp_WareMax)-g->GetPropNum(enGoodsProp_WareCur);
  if(diff>0){g->AddPropNum(enGoodsProp_WareCur,diff);if(g->GetPropNum(enGoodsProp_WareCur)!=g->GetPropNum(enGoodsProp_WareMax))record("buddy repair failed slot=%d",i);}
 }
}
void begin(IActor* a){
 auto part=static_cast<IPetPart*>(a->GetPart(enThingPart_Actor_Pet));
 if(!part)return;
 part->InitClient(a->GetUID());
 auto b=static_cast<IContainerHolder*>(a->GetPart(enThingPart_Actor_Packet));
 record("buddy online pet=%d capacity=%d",part->GetCurConjuredPet()!=nullptr,space(b));
}
int balance(IActor* a){return a->GetCrtPropNum(enPROP_Actor_M_Hold);}

struct Offer {UID uid;int quantity,price;};
bool stockId(int id){return id==80036||id==80037||id==80040||id==80041||id==80044||id==80045;}
void trade(IActor* a,IContainerHolder* bag,Offer* offer=nullptr){
 timing::Scope perfScope(timing::Sell);
 bool keep=petState().reserveStock&&a->GetCrtPropNum(enPROP_Actor_Peerage_Level)>=2;
 auto db=currentBot->host->GetConfigDataCenter();if(!db||!bag)return;
 for(int k=0;k<=enC_KitBag4;k++){
  if(k==enC_Temp||k==enC_Bags)continue;
  auto c=bag->GetContainer((EHOLDER_C)k);if(!c)continue;
  for(int i=0;i<c->GetSize();i++){
   auto cell=c->GetGoods(i);if(!cell)continue;
   int id=cell->GetGoodsID();
   if(!stockId(id))continue;
   auto g=cell->GetGodds();auto uid=cell->GetUID();
   if(!g||(g->GetPropNum(enGoodsProp_BindType)&(enBind_Sell_NPC|enBind_Trade))||!bag->CanRemoveGoods(currentBot->botId,uid))continue;
   auto &p=db->GetGoodsBaseProp(id);
   int n=cell->GetNumber(),money=balance(a);
   if(p.lGoodsID!=id||p.lCanntSell||p.lSellPrice<0||p.lSellMorale||n<=0||money<0||1LL*p.lSellPrice*n+money>5000000)continue;
   if(keep&&n<=100){
    if(offer){*offer={uid,n,int(max(1,p.lSellPrice))};return;}
    keep=false;
    
    if(petState().held!=uid){petState().held=uid;record("schedule stock id=%d count=%d",id,n);}
    continue;
   }
   if(offer)continue;
   auto before=bag->GetNumByGoodsID(id);
   auto rc=bag->RemoveGoods(uid,n,TRUE,TRUE,(EHOLDER_C)k);
   if(rc!=RESULT_REMOVEGOODS_SUCCEED&&rc!=RESULT_REMOVEGOODS_SUCCEED_CLEAN)continue;
   if(before!=bag->GetNumByGoodsID(id)+n){record("buddy sale count mismatch");return;}
   if(p.lSellPrice>0)a->AddMoneyORExp(enAddF_Money,n*p.lSellPrice,RES_CREATE_NPC,id,"Bot sale");
   record("buddy sale id=%d count=%d gold=%d->%d",id,n,money,balance(a));
   if(balance(a)!=money+n*p.lSellPrice){record("buddy sale balance mismatch");return;}
  }
 }
}
void update(IActor* a){
 timing::Scope perfScope(timing::Companion);
 DWORD now=GetTickCount();
 if(now-petState().scan<1200||a->IsDying())return;
 petState().scan=now;
 
 bool report=now-petState().check>=8000;
 if(report){petState().check=now;trade(a,static_cast<IContainerHolder*>(a->GetPart(enThingPart_Actor_Packet)));}
 auto part=static_cast<IPetPart*>(a->GetPart(enThingPart_Actor_Pet));
 auto pet=part?part->GetCurConjuredPet():nullptr;
 auto info=part?part->GetCurConjuredPetInfo():nullptr;
 if(!petState().owned)return;
 if(!pet){
  // Let the original summon action enforce death cooldown and level checks.
  
  if(part&&now-petState().retry>=15000){
   petState().retry=now;
   WORD msg=PET_CS_CONJURE_PET;
   SPetReq_CS args;args.nPetOrderID=0;args.dwParam=0;
   BYTE data[sizeof msg+sizeof args];memcpy(data,&msg,sizeof msg);memcpy(data+sizeof msg,&args,sizeof args);
   currentBot->host->GetEventServer()->FireAction(data,sizeof data,MAKE_MSGID(MAINACTION_CIRCULTYPE_CSC,MAINACTION_MSGID_PET),a->GetEventSrcTypeID(),(DWORD)a);
  }
  return;
 }
 if(!info||pet->IsDying())return;
 int heal=pet->GetCrtPropNum(enPROP_HP_Max)-pet->GetCrtPropNum(enPROP_HP);
 if(heal>0)pet->AddCrtPropNum(enPROP_HP,heal,enCrtProp_Update_NoSync);
 auto &cfg=currentBot->host->GetPetSystem()->GetPetPubInfo();
 if(info->GetPetCpsPropNum(EN_PET_CPS_CUR_LIFE)<cfg.lMaxLife)info->SetPetCpsPropNum(EN_PET_CPS_CUR_LIFE,WORD(cfg.lMaxLife));
 if(info->GetPetCpsPropNum(EN_PET_CPS_CUR_LOYALTY)<cfg.lMaxLoyalty)info->SetPetCpsPropNum(EN_PET_CPS_CUR_LOYALTY,WORD(cfg.lMaxLoyalty));
 if(!a->GetCrtPropNum(enPROP_Actor_AutoCollect))a->SetCrtPropNum(enPROP_Actor_AutoCollect,1,enCrtProp_Update_NoSync);
 if(a->GetCrtPropNum(enPROP_Actor_AutoCollectParam)<60)a->AddCrtPropNum(enPROP_Actor_AutoCollectParam,600,enCrtProp_Update_NoSync);
 auto bag=static_cast<IContainerHolder*>(a->GetPart(enThingPart_Actor_Packet));
 if(!bag)return;
 int budget=-4;
 for(int k=0;k<=enC_KitBag4;k++){
  if(k==enC_Temp||k==enC_Bags)continue;
  auto c=bag->GetContainer((EHOLDER_C)k);if(!c)continue;
  for(int j=0;j<c->GetSize();j++)if(!c->GetGoods(j))budget++;
 }
 if(budget<=0)return;
 auto w=currentBot->host->GetGameWorld(worldState().mapId);
 auto map=currentBot->host->GetMapContainer(worldState().mapId);
 auto center=a->GetLoc();
 timing::Scope pickupTimer(timing::Loot);
 RECT area={center.x-8,center.y-8,center.x+9,center.y+9};
 static SNAP_ITEM snap[1024];int count=_countof(snap);
 if(!map||!w||!map->SnapshotRectItem(area,count,snap)||count>_countof(snap))return;
 // Open can destroy a box. Retain only IDs across calls.
 static UID ids[1024];int len=0;
 for(int i=0;i<count;i++){
  if(!snap[i].pItem)continue;
  auto t=reinterpret_cast<IThing*>(snap[i].pItem->GetItemData());
  if(t&&t->GetThingClass()==enThing_Class_Box)ids[len++]=t->GetUID();
 }
 struct Request {CS_PetPickupSwitch head;stCollectionInfo items[8];} req{};
 static_assert(offsetof(Request,items)==sizeof(CS_PetPickupSwitch),"pickup offset");
 req.head.byPetType=2;req.head.bIsOpen=TRUE;
 auto pos=a->GetLoc(),pl=pet->GetLoc();
 int boxes=0,opened=0;
 for(int i=0;i<len&&req.head.byGoodsNum<8&&opened+req.head.byGoodsNum<budget;i++){
  auto t=w->GetThing(ids[i]);
  if(!t||t->GetThingClass()!=enThing_Class_Box)continue;
  boxes++;auto loc=t->GetLoc();
  if(abs(loc.x-pos.x)>8||abs(loc.y-pos.y)>8||!static_cast<IBox*>(t)->CheckPurview(a,FALSE))continue;
  if(abs(pl.x-loc.x)<=5&&abs(pl.y-loc.y)<=5){
   if(static_cast<IBox*>(t)->Open(a,FALSE)==enBoxOpen_OK)opened++;
   if(opened>=8)break;
   continue;
  }
  req.items[req.head.byGoodsNum++]=stCollectionInfo(ids[i],loc);
 }
 if((report&&!botlog::quiet)||opened)record("buddy scan=%d boxes=%d near=%d opened=%d gold=%d pet=%d,%d actor=%d,%d",len,boxes,req.head.byGoodsNum,opened,balance(a),pl.x,pl.y,pos.x,pos.y);
 if(req.head.byGoodsNum)currentBot->host->GetEventServer()->FireAction((BYTE*)&req,sizeof(req.head)+sizeof(stCollectionInfo)*req.head.byGoodsNum,
 MAKE_MSGID(MAINACTION_CIRCULTYPE_CSC,MAINACTION_MSGID_PET_PICKUP_SWITCH),a->GetEventSrcTypeID(),(DWORD)a);
}
}
