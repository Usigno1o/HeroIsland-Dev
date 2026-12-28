#include <vector>
#include <algorithm>
#include <memory>
#include <winsock2.h>
#include <windows.h>
#include <cstdio>
#include <ctime>
#include <cstddef>
#include "IConnectSink.h"
#include "IThingFactory.h"
#include "DBStruct.h"
#include "IThing.h"
#include "IActor.h"
struct ExportBack;
#include "IGameWorld.h"
#include "IServerGlobal.h"
#include "IInteractServer.h"
#include "IPlugin.h"
#include "IEmailPlugin.h"
#include "DEmailDef.h"
#include "ITimeAxis.h"
#include "IResourceMgr.h"


#include "ICreature.h"
#include "IAIModule.h"
#include "DSkillGlobal.h"
#include "IMapContainer.h"
// Read-only ABI prefix of Common/MapItem.h. The VC6 template library is incompatible with MSVC.
class CMapItem {
 public:
 virtual int OnCommand(DWORD,DWORD,DWORD)=0;
 virtual DWORD GetType()const=0;
 virtual DWORD GetClassID()const=0;
 virtual DWORD GetLayerValue()=0;
 virtual DWORD GetItemData()const=0;
};
struct SNAP_ITEM {POINT ptTile; CMapItem* pItem;};
static_assert(sizeof(SNAP_ITEM)==12,"snapshot layout");
#include "DMsgSubAction.h"
#include "IContainerHolder.h"
#include "IContainerServer.h"
#include "DMsgFormat.h"
#include "ISkillServer.h"
#include "IColdPart.h"
#include "IStatusServer.h"

#include "ICenterClient.h"
#include "IMessageDispatch.h"
#include "DMsgKeyCenterServer.h"
#include "DMsgKeyRoot.h"
#include "IEvent.h"
#include "RelationDef.h"
#include "TeamDef.h"
#include "ChatDef.h"
#include "ConsortiaDef.h"
#include "IConsortia.h"
#include "IVestibule.h"
#include "DEventContext.h"
#define _SILENCE_STDEXT_HASH_DEPRECATION_WARNINGS
#include "IStoreKit.h"
#include "IOss.h"
#include "IPetServer.h"
#include "IPetCapsule.h"
#include "IBox.h"
#include "build/DHouseMsgDef.h"
#include "IConfigDataCenter.h"
#include "IMonster.h"
#include "IEquipment.h"
#include "DContainer.h"
#include "DMsgKeyMain.h"
struct GearEffect {int key,value;};
constexpr GearEffect gearEffects[]={
#include "build/gear-effects.inc"
};

