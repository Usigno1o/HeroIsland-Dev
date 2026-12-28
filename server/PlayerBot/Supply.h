namespace supply {
struct Bottle {int id,pos;DWORD duration,used,attempt;};

struct Supplies {
 Bottle red{102,1,20000},blue{202,2,10000};
 DWORD probeAt=0;
};
inline Supplies& supplies(){return part<Supplies>();}

bool below(int value,int cap,int percent){
 return value>=0&&cap>0&&100LL*value<1LL*cap*percent;
}
bool saving(int mp,int cap,bool prev){return below(mp,cap,prev?50:30);}
bool drink(ICreature *c,Bottle &b,DWORD now){
 if(!combat::due(now,b.used,b.duration)||!combat::due(now,b.attempt,2000))return false;
 b.attempt=now;
 auto bag=static_cast<IContainerHolder*>(c->GetPart(enThingPart_Actor_Packet));
 auto cold=static_cast<IColdPart*>(c->GetPart(enThingPart_Actor_Cold));
 if(!bag||!cold||!cold->CanOperate(2,b.id))return false;
 EHOLDER_C section=enC_Default;
 auto pack=bag->GetContainer();
 decltype(pack->GetGoods(0)) item=nullptr;
 for(int k=0;k<=enC_KitBag4&&!item;k++){
  if(k==enC_Temp||k==enC_Bags)continue;
  section=(EHOLDER_C)k;pack=bag->GetContainer(section);
  if(!pack)continue;
  for(int i=0;i<pack->GetSize();i++){
   auto cell=pack->GetGoods(i);
   if(cell&&cell->GetGoodsID()==b.id&&cell->GetNumber()>0){item=cell;break;}
  }
 }
 if(!item)return false;
 DWORD count=bag->GetNumByGoodsID(b.id);
 // SkillGoods.lua, ordinary hunting maps only.
 auto status=static_cast<IStatusControl*>(c->GetPart(enThingPart_Crt_Status));
 int effect=b.id==102?621002:31002;
 UID self=c->GetUID(),goods=item->GetUID();
 if(!status||(!gates::field(c->GetMapID())&&!(fieldTrial::active()&&fieldTrial::self().mode&&c==fieldTrial::self().me&&c->GetMapID()==fieldTrial::mine))||transit::transitState().riding||c->GetCrtPropNum(enPROP_Actor_Exploit_Level)<11||
    c->GetCrtPropNum(enPROP_Actor_IsPropForbidden)>0||status->FindStatus(994,FALSE)||
    status->FindStatus(effect,FALSE)||!status->CanAddStatus(effect,self)||
    !pack->CanRemoveGoods(currentBot->botId,item,1))return false;
 if(!status->AddStatus(effect,self))return false;
 bag->RemoveGoods(goods,1,TRUE,TRUE,section);
 DWORD left=bag->GetNumByGoodsID(b.id);
 if(left>=count){status->RemoveStatus(effect,self);return false;}
 cold->Operate(2,b.id);
 if(left<count||supplies().probeAt)record("tick=%lu potion=%d count=%lu->%lu locked=%d",now,b.id,count,left,!cold->CanOperate(2,b.id));

 b.used=now;
 return true;
}
void update(ICreature *c,DWORD now){
 timing::Scope perfScope(timing::Supply);
 int hp=c->GetCrtPropNum(enPROP_HP),mp=c->GetCrtPropNum(enPROP_MP);
 int life=c->GetCrtPropNum(enPROP_HP_Max),energy=c->GetCrtPropNum(enPROP_MP_Max);
 bool low=saving(mp,energy,combat::battle().conserve);
 if(low!=combat::battle().conserve||supplies().probeAt){
  record("tick=%lu hp=%d/%d mp=%d/%d conserve=%d",now,hp,life,mp,energy,low);
  if(supplies().probeAt&&now-supplies().probeAt>=11000)supplies().probeAt=0;
 }
 combat::battle().conserve=low;
 bool idle=combat::due(now,combat::battle().lastEnemy,4000);
 if(below(hp,life,idle?75:50)&&drink(c,supplies().red,now))return;
 if(below(mp,energy,idle?55:30))drink(c,supplies().blue,now);
}
}
