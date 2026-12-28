namespace reinforce {
bool tick(IActor* a,IGameWorld* w,DWORD now){
 auto& d=worldState().dispatch;auto& m=risk::riskState().aid;
 int here=worldState().mapId,side=a->GetCrtPropNum(enPROP_CampID);
 bool standby=d.reserve&&fieldTrial::self().mode==2;
 auto& tr=travel::travelState();
 if(d.ticket){
  risk::Call* live=nullptr;
  for(auto& c:risk::board.calls)if(c.serial==d.ticket&&c.remote==currentBot->botId&&
    c.side==side&&c.live(now)&&fieldTrial::enabled())live=&c;
  if(live&&here==d.destination){
   if(!d.landed){
    d.landed=true;m.job=d.ticket;m.nextTry=0;
    record("remote arrived serial=%u map=%d at=%d,%d",d.ticket,here,a->GetLoc().x,a->GetLoc().y);
   }
   if(m.job==d.ticket){
    if(!d.reserve&&distance(a->GetLoc(),live->at)>12){
     if(combat::due(now,m.nextTry,750)){
      m.nextTry=now;
      if(!relief::move(a,live->at,now))m.job=0;
     }
     return true;
    }
    duel::tick(w,a,now);
    return true;
   }
  }else if(live&&tr.goal&&!tr.stalled)return travel::tick(a,w,now);
  record("remote end serial=%u map=%d",d.ticket,here);
  d.ticket=0;d.landed=false;d.cool=now;m.job=0;combat::battle().focus=0;
  if(d.reserve&&here==fieldTrial::mine){
   d.shuttle={here,int(life::lifeState().original.lCurMapID),{},{}};
   worldState().crossing=&d.shuttle;return true;
  }
  if(tr.goal&&!transit::transitState().riding&&gates::field(here)){
   tr.goal=0;tr.relocating=false;transit::transitState().count=0;
  }
  tr.lastLevel=0;
  return standby;
 }
 if(!standby&&(fieldTrial::active()||!gates::field(here)||schedule::scheduleState().mode!=schedule::Train||
  outing::active()||tr.goal||returnState().recovery.walking||transit::transitState().riding||market::marketState().live))return false;
 if(!combat::due(now,d.check,500)||!combat::due(now,d.cool,90000)||m.job||m.moving||
  strcmp(fieldTrial::self().profile,"fighter")||!m.radius||combat::battle().watched||
  !combat::due(now,combat::battle().action,combat::battle().hold)||!fieldTrial::enabled())return standby;
 d.check=now;
 if(100LL*a->GetCrtPropNum(enPROP_HP)<65LL*a->GetCrtPropNum(enPROP_HP_Max))return standby;
 int level=a->GetCrtPropNum(enPROP_Actor_Exploit_Level);
 for(auto& c:risk::board.calls){
  if(!c.recruit(level,side,here,now)||risk::riskState().history.avoid(c.map,c.at,now))continue;
  auto dest=currentBot->host->GetGameWorld(c.map);
  if(!dest||dest->IsDestroy())continue;
  if(standby){
   if(c.map!=fieldTrial::mine||level>25)continue;
  }else if(!gates::field(c.map)||!transit::plan(c.map,true))continue;
  if(!c.join(currentBot->botId))continue;
  c.remote=currentBot->botId;d.ticket=c.serial;d.at=c.at;d.destination=c.map;
  combat::battle().focus=0;
  record("remote depart serial=%u helper=%d side=%d level=%d callerLevel=%d from=%d to=%d enemy=%d",c.serial,c.remote,side,level,c.level,here,c.map,c.enemy);
  record("aid accept serial=%u helper=%d side=%d enemy=%d distance=-1",c.serial,c.remote,side,c.enemy);
  if(standby){
   d.shuttle={here,c.map,{},c.at};worldState().crossing=&d.shuttle;
  }else{
   tr.goal=c.map;tr.relocating=true;tr.began=now;tr.delay=0;tr.retries=0;tr.stalled=false;
   outing::outingState().remaining=0;
  }
  return true;
 }
 return standby;
}
}
