#include <windows.h>
#include <cstdio>
#include <cstring>
int main(){
 auto h=LoadLibraryA("LuaLib.dll");
 if(!h)return 2;
 auto state=((void*(*)())GetProcAddress(h,"lua_open"))();
 auto load=(int(*)(void*,const char*,int,const char*))GetProcAddress(h,"luaL_loadbuffer");
 auto call=(int(*)(void*,int,int,int))GetProcAddress(h,"lua_pcall");
 auto file=(int(*)(void*,const char*))GetProcAddress(h,"luaL_loadfile");
 ((int(*)(void*))GetProcAddress(h,"luaopen_base"))(state);
 const char* test=R"(
function API_GetMapConfigID(id) return id end
function API_ActorGetPropNum() return 0 end
function API_GetActorCamp() return camp end
function API_GetActorPeerageLevel() return 1 end
function API_GetActorExpLevel() return level end
function API_ActorSendMsg() end
function LoopTaskBodyGuard_ChunnelVerdict_New() return 1 end
GLOBAL_CampName={[0]="X"}
GLOBAL_Exploit={[99]={PeerageDepict="99"},[1]={PeerageDepict="1"}}
camp=1
for i=1,99 do level=i assert(ChunnelVerdict(2,19630,25,2)==1) end
level=100 assert(ChunnelVerdict(2,19630,25,2)==0)
level=0 assert(ChunnelVerdict(2,19630,25,2)==0)
camp=0 level=88 assert(ChunnelVerdict(2,19630,25,2)==0)
)";
 if(file(state,"Scp/Lua/Other/ChunnelVerdict.lua")||call(state,0,0,0)||load(state,test,strlen(test),"gate")||call(state,0,0,0)){
 puts(((const char*(*)(void*,int))GetProcAddress(h,"lua_tostring"))(state,-1));return 1;}
 puts("PASS Sky City 1..99, rejected 0,100 and opposite camp");
}
