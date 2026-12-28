// Only the scene timer mutates the board. No actor pointers survive a tick.
struct Call {
 unsigned serial=0;int victim=0,enemy=0,side=0,map=0;POINTS at{};DWORD start=0;
 int level=0,remote=0;
 bool recruit(int lv,int faction,int here,DWORD now)const{
  return live(now)&&!remote&&count<3&&side==faction&&here!=map&&lv>=17&&lv>=level&&now-start<6000&&(lv>level||now-start>=1000);
 }
 int members[3]{},count=0;
 bool live(DWORD now)const{return serial&&now-start<(remote?60000u:25000u);}
 bool allows(int id,int faction,int where,DWORD now)const{
  return live(now)&&where==map&&faction==side&&id!=victim&&id!=enemy;
 }
 bool join(int id){
  if(count>=3)return false;
  for(int i=0;i<count;i++)if(members[i]==id)return false;
  members[count++]=id;return true;
 }
};
struct Board {
 Call calls[24]{};unsigned seq=0;
 Call* publish(int id,int enemy,int side,int map,POINTS pos,DWORD now){
  Call* free=nullptr;
  for(auto& c:calls){
   if(!c.live(now)){if(!free)free=&c;continue;}
   if(c.enemy==enemy&&c.map==map&&c.side==side)return nullptr;
  }
  if(!free)return nullptr;
  if(!++seq)++seq;
  *free=Call{};free->serial=seq;free->victim=id;free->enemy=enemy;free->side=side;
  free->map=map;free->at=pos;free->start=now;return free;
 }
 void remove(int id){for(auto& c:calls)if(c.victim==id||c.enemy==id)c.serial=0;}
};
Board board;
struct Aid {
 int chance=50,radius=20;unsigned job=0;
 DWORD lastCall=0,scan=0,nextTry=0,since=0;
 POINTS origin{},dest{};bool moving=false;
 bool ask(int times,DWORD now,int roll)const{
  return times==2&&roll<chance&&(!lastCall||now-lastCall>=90000);
 }
};
