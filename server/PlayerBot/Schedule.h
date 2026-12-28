namespace schedule {
enum Mode {Train,Town,Roam,Idle,Market,Rest};
const char* names[]={"train","town","roam","idle","market","rest"};

struct Preferences {
 int t0=12,t1=30,sleep=15,roam=30,idle=30,i0=90,i1=360,m0=5,m1=15;
 int between(int low,int high){return low+transit::pick(high-low+1);}
};
struct ScheduleState {
 Mode mode=Train,plan=Train;
 DWORD started,span,stepAt,safeAt,wakeAt;
 bool enabled,sleeping,probe;
 int visits;
 POINTS dest;
 Preferences pref;
};
inline ScheduleState& scheduleState(){return part<ScheduleState>();}

template<class Read> void configure(Read get){
 Preferences p={get("t0"),get("t1"),get("sleep"),get("roam"),get("idle"),get("i0"),get("i1"),get("m0"),get("m1")};
 if(p.t0<1||p.t1<p.t0||p.t1>180||p.sleep<0||p.roam<0||p.idle<0||p.sleep>100||p.roam>100||p.idle>100||
    p.sleep+p.roam+p.idle>100||p.i0<1||p.i1<p.i0||p.i1>3600||p.m0<1||p.m1<p.m0||p.m1>120)p=Preferences{};
 scheduleState().pref=p;
 record("preferences training=%d-%d market=%d%% radius=%d",p.t0,p.t1,100-p.sleep-p.roam-p.idle,combat::targets().radius);
}
Mode choose(unsigned roll,int trips){
 if(trips>=4||roll<scheduleState().pref.sleep)return Rest;
 if(roll<scheduleState().pref.sleep+scheduleState().pref.roam)return Roam;
 if(roll<scheduleState().pref.sleep+scheduleState().pref.roam+scheduleState().pref.idle)return Idle;
 return Market;
}
void enter(Mode m,DWORD now,DWORD seconds){
 scheduleState().mode=m;scheduleState().started=now;scheduleState().span=seconds*1000;scheduleState().stepAt=now-2000;scheduleState().safeAt=0;
 outing::outingState().remaining=0;combat::battle().focus=0;
 record("schedule state=%s tick=%lu seconds=%lu map=%d",names[m],now,seconds,worldState().mapId);
}
void train(DWORD now){
 market::marketState().sample=false;scheduleState().probe=false;scheduleState().plan=Train;
 enter(Train,now,scheduleState().pref.between(scheduleState().pref.t0*60,scheduleState().pref.t1*60));
}
void init(bool active){
 scheduleState().enabled=active;buddy::petState().reserveStock=scheduleState().enabled&&buddy::petState().enabled;
 if(!scheduleState().enabled)return;
 if(!scheduleState().span)train(GetTickCount());
}
void finish(DWORD now){
 outing::reset(outing::ToCamp,now);
 train(now);
}
bool atShop(DWORD now){
 timing::Scope perfScope(timing::Schedule);
 if(scheduleState().mode!=Town)return false;
 outing::reset(outing::Hunt,now);
 scheduleState().visits++;
 if(scheduleState().plan==Rest){
  enter(Rest,now,scheduleState().probe?10:600+transit::pick(1801));
  scheduleState().visits=0;life::lifeState().restRequest=true;
 }else if(scheduleState().plan==Market){
  scheduleState().dest=worldState().empire?outing::outingState().shop:worldState().mapId==25?POINTS{185,273}:worldState().mapId==10?POINTS{184,308}:POINTS{306,313};
  scheduleState().dest.x+=short(transit::pick(7))-3;scheduleState().dest.y+=short(transit::pick(7))-3;
  enter(Market,now,120);
 }else{
  scheduleState().dest=outing::outingState().shop;
  enter(scheduleState().plan,now,scheduleState().probe?20:scheduleState().pref.between(scheduleState().pref.i0,scheduleState().pref.i1));
 }
 return true;
}
void detached(DWORD now){
 scheduleState().sleeping=scheduleState().mode==Rest;
 if(scheduleState().sleeping){scheduleState().wakeAt=now+scheduleState().span;record("schedule offline wake=%lu",scheduleState().wakeAt);}
 scheduleState().mode=scheduleState().plan=Train;scheduleState().span=0;scheduleState().probe=false;market::marketState().sample=false;market::marketState().live=false;
}
bool wake(DWORD now){
 if(!scheduleState().sleeping)return false;
 if(timing::measure(timing::Files,[&]{return controls::attributes(currentBot->file_hold);})!=INVALID_FILE_ATTRIBUTES){scheduleState().sleeping=false;return false;}
 if(LONG(now-scheduleState().wakeAt)<0)return false;
 scheduleState().sleeping=false;record("schedule wake tick=%lu",now);return true;
}
bool tick(IActor* a,IGameWorld* w,DWORD now){
 timing::Scope perfScope(timing::Schedule);
 if(!scheduleState().enabled||!gates::field(worldState().mapId)||travel::travelState().goal||returnState().recovery.walking)return false;
 if(currentBot->slotNumber==3&&scheduleState().mode==Train&&timing::measure(timing::Files,[&]{return controls::attributes(currentBot->file_showcase);})!=INVALID_FILE_ATTRIBUTES&&
    MoveFileExA(currentBot->file_showcase,currentBot->archive_showcase_used,MOVEFILE_REPLACE_EXISTING)){
   outing::outingState().camp=movement().home;outing::remember();outing::reset(outing::Hunt,now);
   scheduleState().plan=Market;scheduleState().mode=Town;atShop(now);
   market::marketState().sample=true;
   record("showcase route map=%d goal=%d,%d",worldState().mapId,scheduleState().dest.x,scheduleState().dest.y);
 }
 if(scheduleState().mode==Town){
  if(outing::outingState().stage!=outing::ToShop)train(now);
  return false;
 }
 if(scheduleState().mode==Train){
  if(!scheduleState().probe&&timing::measure(timing::Files,[&]{return controls::attributes(currentBot->file_preview);})!=INVALID_FILE_ATTRIBUTES&&
    MoveFileExA(currentBot->file_preview,currentBot->archive_preview_used,MOVEFILE_REPLACE_EXISTING)){
   scheduleState().plan=Mode(2+(currentBot->slotNumber-1)%4);scheduleState().probe=true;scheduleState().span=1;scheduleState().started=now-1;
  }
  if(now-scheduleState().started<scheduleState().span)return false;
  if(combat::battle().watched||!combat::due(now,combat::battle().action,combat::battle().hold))return true;
  if(outing::outingState().stage==outing::ToCamp)return false;
  if(!scheduleState().probe)scheduleState().plan=choose(transit::pick(100),scheduleState().visits);
  if(!outing::active()){
   if(!outing::locate(w,a->GetLoc(),true)){train(now);return false;}
   outing::outingState().camp=a->GetLoc();outing::remember();outing::reset(outing::ToShop,now);
  }
  enter(Town,now,150);
  record("schedule intent=%s shop=%d,%d",names[scheduleState().plan],outing::outingState().shop.x,outing::outingState().shop.y);
  return false;
 }
 if(scheduleState().mode==Rest)return true;
 auto pos=a->GetLoc();
 if(now-scheduleState().started>=scheduleState().span||(!market::marketState().sample&&a->GetCrtPropNum(enPROP_Actor_IsFighting))||timing::measure(timing::Files,[&]{return controls::attributes(currentBot->file_travel);})!=INVALID_FILE_ATTRIBUTES){
  if(market::close(a))finish(now);
  return true;
 }
 if(scheduleState().mode==Idle||market::marketState().live||now-scheduleState().stepAt<1000)return true;
 if(scheduleState().mode==Market&&distance(pos,scheduleState().dest)<=2){
  if(a->GetCrtPropNum(enPROP_Actor_IsFighting)){scheduleState().safeAt=0;return true;}if(!scheduleState().safeAt)scheduleState().safeAt=now;
  if(now-scheduleState().safeAt<3000)return true;
  bool demo=market::marketState().sample;market::marketState().sample=false;
  if(demo)market::giveSample(a);
  if(market::open(a)){
   enter(Market,now,demo?3600:scheduleState().probe?15:scheduleState().pref.between(scheduleState().pref.m0*60,scheduleState().pref.m1*60));
   record("stall confirmed map=%d at=%d,%d",worldState().mapId,pos.x,pos.y);
  }
  else{record("schedule market visit only");enter(Idle,now,scheduleState().probe?10:45);}
  return true;
 }
 if(scheduleState().mode==Roam&&distance(pos,scheduleState().dest)<=2){
  if(now-scheduleState().stepAt<4000)return true;
  for(int i=0;i<8;i++){
   POINTS p=outing::outingState().shop;p.x+=int(transit::pick(17))-8;p.y+=int(transit::pick(17))-8;
   if(distance(pos,p)>4&&outing::reachable(pos,p)){scheduleState().dest=p;outing::outingState().remaining=0;break;}
  }
 }
 scheduleState().stepAt=now;
 if(distance(pos,scheduleState().dest)>2)outing::walk(a,scheduleState().dest,now);
 return true;
}
}

