typedef unsigned short Pixel;
typedef int (__thiscall *Size)(void*);
typedef Pixel* (__thiscall *Row)(void*,int);
extern "C" void __fastcall backdrop(int* wnd,void* canvas){
 int id=wnd[14];
 if(id!=45 && id!=50 && id!=51 && id!=73 && id!=74)return;
 int l=wnd[9],t=wnd[10],r=wnd[11],b=wnd[12];
 if(!((l==140&&t==50)||(l==300&&t==100))||r!=l+1000||b!=t+700)return;
 void** v=*(void***)canvas;
 int w=((Size)v[4])(canvas),h=((Size)v[5])(canvas);
 if(w!=r+l||h!=b+t)return;
 Row row=(Row)v[21];
 for(int y=0;y<h;++y){
  Pixel* p=row(canvas,y);
  if(!p)return;
  int dy=y<t?t-y:y>=b?y-b+1:0;
  int a=y*256/h;
  int glow=163-a;if(glow<0)glow=-glow;
  glow=170-glow;
  unsigned seed=(y+3)*2654435761u;
  for(int x=0;x<w;++x){
   if(!dy && x==l)x=r;
   int dx=x<l?l-x:x>=r?x-r+1:0;
   int d=dx>dy?dx:dy;
   seed=seed*1664525u+1013904223u;
   int intensity=glow+((seed>>27)&15)-(dx>>2);
   if(intensity<0)intensity=0;
   int k=intensity>>4;
   Pixel color=((1+(k>>2))<<11)|((4+k*2)<<5)|(8+k);
   if((seed>>21)==0)color=0x9e3f;
   if(d<9)color=d==1?0xe60f:d==5?0x63b2:0x0886;
   p[x]=color;
  }
 }
}
