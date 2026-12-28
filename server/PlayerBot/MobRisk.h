// PvP only. One local danger grid per movement decision. No engine pointers retained.
namespace danger {
struct Grid {
 POINTS center{};
 int cells[9][9]{};
 int mobs=0;
 void add(POINTS at,int delta){
  const int x=at.x-center.x+4,y=at.y-center.y+4;
  if(x<-5||x>13||y<-5||y>13)return;
  ++mobs;
  int weight=delta>=10?5:delta>=4?3:delta>=-5?2:1;
  for(int i=max(0,x-5);i<=min(8,x+5);++i)
   for(int j=max(0,y-5);j<=min(8,y+5);++j){
    int d=max(abs(i-x),abs(j-y));
    cells[i][j]+=weight*(d<=1?10:d<=2?7:d<=3?4:d<=4?2:1);
   }
 }
 int at(POINTS p)const{
  if(distance(p,center)>4)return 100000;
  return cells[p.x-center.x+4][p.y-center.y+4];
 }
 int cost(const Route& r)const{
  int sum=0,peak=0;
  for(int i=1;i<r.count;i++){
   int v=at(r.points[i]);sum+=v;peak=max(peak,v);
  }
  return peak+sum/(r.count-1)+2*at(r.points[r.count-1]);
 }
};
bool scan(IGameWorld* w,ICreature* a,Grid& g){
 static IMonster* list[8192];
 int n=_countof(list);
 ++telemetry::scans;
 if(!timing::measure(timing::MonsterList,[&]{return w->GetMonsterList(list,n);})||n<0||n>_countof(list))return false;
 int level=a->GetCrtPropNum(enPROP_Actor_Exploit_Level),side=a->GetCrtPropNum(enPROP_CampID);
 for(int i=0;i<n;++i){
  auto m=reinterpret_cast<ICreature*>(list[i]);
  if(!m||m->GetThingClass()!=enThing_Class_NPC||distance(m->GetLoc(),g.center)>9||m->IsDying()||m->GetCrtPropNum(enPROP_HP)<=0)continue;
  int kind=m->GetCrtPropNum(enPROP_NPC_Type);
  if((kind!=enNPCType_wild&&kind!=enNPCType_Camp)||m->GetCrtPropNum(enPROP_CampID)==side)continue;
  g.add(m->GetLoc(),m->GetCrtPropNum(enPROP_Base_Level)-level);
 }
 return true;
}
struct Plan {
 Route route{};
 int first=-1,risk=0,score=0,count=0;
 void consider(const Grid& g,const Route& r,int gain,bool flee){
  if(gain<1)return;
  int v=g.cost(r);
  if(first<0)first=v;
  int rank=v-(flee?9:6)*gain;
  if(!count++||rank<score){score=rank;route=r;risk=v;}
 }
};
bool unsafe(bool flee,int risk,int end){return !flee&&(risk>=120||end>=30);}
bool move(IGameWorld* w,ICreature* a,POINTS rival,int gap,bool flee,DWORD now,bool escaping=false){
 timing::Scope perf(timing::Move);
 auto map=currentBot->host->GetMapContainer(worldState().mapId);
 if(!map||!map->IsValid())return false;
 Grid g{};auto from=g.center=a->GetLoc();int d=distance(from,rival);
 if(!scan(w,a,g))return false;
 Plan plan;
 auto test=[&](POINTS goal){
  if(!map->IsTileInMap(goal.x,goal.y)||map->IsBlock(goal))return;
  POINTS* path=nullptr;int n=0;Route r{};
  ++telemetry::paths;
  if(!timing::measure(timing::NativePath,[&]{return map->FindPath(from,goal,&path,n);})||!segment(from,goal,path,n,0,r))return;
  r.count=min(r.count,5);
  for(int k=1;k<r.count;k++){
   if(distance(r.points[k],movement().home)>(escaping?36:targets().radius)||distance(r.points[k],r.points[k-1])>1)return;
   if(!flee&&distance(r.points[k],rival)<=gap){r.count=k+1;break;}
  }
  int after=distance(r.points[r.count-1],rival);
  plan.consider(g,r,flee?after-d:d-after,flee);
 };
 if(!flee)test(rival);
 const int dirs[][2]={{1,0},{-1,0},{0,1},{0,-1},{1,1},{1,-1},{-1,1},{-1,-1}};
 for(int length:{4,2})for(auto& dir:dirs){
  POINTS goal={short(from.x+length*dir[0]),short(from.y+length*dir[1])};
  int after=distance(goal,rival);
  if(flee?after>d:after<d)test(goal);
 }
 if(!plan.count)return false;
 auto& r=plan.route;auto end=r.points[r.count-1];
 bool stop=unsafe(flee,plan.risk,g.at(end));
 record("duel risk tick=%lu action=%s mobs=%d options=%d first=%d chosen=%d from=%d,%d end=%d,%d stop=%d",
  now,escaping?"evade":flee?"flee":"chase",g.mobs,plan.count,plan.first,plan.risk,from.x,from.y,end.x,end.y,int(stop));
 if(stop){fieldTrial::self().done=true;battle().focus=0;record("duel stop unsafe pursuit");return false;}
 movement().end=end;movement().last=from;movement().progress=now;movement().waiting=true;
 a->OnMessage(MAKE_MSGID(MAINACTION_CIRCULTYPE_CSC_S,MAINACTION_MSGID_MOVE),(LPCSTR)&r,sizeof(int)+r.count*sizeof(POINTS));
 return true;
}
}
