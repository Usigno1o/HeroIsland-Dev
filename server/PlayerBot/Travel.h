namespace travel {

struct TravelState {
 int goal=0,retries=0;
 DWORD began,lastMove,delay;
 bool stalled,relocating;
 DWORD reviewed=0;
 int lastLevel=0;
};
inline TravelState& travelState(){return part<TravelState>();}

int fieldScore(int id,int level){
 auto world=currentBot->host->GetGameWorld(id);
 if(!world||world->IsDestroy())return -10000;
 DWORD now=GetTickCount();int target=risk::riskState().history.grade(level,now);
 int bins[100]={},n=outing::load(world),mobs=0,lowest=100,highest=0;bool shop=false;
 for(int i=0;i<n;i++){
  auto c=reinterpret_cast<ICreature*>(outing::outingState().monsters[i]);
  if(!c||c->GetThingClass()!=enThing_Class_NPC||c->GetMapID()!=id||c->IsDying())continue;
  if(towns::offers(id,c->GetCrtPropNum(enPROP_NPC_MonsterID),true))shop=true;
  if(!outing::wild(c)||risk::riskState().history.avoid(id,c->GetLoc(),now))continue;
  int lv=c->GetCrtPropNum(enPROP_Base_Level);
  if(lv<=0||lv>=100)continue;
  lowest=min(lowest,lv);highest=max(highest,lv);
  if(lv<=risk::riskState().history.ceiling(level,now)){mobs++;bins[lv]++;}
 }
 int best=-10000;
 if(shop)for(int lv=1;lv<100;lv++)if(bins[lv]>=3)
  best=max(best,100-12*abs(lv-target)+min(10,bins[lv])+(id==worldState().mapId?4:0));
 record("farm inspect map=%d level=%d mobs=%d merchant=%d range=%d-%d score=%d",id,level,mobs,shop,lowest,highest,best);
 return best;
}
int destination(int level){
 timing::Scope perfScope(timing::Destination);
 int best=-10000,choice=worldState().mapId;
 const bool red=worldState().empire;
 const int fields[]={worldState().homeMap(),red?23:10,red?99:98};
 for(int id:fields){
  if((id==fields[1]&&level<11)||(id==fields[2]&&level<16))continue;
  int score=fieldScore(id,level);
  if(score>best||(score==best&&score>-10000&&id==gates::training(level,red))){best=score;choice=id;}
 }
 return choice;
}
void consider(IActor* a,DWORD now){
 if(travelState().goal||returnState().recovery.walking||outing::active()||!gates::field(worldState().mapId))return;
 int level=a->GetCrtPropNum(enPROP_Actor_Exploit_Level);
 bool manual=timing::measure(timing::Files,[&]{return controls::attributes(currentBot->file_travel);})!=INVALID_FILE_ATTRIBUTES;
 if(manual&&worldState().mapId==worldState().homeMap())return;
 if(!manual&&level==travelState().lastLevel&&now-travelState().reviewed<600000)return;
 if(combat::battle().watched||!combat::due(now,combat::battle().action,combat::battle().hold)||!combat::due(now,combat::battle().action,700))return;
 travelState().reviewed=now;travelState().lastLevel=level;
 int target=manual?worldState().homeMap():destination(level);
 if(target==worldState().mapId||!transit::plan(target))return;
 travelState().goal=target;travelState().relocating=true;travelState().began=now;travelState().delay=0;travelState().retries=0;travelState().stalled=false;
 outing::outingState().remaining=0;combat::battle().focus=0;
 record("farm depart level=%d map=%d target=%d",level,worldState().mapId,travelState().goal);
}
void init(IActor* a){
 timing::Scope perfScope(timing::Travel);
 using namespace transit;
 travelState().began=GetTickCount();travelState().delay=0;travelState().retries=0;travelState().stalled=false;outing::outingState().remaining=0;
 if(lua(worldState().mapId,0,5)==1)cancel();
 if(transitState().count&&transitState().route[0].edge.to==worldState().mapId){
  record("travel arrived map=%d at=%d,%d goal=%d",worldState().mapId,a->GetLoc().x,a->GetLoc().y,travelState().goal);
  if(--transitState().count){transitState().route[0]=transitState().route[1];return;}
 }else transitState().count=0;
 bool primary=timing::measure(timing::Files,[&]{return GetFileAttributesA(worldState().empire?currentBot->file_empire_camp:currentBot->file_camp);})==INVALID_FILE_ATTRIBUTES;
 if(gates::field(worldState().mapId)&&((travelState().relocating&&worldState().mapId==travelState().goal)||(!travelState().goal&&primary&&worldState().mapId!=worldState().homeMap()))){
  bool newlyArrived=travelState().relocating;
  travelState().relocating=false;travelState().goal=0;
  travelState().reviewed=travelState().began;travelState().lastLevel=a->GetCrtPropNum(enPROP_Actor_Exploit_Level);
  record("farm ready map=%d level=%d",worldState().mapId,travelState().lastLevel);
  if(!newlyArrived)travelState().lastLevel=0;
  if(!outing::active())outing::selectZone(a,currentBot->host->GetGameWorld(worldState().mapId),travelState().began,true);
  return;
 }
 travelState().relocating=false;
 if(worldState().mapId!=worldState().homeMap()){

  bool resume=!travelState().goal||worldState().mapId!=travelState().goal;
  travelState().goal=worldState().homeMap();travelState().delay=8000;
  travelState().stalled=!plan(travelState().goal,resume);
  if(travelState().stalled)record("travel no return route map=%d",worldState().mapId);
 }else{
  if(travelState().goal==worldState().homeMap())record("travel returned camp=%d,%d",outing::outingState().camp.x,outing::outingState().camp.y);
  travelState().goal=0;
 }
}
bool use(IActor* a,IGameWorld* w,const gates::Edge& e){
 auto dest=currentBot->host->GetGameWorld(e.to);
 auto m=currentBot->host->GetMapContainer(e.to);
 if(!dest||dest->IsDestroy()||!m||!m->IsValid()||!m->IsTileInMap(e.landing.x,e.landing.y)||m->IsBlock(e.landing)){
  record("travel destination unavailable map=%d",e.to);return false;
 }
 auto map=currentBot->host->GetMapContainer(e.from);
 RECT area={e.door.x-7,e.door.y-7,e.door.x+8,e.door.y+8};
 static SNAP_ITEM snap[1024];int n=_countof(snap);
 if(!map||!map->SnapshotRectItem(area,n,snap)||n<0||n>_countof(snap))return false;
 for(int i=0;i<n;i++){
  if(!snap[i].pItem)continue;
  auto t=reinterpret_cast<IThing*>(snap[i].pItem->GetItemData());
  if(!t||t->GetThingClass()!=enThing_Class_Chunnel)continue;
  auto g=static_cast<IChunnel*>(t);
  const auto& target=g->GetTargetInfor();
  record("travel found gate at=%d,%d target=%d,%d,%d camp=%d",t->GetLoc().x,t->GetLoc().y,target.dwTragetMapID,target.ptTragetPos.x,target.ptTragetPos.y,target.chCampID);
  if(!same(t->GetLoc(),e.door)||t->GetMapID()!=e.from)continue;
  int camp=a->GetCrtPropNum(enPROP_Actor_BattleCampID);
  bool first=target.chCampID==-1||target.chCampID==camp;
  if(!first&&target.chCampID_2!=-1&&target.chCampID_2!=camp)continue;
  if((first?target.dwTragetMapID:target.dwTragetMapID_2)!=e.to||
     !same(first?target.ptTragetPos:target.ptTragetPos_2,e.landing))continue;
  if(!g->CanUse(a)){record("travel denied map=%d",e.to);return false;}
  UID gate=t->GetUID();g->PassOne();
  record("travel gate=%lld from=%d to=%d at=%d,%d",gate,worldState().mapId,e.to,a->GetLoc().x,a->GetLoc().y);
  worldState().crossing=&e;
  return true;
 }
 record("travel no matching gate n=%d door=%d,%d",n,e.door.x,e.door.y);return false;
}
bool platform(IGameWorld* w,POINTS& p){
 int n=outing::load(w);
 for(int i=0;i<n;i++){
  auto c=outing::creature(i);
  if(c&&c->GetCrtPropNum(enPROP_NPC_MonsterID)==transit::station(worldState().mapId)){
   p=c->GetLoc();return true;
  }
 }
 return false;
}
bool arrive(gates::Edge& e){
 auto m=currentBot->host->GetMapContainer(e.to);
 if(!m||!m->IsValid())return false;
 for(int r=0;r<=3;r++)for(int x=-r;x<=r;x++)for(int y=-r;y<=r;y++){
  if(max(abs(x),abs(y))!=r)continue;
  POINTS tile={short(e.landing.x+x),short(e.landing.y+y)};
  if(!m->IsTileInMap(tile.x,tile.y)||m->IsBlock(tile))continue;
  record("transit landing map=%d at=%d,%d offset=%d",e.to,tile.x,tile.y,r);
  e.landing=tile;worldState().crossing=&e;return true;
 }
 return false;
}
bool ticket(IActor* a,transit::Leg& leg,DWORD now){
 using namespace transit;
 auto& e=leg.edge;
 int gold=buddy::balance(a),silver=a->GetCrtPropNum(enPROP_Actor_ShoppingMoney);
 int code=lua(worldState().mapId,e.to,int(leg.mode));
 record("transit ticket mode=%d from=%d to=%d code=%d gold=%d/%d crystal=%d/%d",
  int(leg.mode),worldState().mapId,e.to,code,gold,buddy::balance(a),silver,a->GetCrtPropNum(enPROP_Actor_ShoppingMoney));
 if(code<=0)return false;
 if(code!=e.landing.x*1000000+e.landing.y*1000+leg.seconds){if(leg.mode==Bus)cancel();return false;}
 if(leg.mode==Blink)return arrive(e);
 else{transitState().riding=true;transitState().boarded=now;outing::outingState().remaining=0;}
 return true;
}
bool tick(IActor* a,IGameWorld* w,DWORD now){
 timing::Scope perfScope(timing::Travel);
 using namespace transit;
 consider(a,now);
 if(!travelState().goal&&worldState().mapId==worldState().homeMap()&&timing::measure(timing::Files,[&]{return controls::attributes(currentBot->file_travel);})!=INVALID_FILE_ATTRIBUTES&&!outing::active()&&!returnState().recovery.walking&&
    MoveFileExA(currentBot->file_travel,currentBot->archive_travel_used,MOVEFILE_REPLACE_EXISTING)){
  FILE* f=fopen(currentBot->archive_travel_used,"r");
  int id=0;if(f){if(fscanf(f,"%d",&id)!=1)id=0;fclose(f);}
  if(!gates::allowed(id)||id==worldState().mapId||!plan(id)){record("travel invalid goal=%d",id);return false;}
  travelState().relocating=false;travelState().goal=id;travelState().began=now;travelState().delay=0;travelState().retries=0;travelState().stalled=false;outing::outingState().remaining=0;
  outing::outingState().camp=a->GetLoc();outing::remember();
  record("travel start goal=%d camp=%d,%d",travelState().goal,outing::outingState().camp.x,outing::outingState().camp.y);
 }
 if(!travelState().goal)return false;
 combat::battle().focus=0;
 if(travelState().stalled||now-travelState().began<travelState().delay||now-travelState().lastMove<1000)return true;
 travelState().lastMove=now;
 auto& leg=transitState().route[0];auto& e=leg.edge;
 auto m=currentBot->host->GetMapContainer(e.to);
 auto dest=currentBot->host->GetGameWorld(e.to);
 bool valid=transitState().count&&e.from==worldState().mapId&&dest&&!dest->IsDestroy()&&m&&m->IsValid()&&m->IsTileInMap(e.landing.x,e.landing.y);
 if(transitState().riding){
  int left=lua(worldState().mapId,e.to,3);
  if(valid&&left>=0&&now-transitState().boarded<DWORD(leg.seconds+15)*1000){
   if(!left){
    record("transit completed from=%d to=%d elapsed=%lu",worldState().mapId,e.to,now-transitState().boarded);
    if(arrive(e)){cancel();return true;}
    return true;
   }
   if(left%15==0)record("transit countdown=%d",left);
   auto exit=gates::next(worldState().mapId,e.to);
   if(exit&&distance(a->GetLoc(),exit->door)>3&&left>3)outing::walk(a,exit->door,now);
   return true;
  }
  record("transit interrupted left=%d",left);cancel();
 }else if(valid&&now-travelState().began<210000&&(leg.mode==Gate||platform(w,e.door))){
  if(distance(a->GetLoc(),e.door)<=3){
   if(leg.mode==Gate?use(a,w,e):ticket(a,leg,now))return true;
  }else if(outing::walk(a,e.door,now)){travelState().retries=0;return true;}
  else if(++travelState().retries<=8){outing::outingState().remaining=0;return true;}
 }
 record("travel failed map=%d goal=%d via=%d valid=%d mode=%d",worldState().mapId,travelState().goal,e.to,valid,int(leg.mode));
 outing::outingState().remaining=0;transitState().count=0;
 if(travelState().relocating&&gates::field(worldState().mapId)){
  travelState().relocating=false;travelState().goal=0;movement().home=a->GetLoc();outing::reset(outing::Hunt,now);
  outing::selectZone(a,w,now,true);
 }else if(worldState().mapId==worldState().homeMap()){travelState().goal=0;outing::reset(outing::ToCamp,now);}
 else if(travelState().goal!=worldState().homeMap()){travelState().goal=worldState().homeMap();travelState().began=now;travelState().stalled=!plan(worldState().homeMap(),true);}
 else if(leg.mode!=Gate&&gates::next(worldState().mapId,worldState().homeMap())){
  transitState().route[0]={*gates::next(worldState().mapId,worldState().homeMap()),Gate,0};transitState().count=1;travelState().began=now;travelState().retries=0;
 }else travelState().stalled=true;
 return true;
}
}
