// Ordinary fields: choose a reachable camp, visit the actual beginner merchant, then return.
namespace outing {
enum Stage {Hunt,ToShop,ToCamp};

struct OutingState {
 Stage stage=Hunt;
 DWORD since,moveAt,checkAt,tripAt,zoneAt,quiet;
 POINTS camp,shop;
 UID vendor;
 POINTS path[768];
 int remaining=0;
 bool pharmacy=false;
 IMonster* monsters[8192];
};
inline OutingState& outingState(){return part<OutingState>();}

const char* marker(){
 if(worldState().empire)return worldState().mapId==23?currentBot->file_23_camp:worldState().mapId==99?currentBot->file_99_camp:currentBot->file_empire_camp;
 return worldState().mapId==10?currentBot->file_10_camp:worldState().mapId==98?currentBot->file_98_camp:currentBot->file_camp;}
bool active(){return outingState().stage!=Hunt;}

constexpr int reserve=3;
constexpr int refill=32;
bool low(int red,int blue){return red<=reserve||blue<=reserve;}
bool safe(bool combatFlag,int danger){return !combatFlag&&danger>9;}
int rank(int level,int mob,int count,int travelCost){
 if(count<3||mob<=0||mob>level+2)return -10000;
 return min(20,count)*3-abs(level-mob)*18-travelCost/5;
}
void remember(){
 FILE* f=fopen(currentBot->file_camp_tmp,"w");if(!f)return;
 fprintf(f,"%d %d %d %d %d",currentBot->botId,movement().home.x,movement().home.y,outingState().camp.x,outingState().camp.y);
 fclose(f);MoveFileExA(currentBot->file_camp_tmp,marker(),MOVEFILE_REPLACE_EXISTING);
}
void reset(Stage value,DWORD now){
 outingState().remaining=0;outingState().stage=value;outingState().since=now;outingState().quiet=0;outingState().moveAt=now-1200;combat::battle().focus=0;
}
void init(IActor* a){
 DWORD now=GetTickCount();reset(Hunt,now);outingState().checkAt=now-5000;outingState().tripAt=now-120000;outingState().zoneAt=now-570000;
 outingState().camp=movement().home;outingState().vendor=0;
 FILE* f=fopen(marker(),"r");
 if(f){
  int id,x,y,u,v;auto map=currentBot->host->GetMapContainer(worldState().mapId);
  if(fscanf(f,"%d%d%d%d%d",&id,&x,&y,&u,&v)==5&&id==currentBot->botId&&map&&
    x>=0&&y>=0&&u>=0&&v>=0&&x<1024&&y<1024&&u<1024&&v<1024&&
    map->IsTileInMap(x,y)&&map->IsTileInMap(u,v)){
   movement().home={short(x),short(y)};outingState().camp={short(u),short(v)};
   if(distance(a->GetLoc(),outingState().camp)>3)reset(ToCamp,now);
  }
  fclose(f);
 }
 record("outing init stage=%d silver=%d",int(outingState().stage),a->GetCrtPropNum(enPROP_Actor_ShoppingMoney));
}
void died(){reset(Hunt,GetTickCount());outingState().tripAt=outingState().since;outingState().camp=movement().home;remember();returnState().recovery.goal=movement().home;returnState().recovery.walking=true;}

int load(IGameWorld* w){
 timing::Scope perfScope(timing::MonsterList);
 telemetry::scans++;int n=_countof(outingState().monsters);
 return w->GetMonsterList(outingState().monsters,n)&&n>=0&&n<int(_countof(outingState().monsters))?n:-1;
}
ICreature* creature(int i){
 auto c=reinterpret_cast<ICreature*>(outingState().monsters[i]);
 return c&&c->GetThingClass()==enThing_Class_NPC&&c->GetMapID()==worldState().mapId&&!c->IsDying()?c:nullptr;
}
bool wild(ICreature* c){
 return c&&combat::allowed(c->GetCrtPropNum(enPROP_NPC_Type),c->GetCrtPropNum(enPROP_CampID),c->GetCrtPropNum(enPROP_HP),0,c->GetCrtPropNum(enPROP_NPC_MonsterID));
}
bool reachable(POINTS from,POINTS to){
 return townRoute::plan(currentBot->host->GetMapContainer(worldState().mapId),from,to,2,outingState().path,_countof(outingState().path))>0;
}
bool walk(IActor* a,POINTS goal,DWORD now){
 timing::Scope perfScope(timing::Move);
 auto m=currentBot->host->GetMapContainer(worldState().mapId);auto from=a->GetLoc();
 if(!outingState().remaining||!same(outingState().path[outingState().remaining-1],from)){
  outingState().remaining=townRoute::plan(m,from,goal,2,outingState().path,_countof(outingState().path));
  record("outing route length=%d from=%d,%d to=%d,%d",outingState().remaining,from.x,from.y,goal.x,goal.y);
 }
 if(outingState().remaining<2)return false;
 Route route{};route.count=min(outingState().remaining,5);
 for(int i=0;i<route.count;i++){
  route.points[i]=outingState().path[outingState().remaining-1-i];
  if(i&&m->IsBlock(route.points[i])){outingState().remaining=0;return false;}
 }
 outingState().remaining-=route.count-1;
 movement().end=route.points[route.count-1];movement().last=from;movement().progress=now;movement().waiting=true;
 a->OnMessage(MAKE_MSGID(MAINACTION_CIRCULTYPE_CSC_S,MAINACTION_MSGID_MOVE),
              (LPCSTR)&route,sizeof(int)+route.count*sizeof(POINTS));
 return true;
}
bool locate(IGameWorld* w,POINTS from,bool need){
 timing::Scope perfScope(timing::Shop);
 int n=load(w);outingState().vendor=0;outingState().pharmacy=false;int best=1024;
 for(int i=0;i<n;i++){
  auto c=creature(i);if(!c)continue;
  int id=c->GetCrtPropNum(enPROP_NPC_MonsterID);
  auto p=c->GetLoc();int d=distance(from,p);
  if(d>=best||!towns::offers(worldState().mapId,id,need)||(!reachable(from,p)&&d>4))continue;
  best=d;outingState().shop=p;outingState().vendor=c->GetUID();outingState().pharmacy=towns::offers(worldState().mapId,id,true);
 }
 return outingState().vendor!=0;
}
bool clear(IActor* a,IGameWorld* w){
 timing::Scope perfScope(timing::Shop);
 auto npc=w->GetThing(outingState().vendor);
 if(!npc||npc->GetThingClass()!=enThing_Class_NPC||distance(a->GetLoc(),npc->GetLoc())>4||
    static_cast<ICreature*>(npc)->IsDying())return false;
 int n=load(w);if(n<0)return false;
 int danger=100;
 for(int i=0;i<n;i++){
  auto c=creature(i);if(c&&(wild(c)||(c->GetCrtPropNum(enPROP_NPC_Type)==enNPCType_Camp&&c->GetCrtPropNum(enPROP_CampID)==2)))danger=min(danger,distance(c->GetLoc(),a->GetLoc()));
 }
 return safe(a->GetCrtPropNum(enPROP_Actor_IsFighting)!=0,danger);
}
// Raise the smaller stack first, then split the remaining budget.
int firstBatch(int have,int other,int price,int otherPrice,int money){
 if(price<=0||have>=refill||money<price)return 0;
 int total=min(refill-have,money/price);
 if(otherPrice<=0||other>=refill)return total;
 int gap=max(0,other-have);
 if(total<=gap)return total;
 int pairs=(money-gap*price)/(price+otherPrice);
 int extra=(money-gap*price)%(price+otherPrice)>=price;
 return min(total,gap+pairs+extra);
}
void buy(IActor* a,IContainerHolder* bag,int id,int limit=refill){
 timing::Scope perfScope(timing::Shop);
 int have=bag->GetNumByGoodsID(id);
 int paid=a->GetCrtPropNum(enPROP_Actor_ShoppingMoney);
 auto& p=currentBot->host->GetConfigDataCenter()->GetGoodsBaseProp(id);
 if(have>=refill||p.lGoodsID!=id||p.lBuyScroll<=0)return;
 long count=min(limit,min(refill-have,paid/p.lBuyScroll));
 if(count<=0){record("outing insufficient silver=%d",paid);return;}
 // MonsterShopSvr::Command: UID, CMD_BUY, tab, item, quantity.
 BYTE msg[sizeof(UID)+1+3*sizeof(long)]={};
 memcpy(msg,&outingState().vendor,sizeof outingState().vendor);msg[sizeof outingState().vendor]=3;
 long args[]={1,id,count};memcpy(msg+sizeof outingState().vendor+1,args,sizeof args);
 currentBot->host->GetEventServer()->FireAction(msg,sizeof msg,MAKE_MSGID(MAINACTION_CIRCULTYPE_CSC,MAINACTION_MSGID_NPCTRADE),a->GetEventSrcTypeID(),(DWORD)a);
 record("outing buy id=%d stock=%d->%lu silver=%d->%d",id,have,bag->GetNumByGoodsID(id),paid,a->GetCrtPropNum(enPROP_Actor_ShoppingMoney));
}
void selectZone(IActor* a,IGameWorld* w,DWORD now,bool arrival=false){
 timing::Scope perfScope(timing::Zone);
 outingState().zoneAt=now;
 struct Bin {int count,levels;POINTS sample;};
 static Bin bins[64*64];memset(bins,0,sizeof bins);
 int level=a->GetCrtPropNum(enPROP_Actor_Exploit_Level);
 int target=risk::riskState().history.grade(level,now);
 auto from=a->GetLoc();int n=load(w);
 for(int i=0;i<n;i++){
  auto c=creature(i);if(!wild(c))continue;
  auto p=c->GetLoc();int lv=c->GetCrtPropNum(enPROP_Base_Level);
  if(p.x<0||p.y<0||p.x>=1024||p.y>=1024||lv<1||lv>risk::riskState().history.ceiling(level,now)||risk::riskState().history.avoid(worldState().mapId,p,now)||distance(p,from)>(arrival?320:180))continue;
  auto &b=bins[(p.y/16)*64+p.x/16];b.count++;b.levels+=lv;b.sample=p;
 }
 for(int tries=0;tries<12;tries++){
  int best=-10000;Bin* pick=nullptr;
  for(auto &b:bins)if(b.count>=3){
   int score=rank(target,b.levels/b.count,b.count,distance(from,b.sample));
   // Stable per-slot tie break to spread similar-level hunters.
   score+=int((unsigned(&b-bins)*2654435761u ^ unsigned(currentBot->botId)*2246822519u)%25);
   if(score>best){best=score;pick=&b;}
  }
  if(!pick){record("outing zone keep no reachable cluster");return;}
  auto dest=pick->sample;
  if(!arrival&&distance(dest,movement().home)<=combat::targets().radius/2){record("outing zone keep mob=%d count=%d",pick->levels/pick->count,pick->count);return;}
  if(reachable(from,dest)){
   record("farm selected map=%d level=%d mob=%d count=%d home=%d,%d",worldState().mapId,level,pick->levels/pick->count,pick->count,dest.x,dest.y);
   record("outing zone level=%d mob=%d count=%d goal=%d,%d",level,pick->levels/pick->count,pick->count,dest.x,dest.y);
   movement().home=outingState().camp=dest;remember();reset(ToCamp,now);return;
  }
  pick->count=0;
 }
}
bool tick(IActor* a,IGameWorld* w,DWORD now){
 timing::Scope perfScope(timing::Outing);
 if(combat::battle().watched||!combat::due(now,combat::battle().action,combat::battle().hold)||!combat::due(now,combat::battle().action,700))return active();
 auto bag=static_cast<IContainerHolder*>(a->GetPart(enThingPart_Actor_Packet));
 if(!bag)return active();
 if(outingState().stage==Hunt){
  if(now-outingState().checkAt<5000)return false;
  outingState().checkAt=now;
  autoGear::inspect(a,false);
  int red=bag->GetNumByGoodsID(102),blue=bag->GetNumByGoodsID(202);
  if(LONG(now-outingState().tripAt)>=120000&&(autoGear::gearState().pending||(buddy::petState().enabled&&low(red,blue)))){
   outingState().tripAt=now;
   if(!locate(w,a->GetLoc(),buddy::petState().enabled&&low(red,blue))){record("outing no merchant");return false;}
   outingState().camp=a->GetLoc();remember();reset(ToShop,now);
   record("farm supply map=%d camp=%d,%d red=%d blue=%d",worldState().mapId,outingState().camp.x,outingState().camp.y,red,blue);
   record("outing leave camp=%d,%d shop=%d,%d red=%d blue=%d gear=%d",outingState().camp.x,outingState().camp.y,outingState().shop.x,outingState().shop.y,red,blue,autoGear::gearState().pending);
  }else if(now-outingState().zoneAt>=600000)selectZone(a,w,now);
  if(!active())return false;
 }
 auto from=a->GetLoc();
 if(outingState().stage==ToShop&&now-outingState().since>=150000){
  record("outing timeout skip");reset(ToCamp,now);
 }
 if(outingState().stage==ToCamp&&distance(from,outingState().camp)<=3){
  record("outing arrived at=%d,%d resume",from.x,from.y);
  reset(Hunt,now);DeleteFileA(marker());outingState().checkAt=now;return false;
 }
 if(outingState().stage==ToCamp&&now-outingState().since>=180000){
  record("outing unreachable reselect");outingState().zoneAt=now-600000;reset(Hunt,now);movement().home=from;outingState().camp=movement().home;DeleteFileA(marker());return false;
 }
 if(outingState().stage==ToShop&&distance(from,outingState().shop)<=4){
  if(!clear(a,w)){outingState().quiet=0;return true;}
  if(!outingState().quiet)outingState().quiet=now;
  if(now-outingState().quiet<3000)return true;
  record("outing safe at=%d,%d",from.x,from.y);
  if(buddy::petState().enabled&&outingState().pharmacy){
   int first=bag->GetNumByGoodsID(202)<=bag->GetNumByGoodsID(102)?202:102;
   int second=304-first;
   auto cfg=currentBot->host->GetConfigDataCenter();
   int qty=firstBatch(bag->GetNumByGoodsID(first),bag->GetNumByGoodsID(second),
    cfg->GetGoodsBaseProp(first).lBuyScroll,cfg->GetGoodsBaseProp(second).lBuyScroll,
    a->GetCrtPropNum(enPROP_Actor_ShoppingMoney));
   buy(a,bag,first,qty);buy(a,bag,second);
  }
  if(clear(a,w))autoGear::inspect(a,true);
  outingState().tripAt=now;
  if(low(bag->GetNumByGoodsID(102),bag->GetNumByGoodsID(202))){
   outingState().tripAt=now+480000; // retry throttled below
   record("farm incomplete refill map=%d",worldState().mapId);
  }
  if(!schedule::atShop(now))reset(ToCamp,now);return true;
 }
 if(now-outingState().moveAt>=1000){
  outingState().moveAt=now;
  walk(a,outingState().stage==ToShop?outingState().shop:outingState().camp,now);
 }
 return true;
}
}
