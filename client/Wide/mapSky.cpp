typedef unsigned short Pixel;
typedef int (__thiscall *Size)(void*);
typedef Pixel* (__thiscall *Row)(void*,int);
typedef int (__thiscall *Blit)(void*,int,int,int,int,void*,int,int,int);
// Only for the screen-space background of empty map tiles.
extern "C" int __fastcall mapSky(void* c,void*,int x,int y,int w,int h,void* bmp,int sx,int sy,int flags){
 void** v=*(void***)c;
 void** b=*(void***)bmp;
 int sw=((Size)b[4])(bmp),sh=((Size)b[5])(bmp);
 if(sw!=1000||sh!=700||x!=sx||y!=sy||flags||x<0||y<0||w<=0||h<=0||
    (x+w<=sw&&y+h<=sh)||x+w>2*sw||y+h>2*sh||
    x+w>((Size)v[4])(c)||y+h>((Size)v[5])(c))
    return ((Blit)v[10])(c,x,y,w,h,bmp,sx,sy,flags);
 for(int j=y;j<y+h;j++){
   Pixel* src=((Row)b[21])(bmp,j<sh?j:2*sh-1-j);
   Pixel* dst=((Row)v[21])(c,j);
   if(!src||!dst)return 0;
   for(int i=x;i<x+w;i++)dst[i]=src[i<sw?i:2*sw-1-i];
 }
 return 1;
}
