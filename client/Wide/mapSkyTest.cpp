#include "mapSky.cpp"
extern "C" __declspec(dllimport) void* __stdcall LoadLibraryA(const char*);
extern "C" __declspec(dllimport) void* __stdcall GetProcAddress(void*,const char*);
extern "C" __declspec(dllimport) void __stdcall ExitProcess(unsigned);
typedef int (__cdecl *Factory)(void*,void**);
typedef int (__thiscall *Create)(void*,int,int);
typedef void* (__thiscall *Select)(void*,void*);
typedef int (__fastcall *Draw)(void*,void*,int,int,int,int,void*,int,int,int);
int test(int w,int h,Draw draw){
 void* dll=LoadLibraryA("Canvas.dll"); if(!dll)return 1;
 void *c=0,*bmp=0,*bg=0;
 if(!((Factory)GetProcAddress(dll,"CreateICanvas"))(0,&c))return 2;
 Factory make=(Factory)GetProcAddress(dll,"CreateIBitmap");
 if(!make(0,&bmp)||!make(0,&bg))return 3;
 if(!((Create)(*(void***)bmp)[2])(bmp,w,h)||!((Create)(*(void***)bg)[2])(bg,1000,700))return 4;
 void** v=*(void***)c;
 ((Select)v[39])(c,bmp);
 ((void (__thiscall *)(void*))v[51])(c); Row row=(Row)v[21],source=(Row)(*(void***)bg)[21];
 for(int j=0;j<700;j++){
  Pixel* p=source(bg,j);
  for(int i=0;i<1000;i++)p[i]=(i+1000*j)&0x7fff;
 }
 for(int y=0;y<h;y++){
  Pixel* p=row(c,y);
  for(int x=0;x<w;x++)p[x]=0xffe0;
 }
 for(int y=0;y<h;y+=117)for(int x=0;x<w;x+=171)
  draw(c,0,x,y,w-x<171?w-x:171,h-y<117?h-y:117,bg,x,y,0);
 for(int y=0;y<h;y++){
  Pixel* p=row(c,y);
  for(int x=0;x<w;x++)if(p[x]!=(((x<1000?x:1999-x)+1000*(y<700?y:1399-y))&0x7fff))return x<1000&&y<700?(int)(p[x]+65536*(1+x+y*w)):7;
 }
 return 0;
}
extern "C" __declspec(dllimport) char* __stdcall LoadLibraryExA(const char*,void*,unsigned);
extern "C" void entry(){
 char* a=LoadLibraryExA("../../build/Notebook/MapView.dll",0,1);
 char* b=LoadLibraryExA("../../build/Wide2/MapView.dll",0,1);
 if(!a||!b)ExitProcess(11);
 int r=test(1280,800,(Draw)(a+0x2f447));
 ExitProcess(r?r:test(1600,900,(Draw)(b+0x2f447)));
}
