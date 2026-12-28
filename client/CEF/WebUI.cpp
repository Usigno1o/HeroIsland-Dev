#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <intrin.h>
typedef BOOL (__cdecl *Factory)(void*,void**);
static HMODULE legacy;
static bool started;
struct Event {unsigned msg,w,l;};
#include "Player.h"
struct Shared {
 volatile LONG visible,frame,read,write,heartbeat,paints,events,focus;
 Event queue[256]; volatile int width,height;
 WORD image[2][1320][454]; volatile LONG cursor,session,travel,result; PlayerSnapshot player; volatile LONG mask,query,reply; char payload[128];
 volatile LONG pushReady,toastTick;char push[96];
 volatile LONG watch,bossReady;char bossUpdate[128];
};
static Shared* page;
static HANDLE mapping;
static void CreateBuffer(WCHAR* digits){
 WCHAR name[70];lstrcpyW(name,L"Local\\IslandCefView_");
 lstrcatW(name,digits);
 mapping=CreateFileMappingW(INVALID_HANDLE_VALUE,NULL,PAGE_READWRITE,0,sizeof(Shared),name);
 if(!mapping||GetLastError()==ERROR_ALREADY_EXISTS)return;
 page=(Shared*)MapViewOfFile(mapping,FILE_MAP_ALL_ACCESS,0,0,sizeof(Shared));
}
static void StartPanel(WCHAR* path,int prefix){
 if(started)return;
 lstrcpyW(path+prefix,L"Data\\WebUI\\SkyRpc.exe");
 WCHAR cmd[MAX_PATH+50];
 lstrcpyW(cmd,L"\"");lstrcatW(cmd,path);lstrcatW(cmd,L"\" native ");
 WCHAR digits[12];int i=11;digits[i]=0;
 DWORD pid=GetCurrentProcessId();
 do{digits[--i]=(WCHAR)('0'+pid%10);pid/=10;}while(pid);
 lstrcatW(cmd,digits+i);CreateBuffer(digits+i);if(!page)return;
 STARTUPINFOW si; for(unsigned k=0;k<sizeof(si);k++)((volatile BYTE*)&si)[k]=0;si.cb=sizeof(si);
 PROCESS_INFORMATION pi;
 if(CreateProcessW(path,cmd,NULL,NULL,FALSE,0,NULL,NULL,&si,&pi)){
   started=true;CloseHandle(pi.hThread);CloseHandle(pi.hProcess);
 }
}
extern "C" BOOL __cdecl CreateSoSo(void* client,void** out){
 WCHAR path[MAX_PATH];
 DWORD n=GetModuleFileNameW(NULL,path,MAX_PATH);
 if(!n||n>=MAX_PATH)return FALSE;
 while(n&&path[n-1]!=L'\\')--n;
 if(!n||n+25>=MAX_PATH)return FALSE;
 lstrcpyW(path+n,L"SoSo.dll");
 if(!legacy)legacy=LoadLibraryW(path);
 if(!legacy)return FALSE;
 Factory create=(Factory)GetProcAddress(legacy,"CreateSoSo");
 if(!create||!create(client,out)||!out||!*out)return FALSE;
 BYTE* exe=(BYTE*)GetModuleHandleW(NULL);
 IMAGE_NT_HEADERS* nt=(IMAGE_NT_HEADERS*)(exe+((IMAGE_DOS_HEADER*)exe)->e_lfanew);
 if(nt->FileHeader.TimeDateStamp==0x50066f5b&&nt->OptionalHeader.SizeOfImage==0x192000)globals=client;
 StartPanel(path,n);
 return TRUE;
}


typedef int (__thiscall *SizeFn)(void*);
typedef WORD* (__thiscall *RowFn)(void*,int);
#include "Multi.inc"
