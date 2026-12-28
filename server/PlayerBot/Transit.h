namespace transit {
enum Mode {Gate,Bus,Blink};
struct Leg {gates::Edge edge;Mode mode;int seconds;};

struct TransitState {
 Leg route[2];
 int count=0;
 bool riding=false;
 DWORD boarded;
 unsigned seed=0;
};
inline TransitState& transitState(){return part<TransitState>();}

int station(int id){
 if(worldState().empire){switch(id){case 9:return 12015;case 23:return 12016;case 99:return 12017;case 91:return 12366;default:return 0;}}
 switch(id){case 25:return 12012;case 10:return 12013;case 98:return 12014;case 91:return 12365;default:return 0;}
}
int lua(int from,int to,int op){
 timing::Scope perfScope(timing::TransitLua);
 auto engine=currentBot->host->GetScriptEngine();if(!engine)return -100;
 SScriptParamObj args[4],out;
 args[0]=currentBot->botId;args[1]=from;args[2]=to;args[3]=op;
 if(!engine->CallFunction("PBTransit",args,4,&out,1)||out.nType!=SD_NUMBER)return -101;
 return out.uValue.nNumber;
}
void cancel(){
 int result=lua(worldState().mapId,0,4);
 record("transit cleanup result=%d",result);
 transitState().riding=false;
}

unsigned pick(unsigned n){
 if(!transitState().seed)transitState().seed=GetTickCount()^(currentBot->botId*2654435761u);
 transitState().seed^=transitState().seed<<13;transitState().seed^=transitState().seed>>17;transitState().seed^=transitState().seed<<5;return transitState().seed%n;
}
int options(int from,int to,Leg* out){
 if(from==to||!gates::allowed(from)||!gates::allowed(to)||(worldState().empire&&(!station(from)||!station(to))))return 0;
 int n=0;
 if(auto g=gates::next(from,to))out[n++]={*g,Gate,0};
 if(!station(from)||!station(to))return n;
 int code=lua(from,to,0);
 if(code<=0){record("transit unavailable %d->%d result=%d",from,to,code);return n;}
 POINTS dest={short(code/1000000),short(code/1000%1000)};
 int seconds=code%1000;
 gates::Edge e={from,to,{},dest};
 if(from!=91&&to!=91&&seconds>0)out[n++]={e,Bus,seconds};
 out[n++]={e,Blink,seconds};
 return n;
}
bool plan(int dest,bool directOnly=false){
 transitState().count=0;
 Leg a[3],b[3],direct[3];int n=options(worldState().mapId,dest,direct);
 const int hubs[]={25,10,2,91,98};
 int choices=0;
 if(!directOnly||!n)for(int mid:hubs){
  if(mid==worldState().mapId||mid==dest||!currentBot->host->GetGameWorld(mid))continue;
  int left=options(worldState().mapId,mid,a);if(!left)continue;
  int right=options(mid,dest,b);if(!right)continue;
  if(pick(++choices)==0){transitState().route[0]=a[pick(left)];transitState().route[1]=b[pick(right)];transitState().count=2;}
 }
 if(n&&(!transitState().count||pick(2)==0)){transitState().route[0]=direct[pick(n)];transitState().count=1;}
 for(int i=0;i<transitState().count;i++)record("transit plan leg=%d/%d from=%d to=%d mode=%d",i+1,transitState().count,transitState().route[i].edge.from,transitState().route[i].edge.to,int(transitState().route[i].mode));
 return transitState().count>0;
}
}
