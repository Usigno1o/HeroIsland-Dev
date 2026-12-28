// InteractClient's IDataReceiver is its second base on this x86 build.
// Register a forwarding receiver via IController. Ordinary messages retain
// the original receiver, original length and return value.
typedef BOOL (__thiscall *ReceiveFn)(void*,const char*,int);
typedef BOOL (__thiscall *ManageFn)(void*,void*,int,int);
static void *controller,*original;
static LONG expected;
static bool summoning,clickReady;
static DWORD clickTick;
static bool SummonButton(int x,int y){return x>=100&&x<354&&y>=506&&y<548;}
static bool RouteResponse(const char* p,int len){
 if(!p||len<8||p[0]||p[1])return false;
 p+=2;len-=2;
 const char prefix[]="@SKY1 ";
 for(int i=0;i<6;i++)if(p[i]!=prefix[i])return false;
 // Timer notifications never complete or overwrite a pending request.
 if(p[6]=='4'&&p[7]==' '){
  if(!page||!active||!(page->mask&2)||!page->watch||len>128||p[len-1]||page->bossReady)return true;
  for(int i=0;i<len-1;i++)if(!p[i])return true;
  for(int i=0;i<len;i++)page->bossUpdate[i]=p[i];
  InterlockedExchange(&page->bossReady,1);
  return true;
 }
 if(p[6]=='3'&&p[7]==' '){
  if(!page||!active||len>96||p[len-1]||page->pushReady)return true;
  for(int i=0;i<len-1;i++)if(!p[i])return true;
  for(int i=0;i<len;i++)page->push[i]=p[i];
  InterlockedExchange(&page->pushReady,1);
  return true;
 }
 if(!page||len>128||len<12||p[len-1]||!(page->mask&2)||expected<=0)return true;
 if(p[6]!=(summoning?'2':'1')||p[7]!=' ')return true;
 LONG seq=0;int k=8;
 for(;k<len&&p[k]>='0'&&p[k]<='9';k++){
  int d=p[k]-'0';if(seq>(2147483647-d)/10)return true;
  seq=seq*10+d;
 }
 if(k>=len||p[k]!=' '||seq!=expected)return true;
 for(int i=0;i<len-1;i++)if(!p[i])return true;
 for(int i=0;i<len;i++)page->payload[i]=p[i];
 expected=0;InterlockedExchange(&page->reply,seq);
 return true;
}
static BOOL __fastcall Receive(void*,void*,const char* p,int len){
 if(RouteResponse(p,len))return TRUE;
 if(!original)return FALSE;
 return ((ReceiveFn)methodsOf(original)[0])(original,p,len);
}
static void* callbacks[]={(void*)Receive};
static void** receiver=callbacks;
static bool Subscribe(){
 if(controller)return true;
 void* obj=Interaction();
 if(!obj||!globals)return false;
 void* target=(BYTE*)obj+4;
 if(methodsOf(target)[0]!=(BYTE*)GetModuleHandleW(L"InteractClient.dll")+0x3f8fe)return false;
 void* c=((Service)methodsOf(globals)[18])(globals);
 if(!c)return false;
 ManageFn add=(ManageFn)methodsOf(c)[12],remove=(ManageFn)methodsOf(c)[13];
 if(!remove(c,target,5,6))return false;
 original=target;
 if(!add(c,&receiver,5,6)){add(c,target,5,6);original=NULL;return false;}
 controller=c;return true;
}
static bool SendRpc(const char* prefix,LONG id,bool action){
 char url[48],digits[12];int n=0;
 lstrcpyA(url,prefix);
 for(int v=id;v;v/=10)digits[n++]=(char)('0'+v%10);
 int pos=lstrlenA(url);
 while(n)url[pos++]=digits[--n];
 lstrcpyA(url+pos,action?"&3=806003":"&3=850022");
 return SubmitTravel(url);
}
static void RpcTick(bool playing){
 static LONG watching;
 if(!playing||!(page->mask&2))page->watch=0;
 if(!page->watch){
  page->bossReady=0;
  if(playing&&watching&&controller)SendRpc("SkyRead?1=5&2=",watching,false);
  watching=0;
 }
 static DWORD last;
 if(!playing||!(page->mask&2)){
  clickReady=false;expected=0;InterlockedExchange(&page->query,0);
  if(!playing){page->pushReady=0;page->toastTick=0;}
  if(!playing&&controller&&globals&&((Service)methodsOf(globals)[18])(globals)==controller){
   if(((ManageFn)methodsOf(controller)[13])(controller,&receiver,5,6)){
    ((ManageFn)methodsOf(controller)[12])(controller,original,5,6);
    controller=original=NULL;
   }
  }
  return;
 }
 LONG id=InterlockedExchange(&page->query,0);
 if(!id||(DWORD)id==0x80000000u)return;
 bool action=id<0;if(action)id=-id;
 DWORD now=GetTickCount();
 if(action){
  bool valid=clickReady&&now-clickTick<1500;
  clickReady=false;
  if(!valid){InterlockedExchange(&page->reply,-id);return;}
 }
 bool watch=!action&&page->watch==id;
 if((!watch&&!action&&last&&now-last<900)||!Subscribe()){InterlockedExchange(&page->reply,-id);return;}
 if(!action)last=now;expected=id;summoning=action;
 if(!SendRpc(action?"SkySummon?1=2&2=":watch?"SkyRead?1=4&2=":"SkyRead?1=1&2=",id,action)){
  expected=0;InterlockedExchange(&page->reply,-id);
 }else if(watch)watching=id;
}
