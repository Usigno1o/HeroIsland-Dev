#include <psapi.h>
#pragma comment(lib,"psapi.lib")
// Loopback-only observer. All socket operations are bounded and nonblocking.
#pragma comment(lib,"ws2_32.lib")
namespace telemetry {
SOCKET sock=INVALID_SOCKET;
constexpr DWORD signature=0x31494250,port=47286;
DWORD seq,lastSent,lastAck,frames,busy,maxBusy,lastTick,gap,scans,paths,errors,missed;
volatile LONG saves,acks;
struct Row {int slot,id,phase,map,x,y,hp,mp,level,state,target;};
struct Packet {
 DWORD magic,type,pid,serial,stamp,count,ticks,totalUs,peakUs,gapMs,searches,routes,saveCount,saveAck,failures,missing,ackSerial,cpuMs,rssKiB,privateKiB;

};
struct Ping {DWORD magic,type,pid,serial,nonce;};
static_assert(sizeof(Row)==44&&sizeof(Packet)==80&&sizeof(Ping)==20,"PBI1");
LARGE_INTEGER freq;
LONGLONG clockUs(){
 LARGE_INTEGER t;QueryPerformanceCounter(&t);
 return t.QuadPart/freq.QuadPart*1000000+(t.QuadPart%freq.QuadPart)*1000000/freq.QuadPart;
}
bool valid(const Ping& p,int n,DWORD pid,DWORD current,DWORD ack){
 return n==sizeof p&&p.magic==signature&&p.type==2&&p.pid==pid&&p.serial==current&&current!=ack&&p.nonce;
}
bool start(){
 QueryPerformanceFrequency(&freq);
 WSADATA d;
 if(WSAStartup(MAKEWORD(2,2),&d))return false;
 sock=socket(AF_INET,SOCK_DGRAM,IPPROTO_UDP);
 sockaddr_in local{};local.sin_family=AF_INET;local.sin_addr.s_addr=htonl(INADDR_LOOPBACK);
 sockaddr_in remote=local;remote.sin_port=htons(port);
 u_long on=1;
 if(sock==INVALID_SOCKET||bind(sock,(sockaddr*)&local,sizeof local)||connect(sock,(sockaddr*)&remote,sizeof remote)||ioctlsocket(sock,FIONBIO,&on)){
  if(sock!=INVALID_SOCKET)closesocket(sock);
  sock=INVALID_SOCKET;WSACleanup();return false;
 }
 return true;
}
void stop(){
 if(sock!=INVALID_SOCKET){closesocket(sock);sock=INVALID_SOCKET;WSACleanup();}
}
void (*onChat)(DWORD,DWORD,const char*,int)=nullptr;
void poll(){
 for(int i=0;i<4;i++){
  Ping p{};
  char bytes[256];
  int n=recv(sock,bytes,sizeof bytes,0);
  if(n>=int(sizeof p))memcpy(&p,bytes,sizeof p);
  if(n>20&&n<=176&&p.magic==signature&&p.type==7&&p.pid==GetCurrentProcessId()){
   if(onChat)onChat(p.serial,p.nonce,bytes+20,n-20);
   continue;
  }
  if(n==SOCKET_ERROR){if(WSAGetLastError()!=WSAEWOULDBLOCK)errors++;break;}
  if(!valid(p,n,GetCurrentProcessId(),seq,lastAck)){errors++;continue;}
  p.type=3;
  if(send(sock,(char*)&p,sizeof p,0)==sizeof p)lastAck=seq;
  else errors++;
 }
}

std::vector<Row> bots;
std::vector<char> snapshotBytes;
void resize(size_t count){
 bots.resize(count);snapshotBytes.resize(sizeof(Packet)+count*sizeof(Row));
}
// PBI1 remains unchanged for small rosters. Larger reports travel as bounded
// chunks over the existing loopback socket. No allocations in the tick loop.
struct Chunk {DWORD magic,type,pid,kind,serial,total,offset;char data[32768];};
void publish(std::vector<char>& bytes,DWORD kind,DWORD serial){
 if(sock==INVALID_SOCKET)return;
 int total=int(bytes.size());
 if(total<=65507){
  if(send(sock,bytes.data(),total,0)!=total)errors++;
  return;
 }
 static Chunk message;
 message.magic=signature;message.type=5;message.pid=GetCurrentProcessId();
 message.kind=kind;message.serial=serial;message.total=total;
 for(int off=0;off<total;off+=sizeof(message.data)){
  message.offset=off;
  int n=min(total-off,int(sizeof(message.data)));
  memcpy(message.data,bytes.data()+off,n);
  int len=offsetof(Chunk,data)+n;
  if(send(sock,(char*)&message,len,0)!=len){errors++;break;}
 }
}
template<class Slots,class Read> void sample(Slots& slots,LONGLONG begin,Read read){
 if(sock==INVALID_SOCKET)return;
 poll();
 DWORD now=GetTickCount();
 if(lastTick)gap=max(gap,now-lastTick);
 lastTick=now;
 Packet p{};
 bool due=!seq||now-lastSent>=1000;
 if(due)for(auto& s:slots){auto& row=bots[p.count++];row={};read(s.get(),row);}
 DWORD cost=DWORD(clockUs()-begin);
 frames++;busy+=cost;maxBusy=max(maxBusy,cost);
 if(!due)return;
 if(seq&&lastAck!=seq)missed++;
 p.magic=signature;p.type=1;p.pid=GetCurrentProcessId();p.serial=++seq;p.stamp=now;
 p.ticks=frames;p.totalUs=busy;p.peakUs=maxBusy;p.gapMs=gap;
 p.searches=scans;p.routes=paths;p.saveCount=saves;p.saveAck=acks;
 p.failures=errors;p.missing=missed;p.ackSerial=lastAck;
 FILETIME created,exited,kernel,user;
 if(GetProcessTimes(GetCurrentProcess(),&created,&exited,&kernel,&user)){
  ULARGE_INTEGER k{},u{};memcpy(&k,&kernel,8);memcpy(&u,&user,8);p.cpuMs=DWORD((k.QuadPart+u.QuadPart)/10000);
 }
 PROCESS_MEMORY_COUNTERS_EX mem{};mem.cb=sizeof mem;
 if(GetProcessMemoryInfo(GetCurrentProcess(),(PROCESS_MEMORY_COUNTERS*)&mem,sizeof mem)){
  p.rssKiB=mem.WorkingSetSize/1024;p.privateKiB=mem.PrivateUsage/1024;
 }
 memcpy(snapshotBytes.data(),&p,sizeof p);
 memcpy(snapshotBytes.data()+sizeof p,bots.data(),bots.size()*sizeof(Row));
 publish(snapshotBytes,p.type,p.serial);
 lastSent=now;frames=busy=maxBusy=gap=scans=paths=0;
}
}
