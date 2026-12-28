static int Magnitude(int v){return v<0?-v:v;}
// The stock 997x58 bottom strip ends at x=0. Extend its outer rim into
// the newly exposed margin only when the system bar is actually visible.
static void FinishRim(void* c){
 RowFn row=(RowFn)methodsOf(c)[21];
 WORD* a=row(c,770);WORD* b=row(c,790);
 if(!a||!b)return;
 int top=a[140],bottom=b[140];
 if(Magnitude((top&31)-19)>2||Magnitude((bottom&31)-8)>2||Magnitude(((top>>5)&63)-33)>3||Magnitude((top>>11)-16)>2||
    Magnitude(((bottom>>5)&63)-13)>3||Magnitude((bottom>>11)-6)>2)return;
 for(int y=756;y<800;y++){
  WORD* r=row(c,y);if(!r)return;
  int t=781-y;
  int width=t>0?13-(13*t*t+330)/676:13;
  for(int k=0;k<width;k++){
   int x=140-width+k;
   WORD v=r[140];
   if(k==0)v=0x1082;
   else if(k==1)v=0x2125;
   else if(k==2)v=y<773?0x7c36:0x528c;
   else if(k==3)v=y<773?0x5b10:0x39eb;
   else if(k==4)v=y<773?0x2948:0x2105;
   else if(y<770){
    int line=y-((width-k)*3/4);
    WORD* sample=row(c,line);if(sample)v=sample[140];
   }
   if(y==799)v=0x2105;
   r[x]=v;
  }
 }
}
static const int dockX=1116,dockY=152,menuX=1116,menuY=177;
static void DrawDock(void* c,int slot){
 RowFn row=(RowFn)methodsOf(c)[21];
 // Keep the silver bezel of the stock 22x22 minimap button.
 for(int j=2;j<20;++j){
  WORD* r=row(c,dockY+j);if(!r)return;
  for(int i=2;i<20;++i){
   int x=2*i-21,y=2*j-21;
   if(x*x+y*y<=324)r[dockX+i]=page->image[slot][1236+j][i];
  }
 }
}

