#include <initializer_list>
#include "Stand.cpp"
#include <cassert>
int main(){
 {
  using namespace follow::recovery;
  assert(decide(false,false,0,10,0)==Normal);
  assert(decide(true,true,5000,100,6000)==Run);
  assert(decide(true,false,1000,75,4000)==Run);
  assert(decide(true,false,2000,75,6000)==Rest);
  assert(decide(true,false,4000,65,6000)==Resume);
  assert(decide(true,false,4000,30,13000)==Quit);
  puts("PASS: aggro interruption, recovery, resume and low-life disengage");
 }
 {
  using namespace follow::combat::danger;
  assert(unsafe(false,120,12)&&unsafe(false,88,31)&&!unsafe(true,240,70)&&!unsafe(false,24,5));
  Grid g{};g.center={20,20};
  follow::Route direct={5,{{20,20},{21,20},{22,20},{23,20},{24,20}}};
  follow::Route side={5,{{20,20},{21,21},{22,22},{23,23},{24,24}}};
  assert(!g.cost(direct));
  g.add({24,19},12);int strong=g.cost(direct);
  Grid weak{};weak.center=g.center;weak.add({24,19},-8);assert(weak.cost(direct)<strong);
  g.add({23,19},1);assert(g.cost(direct)>strong);
  g.add({30,20},15);assert(g.mobs==2);
  for(bool flee:{false,true}){
   Plan p;p.consider(g,direct,4,flee);p.consider(g,side,3,flee);
   assert(p.risk<p.first&&p.route.points[4].y==24);
   p.consider(g,direct,-1,flee);assert(p.count==2);
  }
  puts("PASS: PvP avoidance, density, levels, empty and distant tiles, retreat and pursuit");
 }
 {
  using namespace follow::tactics;
  View v={80,100,17,17,1,1,8,"fighter",false};
  assert(choose(v).action==Chase);
  v.profile="merchant";assert(choose(v).action==Flee);
  v.friends=2;assert(choose(v).action==Chase);
  v.foes=2;assert(choose(v).action==Flee);
  v.level=25;assert(choose(v).action==Chase);
  v.hp=12;assert(choose(v).action==Flee);
  v.range=12;assert(choose(v).action==Disengage);
  v=View{55,75,17,17,1,1,4,"balanced",true};
  assert(choose(v).action==Flee);
  v.other=40;assert(choose(v).action==Fight);
  v.rival=28;v.foes=3;assert(choose(v).action==Flee);
  assert(nerve("social",2)>nerve("social",1));
  puts("PASS: PvP HP, levels, numbers, personality, pursuit, retreat and re-engagement");
 }
 assert(fieldTrial::hostile(1,0)&&fieldTrial::hostile(0,1));
 assert(!fieldTrial::hostile(0,0)&&!fieldTrial::hostile(1,1)&&!fieldTrial::hostile(2,1)&&!fieldTrial::hostile(-1,0));
 assert(add(roster,nullptr,1,19631,5689)); Bind firstBot(roster[0].get());
 {
  Admission gate;
  assert(!gate.take(0)&&!gate.take(1000000));
  for(int i=1;i<=10;i++)assert(gate.take(i)==(i==1));
  assert(gate.pending.size()==9);
  for(int i=2;i<=10;i++){
   gate.nextTick();
   assert(!gate.take(1));
   for(int j=i;j<=10;j++)assert(gate.take(j)==(j==i));
  }
  gate.nextTick();
  assert(gate.take(1)&&gate.pending.size()==0);
  puts("PASS: one spawn per tick, FIFO, reentry and duplicate waits");
 }
 {
  botlog::Buffer q;
  char name[128];sprintf_s(name,"botlog-%lu.tmp",GetCurrentProcessId());
  assert(GetFileAttributesA(name)==INVALID_FILE_ATTRIBUTES);
  q.append(name,"a",1);q.append(name,"b",1);
  assert(q.size==2&&GetFileAttributesA(name)==INVALID_FILE_ATTRIBUTES);
  q.flush();assert(!q.size);
  FILE *f=fopen(name,"rb");assert(f&&fgetc(f)=='a'&&fgetc(f)=='b'&&fgetc(f)==EOF);fclose(f);
  assert(q.stream!=INVALID_HANDLE_VALUE);
  q.flush(true);assert(q.stream==INVALID_HANDLE_VALUE);
  assert(DeleteFileA(name));
  sprintf_s(name,"PlayerBot%lu.logout",GetCurrentProcessId());
  HANDLE flag=CreateFileA(name,GENERIC_WRITE,0,nullptr,CREATE_NEW,0,nullptr);
  assert(flag!=INVALID_HANDLE_VALUE);CloseHandle(flag);
  controls::scan();assert(controls::valid&&controls::attributes(name)!=INVALID_FILE_ATTRIBUTES);
  assert(DeleteFileA(name));controls::scan();
  assert(controls::attributes(name)==INVALID_FILE_ATTRIBUTES);
  q.append("","x",1);q.flush();assert(q.size==1);
  puts("PASS: batched log order, flush and failed write retention");
 }
 assert(nativeSkills::behavior(0)==1&&nativeSkills::behavior(1)==0&&nativeSkills::behavior(2)==4&&nativeSkills::behavior(9)<0);
 nativeSkills::Skill sample{nullptr,0,4,1,0};
 assert(nativeSkills::valid(sample,4)&&!nativeSkills::valid(sample,3));
 sample.attack=-1;assert(!nativeSkills::valid(sample,4));
 DWORD outer=0,inner=0;timing::Meter m{};
 m.change(&outer,10);m.change(&inner,30);m.change(&outer,55);m.change(nullptr,70);
 assert(outer==35&&inner==25);
 puts("PASS: exclusive timing without nested double counting");
 telemetry::Ping ping{telemetry::signature,2,123,7,42};
 assert(telemetry::valid(ping,20,123,7,6));
 assert(!telemetry::valid(ping,19,123,7,6)&&!telemetry::valid(ping,20,123,7,7));
 assert(!telemetry::valid(ping,20,124,7,6)&&!telemetry::valid(ping,20,123,8,6));
 puts("PASS: probe length, PID, sequence, replay");
 assert(buddy::stockId(80037)&&!buddy::stockId(102)&&!buddy::stockId(202)&&!buddy::stockId(5301));
 SC_THING_ACTION_HEAD hdr{};hdr.m_wKeyRoot=CMD_ROOT_THING;hdr.m_wKeyMain=ROOTTHING_SC_MAIN_ACTION;
 hdr.m_wKeySub=MAKE_MSGID(MAINACTION_CIRCULTYPE_CSC,MAINACTION_MSGID_BTSALE);
 char reply[sizeof hdr+10]={};memcpy(reply,&hdr,sizeof hdr);
 auto cmd=reply+sizeof hdr;
 cmd[0]=1;market::receive(reply,sizeof hdr+5);assert(market::marketState().setup==-1);
 market::receive(reply,sizeof reply);assert(market::marketState().setup==0);
 cmd[0]=9;cmd[1]=2;market::receive(reply,sizeof reply);assert(market::marketState().opened==2);
 cmd[1]=0;market::receive(reply,sizeof reply);assert(market::marketState().opened==0);
 cmd[0]=10;market::receive(reply,sizeof reply);assert(market::marketState().closed==0);
 puts("PASS: stall replies and stock allowlist");
 for(unsigned i=0;i<100;i++){using namespace follow::schedule;assert(choose(i,4)==Rest);assert(choose(i,0)==(i<15?Rest:i<45?Roam:i<75?Idle:Market));}
 puts("PASS: schedule weights and forced rest");
 {
  follow::risk::History h;
  POINTS p={100,100};
  assert(!h.died(0,10,p,100)&&!h.died(0,10,p,300100));
  assert(h.died(0,10,p,301000)&&h.ceiling(15,301000)==13);
  assert(!h.died(0,10,p,304000)&&h.died(0,10,p,305000)&&h.grade(15,305000)==11);
  assert(h.grade(15,1205000)==15&&!h.avoid(10,p,1205000));
  follow::risk::Streak chain;
  assert(chain.add(7,10,100)==1&&chain.add(8,10,200)==1&&chain.add(7,10,300)==1);
  assert(chain.add(0,10,400)==0&&chain.add(7,10,500)==1&&chain.add(7,10,600500)==1);
  assert(chain.add(7,10,600501)==2&&chain.add(7,11,600502)==1);
  follow::risk::Aid pref;pref.chance=100;
  assert(pref.ask(2,100,99)&&!pref.ask(3,200,0));pref.chance=0;assert(!pref.ask(2,100,0));
  follow::risk::Board calls;
  auto c=calls.publish(1,2,1,122,p,100);
  assert(c&&!calls.publish(3,2,1,122,p,200));
  assert(!c->allows(1,1,122,200)&&!c->allows(3,0,122,200)&&!c->allows(3,1,103,200));
  assert(c->allows(3,1,122,200)&&!c->allows(3,1,122,25100));
  c->level=17;
  assert(!c->recruit(16,1,25,1200)&&!c->recruit(18,0,25,1200)&&!c->recruit(18,1,122,1200));
  assert(c->recruit(18,1,25,150)&&!c->recruit(17,1,25,150)&&c->recruit(17,1,25,1200));
  assert(!c->recruit(18,1,25,6100));
  c->remote=42;assert(!c->recruit(18,1,25,150)&&c->live(25100)&&!c->live(60100));c->remote=0;
  assert(c->join(3)&&!c->join(3)&&c->join(4)&&c->join(5)&&!c->join(6));
  puts("PASS: consecutive killer, map/time reset, aid dedup, faction and cap");
  follow::risk::History pk;
  assert(!pk.died(-1,10,p,50)&&!pk.died(9,10,p,100)&&!pk.died(8,10,p,200));
  assert(!pk.died(9,25,p,300)&&!pk.died(9,10,p,350)&&pk.died(9,10,p,400));
  assert(pk.grade(15,400)==15&&pk.avoid(10,{160,100},400)&&!pk.avoid(10,{161,100},400));
  assert(!pk.avoid(25,p,400)&&!pk.avoid(10,p,900400));
  assert(!pk.died(8,10,p,901000));
  puts("PASS: repeated deaths, attacker identity, exclusion radius and expiry");
 }
 assert(gates::training(10)==25&&gates::training(11)==10&&gates::training(15)==10&&gates::training(16)==98);
 assert(!gates::field(91)&&!gates::field(2)&&gates::field(98));
 assert(!gates::next(25,25)&&!gates::next(25,32)&&!gates::next(91,10));
 assert(!gates::next(2,10)&&gates::next(25,10)->landing.x==96);
 for(auto& e:gates::edges)assert(gates::next(e.to,e.from)->to==e.from);
 struct MockTown {
  bool IsValid(){return true;}
  bool IsTileInMap(int x,int y){return x>=0&&x<240&&y>=0&&y<240;}
  bool IsBlock(POINTS p){return p.x==85&&p.y<60;}
 } mock;
 POINTS route[512];
 int n=townRoute::plan(&mock,POINTS{10,30},POINTS{160,30},2,route,512);
 assert(n>128&&route[n-1].x==10&&abs(route[0].x-160)<=2);
 for(int i=1;i<n;i++)assert(!mock.IsBlock(route[i])&&follow::distance(route[i-1],route[i])==1);
 assert(!townRoute::plan(&mock,POINTS{10,30},POINTS{160,30},2,route,5));
 puts("PASS: long route around obstacles");
 assert(autoGear::interval==600000);
 assert(follow::outing::firstBatch(3,16,18,18,506)==21);
 assert(follow::outing::firstBatch(0,0,18,18,36)==1);
 assert(follow::outing::firstBatch(0,0,18,18,17)==0);
 assert(follow::outing::firstBatch(2,4,18,18,2000)==30);
 assert(follow::outing::low(3,20)&&!follow::outing::low(4,4));
 assert(!follow::outing::safe(true,20)&&!follow::outing::safe(false,9)&&follow::outing::safe(false,10));
 assert(follow::outing::rank(15,14,10,80)>follow::outing::rank(15,3,15,10));
 assert(follow::outing::rank(15,18,30,10)<0);
 puts("PASS: town safety, gear timer, supply and camp choice");
 autoGear::Value book1,book2,other;
 assert(autoGear::add(book1,1553,9)&&autoGear::add(book2,1554,9));
 assert(!autoGear::add(other,1554,7)&&!autoGear::add(other,1554,8));
 assert(autoGear::add(book2,15057,9)&&autoGear::add(book2,22107,9));
 assert(book2.attack==gearEffects[1554].value+gearEffects[15057].value);
 assert(autoGear::improves(book2,book1)&&!autoGear::improves(book1,book2));
 assert(!autoGear::improves(book1,book1)&&!autoGear::add(other,999999,9));
 puts("PASS: equipment preference and upgrades");
 assert(growth::eligible(16,11816,11816,17));
 assert(!growth::eligible(16,11815,11816,17));
 assert(!growth::eligible(17,20000,14892,17));
 assert(!growth::eligible(16,0,0,99));
 assert(!growth::eligible(99,20000,1,99));
 puts("PASS: level threshold and cap");
 {
  SGoodsGet_Get header;header.lReturn=1;header.lGoodsNum=1;
  SGoodsGet_GetSet item;item.lNum=1;item.lGoodsID=102;
  char buf[sizeof header+sizeof item];
  memcpy(buf,&header,sizeof header);
  for(int i=0;i<3;i++){
   item.lContainerID=life::containerIds[i];memcpy(buf+sizeof header,&item,sizeof item);
   assert(!life::acceptBag(i,buf,sizeof buf-1));
   assert(!life::acceptBag((i+1)%3,buf,sizeof buf));
   assert(life::acceptBag(i,buf,sizeof buf));
  }
  assert(!life::acceptBag(3,buf,sizeof buf));
  puts("PASS: all three inventory containers, incorrect and short records");
 }
 {
  auto first=roster.front().get();
  for(int i=2;i<=24;i++){
   assert(add(roster,nullptr,i,19630+i,5688+i));
   Bind nested(roster.back().get());prepareRole();
   assert(actorState().args.nActorDBID==19630+i&&actorState().args.nUserDBID==5688+i);
   assert(actorState().args.pConnectSink!=&first->session&&actorState().args.pData!=&first->role.data);
   follow::combat::battle().focus=i;
  }
  assert(add(roster,nullptr,500,30000,8000));
  assert(currentBot==first&&!first->focus&&!strcmp(roster.back()->botName,"PlayerBot500"));
  assert(!add(roster,nullptr,500,30001,8001)&&!add(roster,nullptr,501,30000,8001)&&!add(roster,nullptr,501,30001,8000));
  for(int i=2;i<=24;i++){
   auto p=roster[i-1].get();assert(p->focus==i&&p->session.owner==p&&p->sink.owner==p&&p->listener.owner==p);
  }
  printf("PASS: 25 dynamic instances, sparse ID, isolated callbacks, %u bytes each\n",sizeof(Instance));
 }
 SActorLogin_Get db{};db.lReturn=1;strcpy(db.szName,"PlayerBot");db.lCampID=1;db.lCurMapID=worldState().mapId;db.lExploitLevel=15;db.lGMPurview=0;
 db.lCampID=0;db.lCurMapID=23;assert(life::valid(db));db.lCampID=2;assert(!life::valid(db));
 db.lCampID=1;db.lCurMapID=25;assert(gates::training(12,true)==23&&gates::training(17,true)==99);
 assert(life::valid(db));db.lGMPurview=1;assert(!life::valid(db));db.lGMPurview=0;
 db.lCurMapID=2048;assert(!life::valid(db));db.lCurMapID=worldState().mapId;db.szName[0]=0;assert(!life::valid(db));
 using namespace follow::supply;
 assert(below(49,100,50)&&!below(50,100,50)&&!below(0,0,50));
 assert(saving(29,100,false)&&!saving(30,100,false));
 assert(saving(49,100,true)&&!saving(50,100,true));
 puts("PASS: supply thresholds and hysteresis");
 POINTS p[]={{1,1},{1,2},{1,3},{2,3},{3,3},{4,3},{4,2},{4,1},{5,1},{6,1},{7,1}};
 follow::Route r{};
 assert(follow::segment(p[0],p[10],p,11,3,r)&&r.count==7&&follow::same(r.points[6],p[6]));
 assert(!follow::segment(p[0],p[3],p,4,3,r));
 assert(!follow::segment(p[0],p[9],p,11,3,r));
 assert(follow::segment(p[0],p[4],p,5,3,r)&&r.count==2&&follow::same(r.points[1],p[1]));
 puts("PASS: detour, segment cap, stopping gap, incomplete route");
 follow::movement().home={189,346};
 follow::Recovery trip{};
 trip.died({181,341});trip.died({138,322});
 assert(!trip.arrived({138,322})&&trip.arrived({182,342}));
 trip.dead=false;trip.walking=true;trip.died({157,327});
 assert(follow::same(trip.goal,{181,341}));
 trip.goal={165,346};assert(!trip.arrived({164,346}));
 puts("PASS: remember hunting tile, repeat death on return, home boundary");
 using follow::combat::allowed;
 assert(towns::offers(10,11023,false)&&!towns::offers(10,11023,true)&&towns::offers(98,11265,true));
 assert(allowed(enNPCType_Camp,2,10,0,801015)&&!allowed(enNPCType_Camp,2,10,0,11265)&&!allowed(enNPCType_Camp,1,10,0,801015));
 assert(allowed(enNPCType_wild,2,1,24));
 for(int i=1;i<enNPCType_Max;i++)if(i!=enNPCType_wild)assert(!allowed(i,2,1,1));
 assert(!allowed(enNPCType_wild,1,1,1)&&!allowed(enNPCType_wild,2,0,1)&&!allowed(enNPCType_wild,2,1,25));
 follow::combat::battle().focus=123;follow::combat::abandon(100);
 assert(!follow::combat::battle().focus&&follow::combat::avoid(123,12099)&&!follow::combat::avoid(123,12100));
 puts("PASS: wild only, home radius, stale target and retry");
 assert(!follow::combat::due(1099,100,1000)&&follow::combat::due(1100,100,1000));
 assert(follow::combat::due(50,0xfffffff0u,66));
 using namespace follow::combat;
 POINTS origin{100,100};
 POINTS neighbors[]={{99,101},{100,101},{101,101},{101,100},{101,99},{100,99},{99,99},{99,100}};
 for(int i=0;i<8;++i)assert(direction(origin,neighbors[i])==i);
 assert(direction(origin,origin)==-1);
 puts("PASS: eight facing directions and same tile");
 assert(!strcmp(loadout::keys,"1234QWER"));
 const BYTE expected[]={8,9,10,11,52,53,54,55};
 for(unsigned i=0;i<8;i++){
  loadout::loadState().skills[i]={expected[i],loadout::loadState().ranks[i],1,0,0};
  assert(indexAt(0,i)==i&&indexAt(i,8)==i);
 }
 assert(indexAt(7,1)==0&&indexAt(6,3)==1);
 assert(toggle({91,1,4,2,0})&&!toggle({74,1,1,0,0}));
 assert(aimOf({91,1,1,0,1})==Self&&aimOf({92,1,1,1,0})==Ground);
 assert(aimOf({93,1,1,0,0})==Enemy&&aimOf({94,1,1,2,0})==Self);
 puts("PASS: 1234QWER, wrap, types and targeting");
 assert(loadout::basicAttack==3&&_countof(loadout::items)==15);
 for(auto item:loadout::items){
  assert(item.slot!=11);
  if(item.slot==6)assert(item.id==1000);
 }
 social::Inbox box;
 STeamInviteRequest party;
 party.nCmd=TR_INVITE;party.dwInviteeId=currentBot->botId;party.dwInvitorId=social::testId;
 strcpy(party.szInvitorName,"test");
 SRelationReq req;req.head.sSubCmdId=eRELATION_ADD_Req;req.head.lActorID=currentBot->botId;
 req.lType=FG_FRIEND;req.lRelationID=social::testId;strcpy(req.szRelationName,"test");
 char packet[256]{};
 auto deliver=[&](WORD root,void* data,int len){
  memcpy(packet,&root,2);memcpy(packet+2,data,len);box.receive(packet,len+2,500);
 };
 deliver(CMD_ROOT_TEAM,&party,sizeof party-1);
 deliver(CMD_ROOT_RELATION,&req,sizeof req-1);
 party.dwInvitorId++;req.lRelationID++;
 deliver(CMD_ROOT_TEAM,&party,sizeof party);deliver(CMD_ROOT_RELATION,&req,sizeof req);
 party.dwInvitorId--;req.lRelationID--;party.dwInviteeId++;req.head.lActorID++;
 deliver(CMD_ROOT_TEAM,&party,sizeof party);deliver(CMD_ROOT_RELATION,&req,sizeof req);
 party.dwInviteeId--;req.head.lActorID--;party.szInvitorName[0]='x';req.szRelationName[0]='x';
 deliver(CMD_ROOT_TEAM,&party,sizeof party);deliver(CMD_ROOT_RELATION,&req,sizeof req);
 assert(!box.party&&!box.friendship);
 party.szInvitorName[0]='t';req.szRelationName[0]='t';
 deliver(CMD_ROOT_TEAM,&party,sizeof party);deliver(CMD_ROOT_RELATION,&req,sizeof req);
 assert(box.party==500&&box.friendship==500);
 puts("PASS: friend and team allowlist, destination and size");
 SConsortiaAddCorpsReq recruitment;
 recruitment.head.sSubCmdId=em_eConsortia_CorpsAdd_Req;recruitment.head.lActorID=currentBot->botId;
 recruitment.lConsortiaID=123;strcpy(recruitment.szCdaName,"test2");
 deliver(CMD_ROOT_CONSORTIA,&recruitment,sizeof recruitment);
 assert(!box.guild);
 strcpy(recruitment.szCdaName,"test");recruitment.head.lActorID++;
 deliver(CMD_ROOT_CONSORTIA,&recruitment,sizeof recruitment);
 recruitment.head.lActorID--;deliver(CMD_ROOT_CONSORTIA,&recruitment,sizeof recruitment-1);
 assert(!box.guild);
 deliver(CMD_ROOT_CONSORTIA,&recruitment,sizeof recruitment);
 assert(box.guild==500&&box.clan==123);
 puts("PASS: guild invitation sender, recipient, size and clan");
 prepareRole();
 struct FakeList {
  bool id,user,name;
  bool GetActorByActorID(int){return id;}
  bool GetActorByUserID(int){return user;}
  bool GetActor(const char*){return name;}
 };
 for(int mask=0;mask<8;mask++){
  FakeList list{bool(mask&1),bool(mask&2),bool(mask&4)};
  assert(available(&list,currentBot->botId,currentBot->botUserId,"PlayerBot")==(mask==0));
 }
 assert(actorState().args.nUserDBID==5689&&actorState().args.nActorDBID==19631);
 puts("PASS: registered pair and all seven duplicate-key combinations");
 assert(actorState().args.pConnectSink==&actorState().session && actorState().session.GetSocketID()==INVALID_SOCKET);
 assert(actorState().session.GetConnectSinkState()==enConnState_Running);
 for(auto &b:inventory().bags)assert(b.data.lReturn==1);
 assert(inventory().bags[1].data.lGoodsNum==0 && inventory().bags[2].data.lGoodsNum==0);
 assert(loadout::checkItems((BYTE*)inventory().bags[0].reserved,inventory().bags[0].data.lGoodsNum-3));
 SGoodsGet_GetSet mat;memcpy(&mat,inventory().bags[0].reserved+_countof(loadout::items)*sizeof(mat),sizeof(mat));
 for(auto b:{supplies().red,supplies().blue}){
  SGoodsGet_GetSet g;memcpy(&g,inventory().bags[0].reserved+(_countof(loadout::items)+b.pos)*sizeof(g),sizeof(g));
  assert(g.lGoodsID==b.id&&g.lNum==10&&g.lPlace==BAGS_SIZE_MAX+b.pos);
 }
 assert(mat.lGoodsID==80249&&mat.lNum==10&&mat.lPlace==20);
 assert(actorState().role.data.lExploitLevel==15 && loadout::checkSkills(actorState().role.data.BattSkillBuffer));
 puts("PASS: level 15, 15 magic gear slots, dual heroes, eight ranks");
 assert(actorState().args.nActorDBID==currentBot->botId && actorState().args.nActorDBID!=19630);
 assert(actorState().args.pData && actorState().args.pEquip_Packet && actorState().args.pArray_Bags1_2 && actorState().args.pArray_Bags3_4);
 assert(actorState().args.pData->lCurMapID==25 && actorState().args.pData->lCurMapLocX==140 && actorState().args.pData->lCurMapLocY==310);
 assert(!strcmp(actorState().args.pData->szName,"PlayerBot") && actorState().args.pData->lCurHP>0);
 actorState().session.OnMessage(enConnSink_Save,nullptr,0);
 assert(actorState().session.SendData("x",1));
 actorState().session.OnMessage(enConnSink_UserLogout,nullptr,0);
 assert(!actorState().session.SendData("x",1));
 puts("PASS: local role inputs and sink only");
}
