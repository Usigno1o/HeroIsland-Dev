namespace social {
struct Query {
 DWORD magic,type,pid,id,token,mode,map,level;
 char profile[24],body[240];
};
static_assert(offsetof(Query,body)==56,"chat wire layout");
DWORD nextToken=0;
bool probeEnabled(){return controls::attributes("PlayerBot.whisper-test")!=INVALID_FILE_ATTRIBUTES;}
void incoming(const char* buf,int n,DWORD now){
 if(n<int(sizeof(SPrivateChatMsg)))return;
 SPrivateChatMsg m;memcpy(&m,buf,sizeof m);
 int len=m.wTextLen;
 if(len<2||len>241||n!=sizeof m+len-1||m.header.nActorID<=0||
    m.header.nActorID==currentBot->botId||!memchr(m.header.szSender,0,32)||
    strncmp(m.szReceiver,currentBot->botName,32))return;
 auto text=buf+offsetof(SPrivateChatMsg,szText);
 if(text[len-1])return;
 for(int i=0;i<len-1;i++)if(BYTE(text[i])<32)return;
 int from=m.header.nActorID;
 if(knownBot(from)){
  if(!probeEnabled())return;
  if(currentBot->botId==19632&&(from==19633||from==19634)){
   record("whisper probe received from=%d answer=%.*s",from,len-1,text);return;
  }
  if(from!=19632||(currentBot->botId!=19633&&currentBot->botId!=19634))return;
 }
 auto& r=socialState().whisper;
 if((r.last&&now-r.last<2500)||r.sender)return;
 r={};r.last=r.since=now;r.sender=from;
 strcpy_s(r.name,m.header.szSender);memcpy(r.body,text,len);
}
void say(IActor* a,const char* name,const char* text){
 char payload[512]{};auto m=reinterpret_cast<SPrivateChatMsg*>(payload);
 m->header.nChannel=CHANNEL_PRIVATE;
 strcpy_s(m->szReceiver,name);
 m->wTextLen=WORD(strlen(text)+1);memcpy(m->szText,text,m->wTextLen);
 currentBot->host->GetMessageDispatch()->DispatchRootCmd(CMD_ROOT_CHAT,a,payload,int(sizeof *m+m->wTextLen-1));
}
int activity(IActor* a){
 if(a->IsDying()||a->GetCrtPropNum(enPROP_HP)<=0)return 7;
 if(market::marketState().live)return 4;
 if(a->GetCrtPropNum(enPROP_Actor_IsFighting)||follow::combat::battle().focus||fieldTrial::self().opponent)return 6;
 if(worldState().dispatch.ticket||follow::risk::riskState().aid.job)return 8;
 if(follow::travel::travelState().goal||transit::transitState().riding)return 5;
 int mode=int(follow::schedule::scheduleState().mode);
 if(mode==4||mode==5||controls::attributes("PlayerBot.pause")!=INVALID_FILE_ATTRIBUTES)return 3;
 return mode;
}
void whisperTick(IActor* a){
 auto& r=socialState().whisper;
 if(currentBot->botId==19632&&probeEnabled()){
  const char* file="PlayerBot.whisper-probe";
  if(controls::attributes(file)!=INVALID_FILE_ATTRIBUTES&&MoveFileExA(file,"PlayerBot.whisper-probe.used",MOVEFILE_REPLACE_EXISTING)){
   auto f=fopen("PlayerBot.whisper-probe.used","r");int dst=0,key=0;
   if(f){int count=fscanf(f,"%d%d",&dst,&key);fclose(f);
    if(count==2&&(dst==3||dst==4)){
     say(a,dst==3?"PlayerBot3":"PlayerBot4",key==1?"\xd4\xda\xc2\xf0":"\xd2\xbb\xc6\xf0\xcb\xa2\xb9\xd6\xc2\xf0");
     record("whisper probe sent to=%d key=%d",dst,key);
    }
   }
  }
 }
 if(!r.sender)return;
 DWORD age=GetTickCount()-r.since;
 if(age>5000||worldState().crossing){r={};return;}
 if(!r.token){
  Query q{};if(!++nextToken)++nextToken;
  q.magic=telemetry::signature;q.type=6;q.pid=GetCurrentProcessId();q.id=currentBot->botId;q.token=r.token=nextToken;
  q.mode=activity(a);q.map=a->GetMapID();q.level=a->GetCrtPropNum(enPROP_Actor_Exploit_Level);
  strcpy_s(q.profile,fieldTrial::self().profile);
  int size=int(strlen(r.body));memcpy(q.body,r.body,size);memset(r.body,0,sizeof r.body);
  if(telemetry::sock==INVALID_SOCKET||send(telemetry::sock,(char*)&q,56+size,0)!=56+size){r={};return;}
  if(probeEnabled())record("whisper query mode=%lu profile=%s token=%lu",q.mode,q.profile,q.token);
  return;
 }
 if(!r.answer[0]||age<650)return;
 auto users=currentBot->host->GetUserListManager();
 auto sender=users?users->GetActorByActorID(r.sender):nullptr;
 auto copy=r;r={};r.last=copy.last;
 if(!sender||strcmp(sender->GetName(),copy.name)||sender==a)return;
 if(knownBot(copy.sender)&&!probeEnabled())return;
 say(a,copy.name,copy.answer);
}
}
