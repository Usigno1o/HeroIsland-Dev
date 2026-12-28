namespace autoGear {
void snapshot(IActor* a,const char* stage){
 auto part=static_cast<IContainerHolder*>(a->GetPart(enThingPart_Actor_Equip));
 auto eq=part?part->GetContainer():nullptr;
 if(!eq)return;
 char ids[1024]={};size_t n=0;
 for(int i=0;i<eq->GetSize()&&n+32<sizeof ids;i++){
  auto cell=eq->GetGoods(i);if(cell)n+=sprintf(ids+n,"%d=%lu,",i,cell->GetGoodsID());
 }
 record("gear %s slots=%s",stage,ids);
}

struct GearState {
 int mode=0;
 DWORD last=0;
 bool first=true,pending=false;
};
inline GearState& gearState(){return part<GearState>();}

constexpr DWORD interval=600000;

struct Value {int score=0,attack=0,crit=0;};
bool add(Value& v,int id,int pref){
 if(!id)return true;
 if(id<0||id>=int(_countof(gearEffects)))return false;
 auto e=gearEffects[id];
 if(e.key==pref){v.attack+=e.value;v.score+=e.value*24;}
 else if(e.key==pref+18){v.crit+=e.value;v.score+=e.value*4;}
 else if(e.key==1||e.key==2)v.score+=e.value;
 else if(e.key==15)v.score+=e.value*12;
 else if((e.key>=16&&e.key<=18)||e.key==33)v.score+=e.value*4;
 else return false;
 return true;
}
bool improves(Value next,Value prev){
 return next.score>prev.score&&next.attack>=prev.attack&&next.crit>=prev.crit;
}
IEquipment* plain(IContainerGoods* cell){
 if(!cell)return nullptr;
 auto g=cell->GetGodds();
 if(!g||g->GetGoodsClass()!=enGoods_Equipment)return nullptr;
 auto item=static_cast<IEquipment*>(g);
 if(cell->IsLocked()||cell->GetNumber()!=1||g->GetPropNum(enGoodsProp_SurviveTime)>0)return nullptr;
 if(g->GetPropNum(enGoodsProp_WareCur)<=0&&g->GetPropNum(enGoodsProp_WareMax)>0)
  g->AddPropNum(enGoodsProp_WareCur,g->GetPropNum(enGoodsProp_WareMax));
 if(g->GetPropNum(enGoodsProp_WareCur)<=0||item->GetCrtProp(0)||item->GetCrtProp(1))return nullptr;
 if(item->GetUpgradeCount()>0||item->GetSmeltCount()>0)return nullptr;
 for(int k=enIndexE_Update1;k<enIndexE_Max;k++){
  int id=item->GetEffectID(k);if(id>0&&id!=65535){if(gearState().first)record("gear protected index=%d effect=%d",k,id);return nullptr;}
 }
 return item;
}
bool evaluate(IEquipment* item,Value& v){
 for(int i=enIndexE_Base1;i<=enIndexE_Make3;i++)
  if(!add(v,item->GetEffectID(i),gearState().mode))return false;
 return v.score>0;
}
void init(int pref){
 gearState().mode=pref;gearState().last=GetTickCount()-interval;gearState().first=true;gearState().pending=false;
}
void inspect(IActor* a,bool inTown){
 timing::Scope perfScope(timing::Gear);
 DWORD now=GetTickCount();
 if(gearState().mode<7||gearState().mode>9||(!inTown&&now-gearState().last<interval)||a->IsDying()||a->GetActorDBID()!=currentBot->botId||
    a->GetMapID()!=worldState().mapId)return;
 if(inTown)record("gear town review map=%d pending=%d",worldState().mapId,gearState().pending);
 gearState().pending=false;
 if(!inTown)gearState().last=now;
 auto bag=static_cast<IContainerHolder*>(a->GetPart(enThingPart_Actor_Packet));
 auto gear=static_cast<IContainerHolder*>(a->GetPart(enThingPart_Actor_Equip));
 auto eq=gear?gear->GetContainer():nullptr;
 auto db=currentBot->host->GetConfigDataCenter();auto dispatch=currentBot->host->GetMessageDispatch();
 if(!eq||!bag||!db||!dispatch)return;
 int level=a->GetCrtPropNum(enPROP_Actor_Exploit_Level);
 int gain=0,slot=-1,index=-1,seen=0;
 IContainer* src=nullptr;
 for(int k=0;k<=enC_KitBag4;k++){
  if(k==enC_Temp||k==enC_Bags)continue;
  auto c=bag->GetContainer((EHOLDER_C)k);
  if(!c||!c->IsValide()||c->GetFlag()!=eq->GetFlag())continue;
  for(int i=0;i<c->GetSize();i++){
   auto cell=c->GetGoods(i);
   if(!cell||!cell->GetGodds()||cell->GetGodds()->GetGoodsClass()!=enGoods_Equipment)continue;
   seen++;
   auto next=plain(cell);
   if(gearState().first)record("gear candidate id=%d plain=%d",cell->GetGoodsID(),next!=nullptr);
   if(!next)continue;
   auto &cfg=db->GetEquipmentBaseProp(cell->GetGoodsID(),0);
   if(cfg.lGoodsID!=cell->GetGoodsID()||cfg.lNeedDegree>level||
     (cfg.lNeedSex&&cfg.lNeedSex!=a->GetCrtPropNum(enPROP_Sex)))continue;
   Value nv;if(!evaluate(next,nv))continue;
   long positions[]={cfg.lEquipPos1,cfg.lEquipPos2,cfg.lEquipPos3,cfg.lEquipPos4};
   for(int pos:positions){
    if(pos<0||pos>=eq->GetSize())continue;
    auto old=eq->GetGoods(pos);
    auto prev=plain(old);
    if(!prev||prev->GetKind()!=next->GetKind()||(prev->HaveActive()&&prev->GetSuitID()!=next->GetSuitID()))continue;
    Value ov;if(!evaluate(prev,ov)||!improves(nv,ov)||nv.score-ov.score<=gain)continue;
    if(!c->CanRemoveGoods(currentBot->botId,cell,eq->GetID())||!eq->CanRemoveGoods(currentBot->botId,old,c->GetID()))continue;
    gain=nv.score-ov.score;slot=pos;index=i;src=c;
   }
  }
 }
 {
  auto book=eq->GetGoods(6);
  record("gear scan level=%d candidates=%d weapon=%d gain=%d",level,seen,book?book->GetGoodsID():0,gain);
  gearState().first=false;
 }
 if(!src)return;
 if(!inTown){gearState().pending=true;return;}
 auto old=eq->GetGoods(slot),next=src->GetGoods(index);
 auto before=old->GetUID(),after=next->GetUID();
 auto from=old->GetGoodsID(),to=next->GetGoodsID();
 auto stat=gearState().mode==9?enPROP_Magic_A:(gearState().mode==8?enPROP_Powder_A:enPROP_Close_A);
 int atk=a->GetCrtPropNum(stat);
 SContainerAddGoodsContext q;
 q.uidGoods=after;q.dwSrcContainerID=src->GetID();q.dwTargetContainerID=eq->GetID();
 q.nSrcLocation=short(index);q.nTargetLocation=short(slot);
 WORD op=MAINCONTAINER_CSC_ADD;
 char data[sizeof op+sizeof q];memcpy(data,&op,sizeof op);memcpy(data+sizeof op,&q,sizeof q);
 dispatch->DispatchThingCmd(ROOTTHING_CS_MAIN_CONTAINER,a,data,sizeof data);
 auto worn=eq->GetGoods(slot),back=src->GetGoods(index);
 bool swapped=worn&&back&&worn->GetUID()==after&&back->GetUID()==before;
 record("gear swap slot=%d old=%d new=%d gain=%d attack=%d->%d returned=%d",slot,from,to,gain,atk,a->GetCrtPropNum(stat),swapped);
 if(!swapped){
  // A normal refusal leaves both items in place. Stop only on an unexpected layout.
  if(!worn||!back||worn->GetUID()!=before||back->GetUID()!=after)gearState().mode=0;
 }
 else snapshot(a,"changed");
}
}
