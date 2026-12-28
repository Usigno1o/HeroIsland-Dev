// Short, interruptible detours. Restore the original hunting anchor after each step.
namespace relief {
bool move(IActor* a,POINTS goal,DWORD now){
 auto home=movement().home;
 movement().home=goal;
 bool ok=combat::step(a,goal,2,now,true);
 movement().home=home;
 return ok;
}
bool relocate(IActor* a,DWORD now){
 auto& r=risk::riskState();auto& m=r.aid;
 if(!m.moving)return false;
 auto pos=a->GetLoc();
 if(now-m.since>60000){m.moving=false;record("aid relocate expired");return false;}
 if(!combat::due(now,m.nextTry,700))return true;
 auto map=currentBot->host->GetMapContainer(worldState().mapId);
 if(!map||!map->IsValid())return true;
 if(!m.nextTry||same(pos,m.dest)||distance(pos,m.dest)<=2){
  if(m.nextTry&&!r.history.avoid(worldState().mapId,pos,now)){
   movement().home=pos;m.moving=false;
   record("aid arrived at=%d,%d distance=%d",pos.x,pos.y,distance(pos,m.origin));return true;
  }
  const int dirs[][2]={{1,0},{1,1},{0,1},{-1,1},{-1,0},{-1,-1},{0,-1},{1,-1}};
  int base=transit::pick(8);
  for(int i=0;i<8;i++){
   auto d=dirs[(base+i)%8];
   POINTS goal={short(m.origin.x+18*d[0]),short(m.origin.y+18*d[1])};
   if(!map->IsTileInMap(goal.x,goal.y)||map->IsBlock(goal)||r.history.avoid(worldState().mapId,goal,now))continue;
   if(move(a,goal,now)){m.nextTry=now;m.dest=goal;return true;}
  }
  m.dest=pos;m.nextTry=now;return true;
 }
 m.nextTry=now;
 if(!move(a,m.dest,now))m.dest=pos;
 return true;
}
IActor* assist(IGameWorld* w,IActor* a,int side,DWORD now){
 auto& r=risk::riskState();auto& m=r.aid;
 int map=a->GetMapID(),id=currentBot->botId;
 auto pos=a->GetLoc();
 if(!m.radius||100LL*a->GetCrtPropNum(enPROP_HP)<45LL*a->GetCrtPropNum(enPROP_HP_Max)){
  m.job=0;return nullptr;
 }
 if(!m.job&&!combat::due(now,m.scan,950))return nullptr;
 m.scan=now;
 for(auto& c:risk::board.calls){
  if((m.job&&c.serial!=m.job)||!c.allows(id,side,map,now))continue;
  if(!m.job&&(c.count>=3||(!c.remote&&c.count>=2&&now-c.start<6000)||distance(pos,c.at)>m.radius))continue;
  auto b=w->GetActorByActorID(c.enemy);
  if(!b||b->GetMapID()!=map||b->IsDying()||b->GetCrtPropNum(enPROP_HP)<=0){c.serial=0;continue;}
  if(
     !fieldTrial::hostile(side,b->GetCrtPropNum(enPROP_CampID))||
     distance(b->GetLoc(),c.at)>24||distance(pos,b->GetLoc())>m.radius+6||
     r.history.avoid(map,b->GetLoc(),now)||combat::avoid(b->GetUID(),now))continue;
  if(!m.job){
   if(!c.join(id))continue;
   m.job=c.serial;m.nextTry=0;
   record("aid accept serial=%u helper=%d side=%d enemy=%d distance=%d",c.serial,id,side,c.enemy,distance(pos,b->GetLoc()));
  }
  return b;
 }
 if(m.job)record("aid end serial=%u",m.job);
 m.job=0;return nullptr;
}
}
