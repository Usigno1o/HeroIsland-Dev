static int lastX=-1,lastY=-1;
static bool hover,menu,active;
static int front,grab=-1,dx,dy;
struct WindowPos {int x,y;};
static WindowPos pos[2]={{650,91},{70,91}};
static_assert(sizeof(Shared)==40+256*12+4*1320*454+16+172+4+136+104+136,"SkyPanel layout");
#include "Travel.h"
#include "Rpc.h"
static void SendToPage(unsigned m,unsigned w,unsigned l){
 unsigned n=page->write&255,next=(n+1)&255;
 if(next==((unsigned)page->read&255))return;
 Event& e=page->queue[n];e.msg=m;e.w=w;e.l=l;
 InterlockedExchange(&page->write,next);
 InterlockedIncrement(&page->events);
}
static void Blur(){
 page->focus=0;SendToPage(WM_KILLFOCUS,0,0);
}
static void ClosePanel(int i){
 if(i)page->watch=0;
 if(!i){armed=0;Blur();}
 clickReady=false;page->mask&=~(1<<i);
 front=1-i;
}
static int Clamp(int n,int upper){return n<0?0:n>upper?upper:n;}
static void Blit(void* c,int slot,int x,int y,int sx,int sy,int width,int height){
 RowFn row=(RowFn)methodsOf(c)[21];
 for(int j=0;j<height;j++){
  WORD* dst=row(c,y+j);if(!dst)return;
  __movsw(dst+x,page->image[slot][sy+j]+sx,width);
 }
}
#include "Rim.inc"
enum {Dock=2,Menu=3,Consume=4,Content=5,BossButton=6};
static int Hit(int x,int y){

 if(menu&&(unsigned)(x-menuX)<156&&(unsigned)(y-menuY)<84)return Menu;
 for(int z=0;z<2;z++){
  int i=front^z;
  if((page->mask&(1<<i))&&(unsigned)(x-pos[i].x)<454&&(unsigned)(y-pos[i].y)<618)return i;
 }
 if((unsigned)(x-dockX)<22&&(unsigned)(y-dockY)<22)return Dock;
 return -1;
}
static unsigned Local(int i,int x,int y){
 if(i==Dock)return MAKELONG(x-dockX,1236+y-dockY);
 if(i==Menu)return MAKELONG(36+x-menuX,1236+y-menuY);
 return MAKELONG(x-pos[i].x,y-pos[i].y+618*i);
}
extern "C" int __cdecl SkyDispatch(unsigned m,unsigned w,unsigned l){
 if(!page)return 0;
 if(!page->visible||!page->frame||GetTickCount()-(DWORD)page->heartbeat>3000){
  active=menu=hover=false;grab=-1;armed=0;return 0;
 }
 if(m==WM_PAINT){
  void* c=(void*)w;if(!c)return 0;
  void** v=methodsOf(c);
  page->width=((SizeFn)v[4])(c);page->height=((SizeFn)v[5])(c);
  SamplePlayer(page->player,page->session);
  active=page->width==1280&&page->height==800&&page->player.session>0;
  RpcTick(active);
  if(!active){page->mask=page->focus=0;menu=hover=false;armed=0;grab=-1;return 0;}
  TravelTick();
  if(!(page->mask&(1<<front)))front=(page->mask&2)?1:0;
  int slot=page->frame&1;
  FinishRim(c);DrawDock(c,slot);
  for(int z=1;z>=0;z--){
   int i=front^z;
   if(page->mask&(1<<i))Blit(c,slot,pos[i].x,pos[i].y,0,i*618,454,618);
  }

  DWORD toast=page->toastTick;
  if(toast&&GetTickCount()-toast<5000)Blit(c,slot,(page->width-262)/2,114,192,1236,262,84);
  if(menu)Blit(c,slot,menuX,menuY,36,1236,156,84);
  InterlockedIncrement(&page->paints);return 0;
 }
 if(!active)return 0;
 if(m==WM_SETCURSOR){
  int i=Hit(lastX,lastY);
  if(grab==0||grab==1||i>=Dock)return 2;
  if(i<0)return 0;
  if(lastY-pos[i].y<(i?60:108))return 2;
  LONG icon=page->cursor;
  return (icon==1||icon==2||icon==7)?icon+1:1;
 }
 if(m==WM_KILLFOCUS||m==WM_CANCELMODE){grab=-1;armed=0;menu=false;Blur();return 0;}
 if(m>=WM_KEYFIRST&&m<=WM_KEYLAST){
  if(m==WM_KEYDOWN&&w==VK_ESCAPE&&(menu||page->mask)){
   if(!(l&(1u<<30))){if(menu)menu=false;else ClosePanel(front);if(grab>=0)grab=Consume;}
   return 1;
  }
  if((page->mask&1)&&page->focus&&(m==WM_CHAR||m==WM_KEYDOWN||m==WM_KEYUP)){SendToPage(m,w,l);return 1;}
  return 0;
 }
 if(m<WM_MOUSEFIRST||m>WM_MOUSEWHEEL)return 0;
 if(m!=WM_MOUSEWHEEL){lastX=(short)LOWORD(l);lastY=(short)HIWORD(l);}
 int x=lastX,y=lastY,i=Hit(x,y);
 bool press=m==WM_LBUTTONDOWN||m==WM_LBUTTONDBLCLK,up=m==WM_LBUTTONUP;
 if(grab>=0){
  if(grab<2){
   pos[grab].x=Clamp(x-dx,1280-454);
   pos[grab].y=Clamp(y-dy,800-618);
  }else if(grab==BossButton){
   bool hit=i==1&&SummonButton(x-pos[1].x,y-pos[1].y);
   if(up&&hit){clickReady=true;clickTick=GetTickCount();}
   SendToPage(m,w,hit?Local(1,x,y):MAKELONG(-1,-1));
  }else if(grab==Content){
   unsigned pt=Local(0,x,y);
   if(up&&i==0&&LOWORD(pt)>=325&&LOWORD(pt)<440&&HIWORD(pt)>=550&&HIWORD(pt)<610){armed=session;clicked=GetTickCount();}
   SendToPage(m,w,pt);
  }
  if(up)grab=-1;
  return 1;
 }
 if(press||m==WM_RBUTTONDOWN){
  armed=0;if(i!=0&&(page->mask&1))Blur();
  if(i!=Dock)menu=false;
 }
 if(i<0){
  if(hover){SendToPage(WM_MOUSELEAVE,0,0);hover=false;}
  return 0;
 }
 hover=true;
 if(press){
  grab=Consume;
  if(i==Dock){menu=!menu;return 1;}
  if(i==Menu){front=y<menuY+42?0:1;page->mask|=1<<front;return 1;}
  front=i;dx=x-pos[i].x;dy=y-pos[i].y;
  if(dx>=404&&dx<446&&dy>=8&&dy<50){ClosePanel(i);return 1;}
  if(dy<(i?60:108)){grab=i;return 1;}
  if(i&&!SummonButton(dx,dy))return 1;
  grab=i?BossButton:Content;
 }
 if(press||m==WM_MOUSEMOVE||m==WM_MOUSEWHEEL)SendToPage(m,w,Local(i,x,y));
 return 1;
}
