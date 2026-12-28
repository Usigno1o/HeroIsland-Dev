// Shared scratch space, only called from the single scene timer.
// Plan across multiple native pathfinding windows; movement stays server-validated.
namespace townRoute {
constexpr int side=512;
template<class Map>
int plan(Map* map,POINTS from,POINTS dest,int gap,POINTS* path,int capacity){
 timing::Scope perfScope(timing::TownPath);
 telemetry::paths++;
 if(!map||!map->IsValid()||!map->IsTileInMap(from.x,from.y)||!map->IsTileInMap(dest.x,dest.y))return 0;
 int x0=max(0,min(from.x,dest.x)-48),y0=max(0,min(from.y,dest.y)-48);
 int width=max(from.x,dest.x)-x0+49,height=max(from.y,dest.y)-y0+49;
 if(width>side||height>side)return 0;
 static int prev[side*side],q[side*side];
 memset(prev,-1,width*height*sizeof(int));
 int start=(from.y-y0)*width+from.x-x0;
 prev[start]=start;q[0]=start;int tail=1;
 for(int i=0;i<tail;i++){
  int p=q[i],x=p%width,y=p/width;
  if(abs(x+x0-dest.x)<=gap&&abs(y+y0-dest.y)<=gap){
   int len=0;
   for(int r=p;;r=prev[r]){
    if(len==capacity)return 0;
    path[len++]={short(r%width+x0),short(r/width+y0)};
    if(r==start)return len;
   }
  }
  for(int dy=-1;dy<=1;dy++)for(int dx=-1;dx<=1;dx++){
   int u=x+dx,v=y+dy;
   if(u<0||u>=width||v<0||v>=height)continue;
   int r=v*width+u;if(prev[r]!=-1)continue;
   POINTS tile={short(u+x0),short(v+y0)};
   if(!map->IsTileInMap(tile.x,tile.y)||map->IsBlock(tile))continue;
   prev[r]=p;q[tail++]=r;
  }
 }
 return 0;
}
}
