// Single timer thread. Exclusive time is charged to the innermost active scope.
namespace timing {
enum Part {Other,Slot,Session,Login,Logout,DbSubmit,Save,Growth,Companion,Loot,Sell,Gear,Supply,Schedule,Stall,Travel,Destination,TransitLua,Outing,Zone,Shop,Combat,Cast,Target,MonsterList,NativePath,TownPath,Move,Social,Log,Files,Monitor,Recovery,HeroTable,SkillTable,ActorCreate,LoginEvent,SkillLoad,SkillRelease,HeroLoad,HeroRelease,NativeSkills,Count};
struct Tick {
 DWORD magic,type,pid,frame,stamp,elapsed,cpuUs,slots,parts;

};
Tick packet{};
struct Values {DWORD us[Count];};
std::vector<Values> times;
std::vector<char> bytes;
void resize(size_t count){
 times.resize(count+1);bytes.resize(sizeof(Tick)+times.size()*sizeof(Values));
}
DWORD number;
ULONGLONG threadUs(){
 FILETIME c,e,k,u;
 if(!GetThreadTimes(GetCurrentThread(),&c,&e,&k,&u))return 0;
 ULARGE_INTEGER a{},b{};memcpy(&a,&k,8);memcpy(&b,&u,8);
 return (a.QuadPart+b.QuadPart)/10;
}
struct Meter {
 LONGLONG last;DWORD* bucket;
 void change(DWORD* next,LONGLONG at){
  if(bucket)*bucket+=DWORD(at-last);
  bucket=next;last=at;
 }
};
thread_local Meter meter{};
thread_local int slot=0;
struct Scope {
 DWORD* previous;
 explicit Scope(Part part):previous(meter.bucket){
  if(previous)meter.change(&times[slot].us[part],telemetry::clockUs());
 }
 ~Scope(){if(previous)meter.change(previous,telemetry::clockUs());}
};
template<class Func> auto measure(Part part,Func fn)->decltype(fn()){
 Scope guard(part);return fn();
}
ULONGLONG cpuStart;
LONGLONG begin(int count){
 packet={};memset(times.data(),0,times.size()*sizeof(Values));
 packet.magic=telemetry::signature;packet.type=4;packet.pid=GetCurrentProcessId();
 packet.frame=++number;packet.stamp=GetTickCount();packet.slots=count;packet.parts=Count;
 cpuStart=threadUs();slot=0;
 auto now=telemetry::clockUs();meter.change(&times[0].us[Other],now);return now;
}
void finish(LONGLONG start){
 auto end=telemetry::clockUs();meter.change(nullptr,end);
 packet.elapsed=DWORD(end-start);packet.cpuUs=DWORD(threadUs()-cpuStart);
 memcpy(bytes.data(),&packet,sizeof packet);
 memcpy(bytes.data()+sizeof packet,times.data(),times.size()*sizeof(Values));
 telemetry::publish(bytes,packet.type,packet.frame);
}
}
