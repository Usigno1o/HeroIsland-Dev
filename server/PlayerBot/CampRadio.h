// Server-generated notifications only. Chat input never creates a mission.
namespace radioAid {
DWORD sent[2]{};
struct Probe {char bytes[384]{};int size=0,side=0,map=0,local=0,other=0,wrong=0;};
Probe probe;
void receive(IActor* a,const char* buf,int n){
 if(!probe.size||!buf||n!=probe.size||memcmp(buf,probe.bytes,n))return;
 if(a->GetCrtPropNum(enPROP_CampID)!=probe.side)++probe.wrong;
 else if(a->GetMapID()==probe.map)++probe.local;
 else ++probe.other;
}
void announce(IActor* a,int side,int map,POINTS p,int enemy,DWORD now,unsigned serial){
 if(side<0||side>1||(sent[side]&&now-sent[side]<15000))return;
 auto users=currentBot->host->GetUserListManager();
 auto b=users?users->GetActorByActorID(enemy):nullptr;
 if(!b||b->GetMapID()!=map||b->GetCrtPropNum(enPROP_CampID)!=1-side)return;
 char place[48],body[236],name[33]={};
 if(map==122)strcpy_s(place,"\xcb\xfe\xb7\xf2\xbf\xf3\xbe\xae\xb6\xfe\xb2\xe3");
 else sprintf_s(place,"\xb5\xd8\xcd\xbc%d",map);
 lstrcpynA(name,b->GetName(),sizeof name);
 for(char& ch:name)if((unsigned char)ch<32&&ch)ch='?';
 int len=sprintf_s(body,"[\xc7\xf3\xd4\xae] %s (%d,%d) \xc1\xac\xd0\xf8\xb1\xbb %s \xbb\xf7\xc9\xb1\xa3\xac\xc7\xeb\xc7\xf3\xd6\xa7\xd4\xae\xa3\xa1",place,p.x,p.y,name);
 if(len<=0)return;
 probe={};probe.side=side;probe.map=map;
 WORD root=CMD_ROOT_CHAT;
 memcpy(probe.bytes,&root,sizeof root);
 auto m=reinterpret_cast<SWorldCampChatMsg*>(probe.bytes+sizeof root);
 m->header.nChannel=CHANNEL_WORLD_CAMP;m->header.uidSender=a->GetUID();
 m->header.nActorID=a->GetActorDBID();m->header.nCampID=BYTE(side);
 lstrcpynA(m->header.szSender,a->GetName(),sizeof m->header.szSender);
 m->wTextLen=WORD(len+1);memcpy(m->szText,body,len+1);
 probe.size=int(sizeof root+sizeof *m+len);
 sent[side]=now;
 BOOL ok=users->BroadcastMessageAllActor(MAKE_MSGID(MAINACTION_CIRCULTYPE_SS,MAINACTION_MSGID_SENDDATA),probe.bytes,probe.size,side);
 probe.size=0;
 record("radio sent serial=%u side=%d ok=%d local=%d remote=%d wrong=%d",serial,side,int(ok),probe.local,probe.other,probe.wrong);
}
}
