// Bounded hunting around the spawn tile, independent of player sessions.

struct Targets {
 int radius=24;
 int stationary;
};
inline Targets& targets(){return part<Targets>();}

bool allowed(int type,int camp,int hp,int fromHome,int id=0){
 bool fieldMob=type==enNPCType_Camp&&((id>=801011&&id<=801027)||(id>=802011&&id<=802028)||id==803021);
 return (type==enNPCType_wild||fieldMob)&&camp==2&&hp>0&&fromHome<=targets().radius;
}
struct Skip {UID id;DWORD since;};

struct Avoidance {
 Skip blocked[16]{};
 unsigned nextSkip=0;
 DWORD changed=0;
 int lastLife=0;
};
inline Avoidance& avoidance(){return part<Avoidance>();}

bool avoid(UID id,DWORD now){
 for(auto &b:avoidance().blocked)if(b.id==id&&!due(now,b.since,12000))return true;
 return false;
}
void abandon(DWORD now){
 if(!battle().focus)return;
 record("hunt unreachable=%lld",battle().focus);
 avoidance().blocked[avoidance().nextSkip]={battle().focus,now};avoidance().nextSkip=(avoidance().nextSkip+1)%_countof(avoidance().blocked);
 battle().focus=0;
}
bool eligible(ICreature *m,DWORD now){
 return m&&m->GetThingClass()==enThing_Class_NPC&&m->GetMapID()==worldState().mapId&&
  allowed(m->GetCrtPropNum(enPROP_NPC_Type),m->GetCrtPropNum(enPROP_CampID),
    m->GetCrtPropNum(enPROP_HP),distance(m->GetLoc(),movement().home),m->GetCrtPropNum(enPROP_NPC_MonsterID))&&
  !risk::riskState().history.avoid(worldState().mapId,m->GetLoc(),now)&&
  (!actorState().session.actor||m->GetCrtPropNum(enPROP_Base_Level)<=risk::riskState().history.ceiling(actorState().session.actor->GetCrtPropNum(enPROP_Actor_Exploit_Level),now))&&!m->IsDying()&&!avoid(m->GetUID(),now);
}
ICreature *choose(IGameWorld *world,POINTS from,DWORD now){
 timing::Scope perfScope(timing::Target);
 if(battle().focus){
  auto p=world->GetThing(battle().focus);
  if(p&&p->GetThingClass()==enThing_Class_NPC){
   auto m=static_cast<ICreature*>(p);
   if(eligible(m,now)){
    int life=m->GetCrtPropNum(enPROP_HP);
    if(life<avoidance().lastLife){avoidance().changed=now;avoidance().lastLife=life;}
    if(!due(now,avoidance().changed,12000))return m;
    abandon(now);
   }
  }
  battle().focus=0;
 }
 static IMonster *list[8192];int count=_countof(list);
 telemetry::scans++;if(!timing::measure(timing::MonsterList,[&]{return world->GetMonsterList(list,count);})||count<0||count>_countof(list))return nullptr;
 
 ICreature *best=nullptr;int nearest=2*targets().radius+1;
 // After three close targets, take a short patrol toward the nearest outlying mob.
 ICreature *patrol=nullptr;int outer=11;
 for(int i=0;i<count;i++){
  auto m=reinterpret_cast<ICreature*>(list[i]);
  if(!m||m->GetThingClass()!=enThing_Class_NPC)continue;
  int d=distance(from,m->GetLoc());
  bool explore=targets().stationary>=3&&d>5&&d<outer;
  if((d>=nearest&&!explore)||!eligible(m,now))continue;
  if(explore){outer=d;patrol=m;}
  if(d>=nearest)continue;
  nearest=d;best=m;
 }
 if(patrol){best=patrol;nearest=outer;}
 if(best){
  targets().stationary=nearest>5?0:min(3,targets().stationary+1);
  battle().focus=best->GetUID();avoidance().lastLife=best->GetCrtPropNum(enPROP_HP);avoidance().changed=now;
  record("hunt monster=%d uid=%lld hp=%d at=%d,%d distance=%d",best->GetCrtPropNum(enPROP_NPC_MonsterID),battle().focus,avoidance().lastLife,best->GetLoc().x,best->GetLoc().y,nearest);
 }
 return best;
}
bool step(ICreature *c,POINTS goal,int gap,DWORD now,bool returning=false){
 timing::Scope perfScope(timing::Move);
 auto map=currentBot->host->GetMapContainer(worldState().mapId);POINTS *path=nullptr;int n=0;
 auto from=c->GetLoc();Route route{};
 if(!map||!map->IsValid())return false;
 // A live monster can occupy its tile. Try nearby firing positions as well.
 const int offsets[][2]={{0,0},{2,0},{-2,0},{0,2},{0,-2},{1,1},{1,-1},{-1,1},{-1,-1},{1,0},{-1,0},{0,1},{0,-1}};
 for(auto &off:offsets){
 POINTS dest={short(goal.x+off[0]),short(goal.y+off[1])};
 path=nullptr;n=0;
 if(distance(dest,goal)>gap||distance(dest,movement().home)>targets().radius||!map->IsTileInMap(dest.x,dest.y)||!(++telemetry::paths,timing::measure(timing::NativePath,[&]{return map->FindPath(from,dest,&path,n);})))continue;
 if(!segment(from,dest,path,n,0,route))continue;
 route.count=min(route.count,5);
 while(route.count>2&&distance(route.points[route.count-2],goal)<=gap)--route.count;
 bool inside=true;
 for(int i=1;i<route.count;i++)if(distance(route.points[i],movement().home)>targets().radius)inside=false;
 if(!inside&&!returning)continue;
 movement().end=route.points[route.count-1];movement().last=from;movement().progress=now;movement().waiting=true;
 record("hunt move=%d,%d -> %d,%d goal=%d,%d",from.x,from.y,movement().end.x,movement().end.y,goal.x,goal.y);
 c->OnMessage(MAKE_MSGID(MAINACTION_CIRCULTYPE_CSC_S,MAINACTION_MSGID_MOVE),
              (LPCSTR)&route,sizeof(int)+route.count*sizeof(POINTS));
 return true;
 }
 record("hunt no path from=%d,%d goal=%d,%d n=%d",from.x,from.y,goal.x,goal.y,n);
 return false;
}
