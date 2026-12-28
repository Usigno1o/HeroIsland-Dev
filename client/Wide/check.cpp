#include "backdrop.cpp"
extern "C" __declspec(dllimport) void* __stdcall LoadLibraryA(const char*);
extern "C" __declspec(dllimport) void* __stdcall GetProcAddress(void*,const char*);
extern "C" __declspec(dllimport) void __stdcall ExitProcess(unsigned);
typedef int (__cdecl *Factory)(void*,void**);
typedef int (__thiscall *Create)(void*,int,int);
typedef void* (__thiscall *Select)(void*,void*);
int test(int w,int h){
 void* dll=LoadLibraryA("Canvas.dll"); if(!dll)return 1;
 void *c=0,*bmp=0;
 if(!((Factory)GetProcAddress(dll,"CreateICanvas"))(0,&c))return 2;
 if(!((Factory)GetProcAddress(dll,"CreateIBitmap"))(0,&bmp))return 3;
 if(!((Create)(*(void***)bmp)[2])(bmp,w,h))return 4;
 void** v=*(void***)c;
 ((Select)v[39])(c,bmp);
 Row row=(Row)v[21];
 int win[15];int l=win[9]=(w-1000)/2,t=win[10]=(h-700)/2;
 win[11]=w-l;win[12]=h-t;
 for(int id=45;id<=75;++id){
  win[14]=id;
  for(int y=0;y<h;y++){
   Pixel* p=row(c,y);if(!p)return 5;
   for(int x=0;x<w;x++)p[x]=0xabcd;
  }
  backdrop(win,c);
  for(int y=0;y<h;y++){
   Pixel* p=row(c,y);
   for(int x=0;x<w;x++){
    bool paint=(id==45||id==50||id==51||id==73||id==74)&&(x<l||x>=w-l||y<t||y>=h-t);
    if(paint!=(p[x]!=0xabcd))return id;
   }
  }
 }
 return 0;
}
extern "C" void entry(){int r=test(1280,800);ExitProcess(r?r:test(1600,900));}