#include "Monitor.h"
#include "Timings.h"
#include "BotLog.h"
#include "NativeSkills.h"
#include "TownRoute.h"
#include "IChunnel.h"
#include "IScriptEngine.h"
namespace towns {
struct Shop {int map,id;bool potions;};
constexpr Shop list[]={
#include "build/town.inc"
};
bool offers(int map,int id,bool needPotions){
 for(auto &s:list)if(s.map==map&&s.id==id)return !needPotions||s.potions;
 return false;
}
}
namespace gates {
struct Edge {int from,to;POINTS door,landing;};
// Ordinary maps. Recheck against the live chunnel before use.
constexpr Edge edges[]={
 {25,10,{386,175},{96,274}}, {10,25,{85,275},{377,178}},
 {2,91,{269,173},{127,60}}, {91,2,{127,52},{279,173}},
 {25,2,{120,349},{228,132}}, {2,25,{228,121},{128,342}}
};
bool field(int id){return id==25||id==10||id==98||id==9||id==23||id==99;}
int training(int level,bool red=false){return red?(level>=16?99:level>=11?23:9):(level>=16?98:level>=11?10:25);}
bool allowed(int id){return field(id)||id==2||id==91;}
const Edge* next(int from,int dest){
 if(!allowed(from)||!allowed(dest)||from==dest)return nullptr;
 for(auto& e:edges)if(e.from==from&&e.to==dest)return &e;
 return nullptr;
}
}
namespace {
struct Admission {
 std::vector<int> pending;
 bool used=false;
 void nextTick(){used=false;}
 bool take(int id){
  if(id<1||id>999999)return false;
  bool found=false;
  for(int n:pending)if(n==id){found=true;break;}
  if(!found)pending.push_back(id);
  if(used||pending.front()!=id)return false;
  used=true;pending.erase(pending.begin());return true;
 }
} admission,loginRequests;

// Timer only. Initialization, DB callbacks and mutable camps stay uncached.
namespace controls {
 struct Name {char text[MAX_PATH];};
 std::vector<Name> names;
 bool valid=false;
 void scan(){
  valid=false; names.clear();
  WIN32_FIND_DATAA info;
  HANDLE h=FindFirstFileExA("PlayerBot*",FindExInfoBasic,&info,FindExSearchNameMatch,nullptr,0);
  if(h==INVALID_HANDLE_VALUE)return;
  try{
   do{
    Name n{};strcpy_s(n.text,info.cFileName);names.push_back(n);
   }while(FindNextFileA(h,&info));
   valid=GetLastError()==ERROR_NO_MORE_FILES;
   std::sort(names.begin(),names.end(),[](const Name& a,const Name& b){return _stricmp(a.text,b.text)<0;});
  }catch(...){valid=false;}
  FindClose(h);
 }
 DWORD attributes(const char* name){
  if(!valid)return GetFileAttributesA(name);
  auto i=std::lower_bound(names.begin(),names.end(),name,[](const Name& a,const char* b){return _stricmp(a.text,b)<0;});
  return i!=names.end()&&!_stricmp(i->text,name)?FILE_ATTRIBUTE_NORMAL:INVALID_FILE_ATTRIBUTES;
 }
}
struct Identity {
 int slotNumber,botId,botUserId;
 char botName[19];
 IServerGlobal *host;
 botlog::Buffer log;
 #include "Paths.inc"
};
// Engine callbacks may reenter another bot synchronously, or arrive on a DB thread.
thread_local Identity* currentBot=nullptr;
struct Bind {
 Identity* previous;
 explicit Bind(Identity* p):previous(currentBot){currentBot=p;}
 ~Bind(){currentBot=previous;}
};
template<class T>T& part();
bool knownBot(int id);
#include "Slot.inc"
#include "InstanceTypes.inc"

using Roster=std::vector<std::unique_ptr<Instance>>;
Roster roster;
void deliverWhisper(DWORD id,DWORD token,const char* text,int n){
 if(!token||n<1||n>156)return;
 for(int i=0;i<n;i++)if(BYTE(text[i])<32)return;
 for(auto& x:roster)if(DWORD(x->botId)==id){
  Bind bind(x.get());auto& r=social::socialState().whisper;
  if(r.token==token&&r.sender&&!r.answer[0]){memcpy(r.answer,text,n);r.answer[n]=0;}
  return;
 }
}
bool knownBot(int id){for(auto& bot:roster)if(bot->botId==id)return true;return false;}
bool add(Roster& list,IServerGlobal* host,int slot,int actor,int user){
 if(slot<1||slot>999999||actor<=19630||user<=0)return false;
 for(auto& x:list)if(x->slotNumber==slot||x->botId==actor||x->botUserId==user)return false;
 std::unique_ptr<Instance> p(new Instance());
 p->slotNumber=slot;p->botId=actor;p->botUserId=user;p->host=host;
 if(slot==1)strcpy_s(p->botName,"PlayerBot");else sprintf_s(p->botName,"PlayerBot%d",slot);
 p->paths();
 p->session.owner=p.get();p->sink.owner=p.get();p->listener.owner=p.get();
 list.push_back(std::move(p));return true;
}
bool readRoster(IServerGlobal* host){
 FILE* f=fopen("PlayerBot.roster","r");
 if(!f)return false;
 Roster next;
 char line[100];bool ok=true;
 try{
  while(fgets(line,sizeof line,f)){
   int slot,actor,user;char extra;
   if(sscanf(line,"%6d %10d %10d %c",&slot,&actor,&user,&extra)!=3||
      (!next.empty()&&slot<=next.back()->slotNumber)||!add(next,host,slot,actor,user)){ok=false;break;}
  }
 }catch(...){ok=false;}
 if(ferror(f))ok=false;
 fclose(f);
 if(!ok||next.empty()||next.front()->slotNumber!=1)return false;
 try{admission.pending.reserve(next.size());loginRequests.pending.reserve(next.size());timing::resize(next.size());telemetry::resize(next.size());}catch(...){return false;}
 roster.swap(next);return true;
}
UINT_PTR timer;
struct Clock final: ITimerSink { void OnTimer(DWORD id) override {
 if(!timer||timer!=id||roster.empty())return;
 auto begin=timing::begin(int(roster.size()));
 admission.nextTick();
 loginRequests.nextTick();
 {timing::Scope files(timing::Files);controls::scan();}
 {timing::Scope log(timing::Log);botlog::refresh();}
 for(auto& entry:roster){Bind bind(entry.get());++timing::slot;timing::Scope scope(timing::Slot);step();}
 timing::slot=0;
 {timing::Scope scope(timing::Monitor);telemetry::sample(roster,begin,[](Instance* p,telemetry::Row& r){Bind bind(p);snapshot(r);});}
 timing::finish(begin);
 }
} clockSink;
struct Plugin final:IPlugin{
 LPCSTR GetName() override{return "PlayerBot";}
 int GetID() override{return 18;}
 void Release() override{
  if(roster.empty())return;
  Bind bind(roster.front().get());
  if(timer)currentBot->host->GetTimeAxis()->KillTimer(timer,&clockSink);
  timer=0;telemetry::stop();record("released");
  for(auto& p:roster){p->log.flush(true);p->host=nullptr;}
  // Retain stable sink addresses through engine shutdown.
 }
} plugin;
}
extern "C" BOOL CreatePlugin(IServerGlobal *s,IPlugin **out){
 if(!s||!out||timer||!readRoster(s))return FALSE;
 Bind bind(roster.front().get());
 *out=&plugin;admission.pending.clear();admission.nextTick();
 loginRequests.pending.clear();loginRequests.nextTick();
 timer=1; if(!s->GetTimeAxis()||!s->GetTimeAxis()->SetTimer(timer,&clockSink,250,"PlayerBot"))timer=0;
 telemetry::onChat=deliverWhisper;
 if(timer)record("monitor loopback=%d",telemetry::start());
 record("instances=%u bytesEach=%u",unsigned(roster.size()),sizeof(Instance));
 record("ready timer=%u",timer);currentBot->log.flush();
 return timer!=0;
}
