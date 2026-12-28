static const char* TravelLink(int id){
 switch(id){
#include "Travel.inc"
 default:return NULL;
 }
}
#ifndef TRAVEL_TEST
// This build uses a 12-byte by-value string. Construct with InteractClient's
// allocator and transfer ownership to RequestUrl, which destroys its argument.
struct LinkString {DWORD storage[3];};
typedef void (__thiscall *InitLink)(LinkString*,const char*,const void*);
typedef void (__thiscall *OpenLink)(void*,LinkString);
static void* Interaction(){
 BYTE* base=(BYTE*)GetModuleHandleW(L"InteractClient.dll");
 if(!base)return NULL;
 IMAGE_NT_HEADERS* nt=(IMAGE_NT_HEADERS*)(base+((IMAGE_DOS_HEADER*)base)->e_lfanew);
 if(nt->FileHeader.TimeDateStamp!=0x4ffbf103||nt->OptionalHeader.SizeOfImage!=0x6c000||
    *(DWORD*)(base+0x19e0)!=0x6aec8b55||*(DWORD*)(base+0x3fb5d)!=0x55000cc2)return NULL;
 void* obj=*(void**)(base+0x628e4);
 void** vt=(void**)(base+0x52cd4);
 if(!obj||*(void***)obj!=vt||vt[2]!=base+0x3fafd)return NULL;
 return obj;
}
static bool SubmitTravel(const char* link){
 void* obj=Interaction();if(!obj||!link)return false;
 BYTE* base=(BYTE*)GetModuleHandleW(L"InteractClient.dll");
 void** vt=methodsOf(obj);
 LinkString arg;BYTE allocator=0;
 ((InitLink)(base+0x19e0))(&arg,link,&allocator);
 ((OpenLink)vt[2])(obj,arg);
 return true;
}
#endif
static DWORD clicked;
static LONG session,armed;
static void TravelTick(){
 DWORD now=GetTickCount();
 if(session!=page->session){
  session=page->session;armed=0;
 }
 LONG value=InterlockedExchange(&page->travel,0);
 if(!value||value<0||(value>>8)!=session)return;
 const char* link=TravelLink(value&255);
 bool allow=link&&session>0&&(value>>8)==session&&armed==session&&now-clicked<1500&&(page->mask&1);
 armed=0;
 LONG map=page->player.mapId;
 allow=allow&&(map==2||map==40||map==41||(map>=62&&map<=69));
 bool sent=allow&&SubmitTravel(link);
 if(sent){page->focus=0;page->mask&=~1;}
 InterlockedExchange(&page->result,sent?value:-value);
}

