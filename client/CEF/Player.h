// x86 test client only. Match ActorInfo and MiniMap's read-only interface calls.
struct PlayerSnapshot {
 volatile LONG seq;
 LONG session,tick,level,hp,maxHp,mapId,tileX,tileY,x,y;
 char name[64],mapName[64];
};
static_assert(sizeof(PlayerSnapshot)==172,"shared player layout");
static void* globals;
typedef void* (__thiscall *Service)(void*);
typedef const char* (__thiscall *Name)(void*);
typedef int (__thiscall *Property)(void*,int);
typedef int (__thiscall *StaticMap)(void*);
typedef BYTE* (__thiscall *MapInfo)(void*,int);
typedef void (__thiscall *Location)(void*,POINTS*);
typedef void (__thiscall *Project)(void*,const POINT*,POINT*);
static void** methodsOf(void* p){return *(void***)p;}
static void CopyLabel(volatile char* dest,const char* src){
 int i=0;
 if(src)while(i<63&&src[i]){dest[i]=src[i];++i;}
 while(i<64)dest[i++]=0;
}
static bool ReadPlayer(PlayerSnapshot& s){
 if(!globals)return false;
 void** g=methodsOf(globals);
 void* actor=((Service)g[2])(globals);
 if(!actor)return false;
 void* world=((Service)g[13])(globals);
 void* view=((Service)g[7])(globals);
 void* config=((Service)g[16])(globals);
 if(!actor||!world||!view||!config)return false;
 void** a=methodsOf(actor);
 Property prop=(Property)a[25];
 s.maxHp=prop(actor,3);s.hp=prop(actor,2);s.level=prop(actor,179);
 if(s.maxHp<=0||s.level<=0)return false;
 CopyLabel(s.name,((Name)a[3])(actor));
 s.mapId=((StaticMap)methodsOf(world)[2])(world);
 if(s.mapId<=0)return false;
 BYTE* info=((MapInfo)methodsOf(config)[1])(config,s.mapId);
 if(!info||s.mapId<=0)return false;
 CopyLabel(s.mapName,(char*)info+4);
 // The original x86 GetLoc returns POINTS via a hidden output pointer.
 POINTS tile;
 ((Location)a[5])(actor,&tile);
 s.tileX=tile.x;s.tileY=tile.y;
 POINT loc={tile.x,tile.y},center;
 ((Project)methodsOf(view)[23])(view,&loc,&center);
 s.x=(center.x-*(LONG*)(info+0x228))>>6;
 s.y=(center.y-*(LONG*)(info+0x22c))>>5;
 return s.name[0]!=0;
}
static void SamplePlayer(PlayerSnapshot& s,LONG session){
 DWORD now=GetTickCount();
 static DWORD last;
 static LONG previous;
 if(session<=0||(session==previous&&now-last<250))return;
 previous=session;last=now;
 InterlockedIncrement(&s.seq);
 s.session=ReadPlayer(s)?session:0;
 s.tick=now;
 InterlockedIncrement(&s.seq);
}

