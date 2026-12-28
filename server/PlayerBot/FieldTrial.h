namespace fieldTrial {
constexpr int mine=122;
constexpr WORD hurt=MAKE_MSGID(MAINACTION_CIRCULTYPE_SS,MAINACTION_MSGID_HURTFUL);
constexpr WORD threat=MAKE_MSGID(MAINACTION_CIRCULTYPE_SS,MAINACTION_MSGID_BE_ENMITY);
constexpr WORD dealt=MAKE_MSGID(MAINACTION_CIRCULTYPE_SS,MAINACTION_MSGID_ENMITY);

bool hostile(int side,int other){return (side==0&&other==1)||(side==1&&other==0);}
bool enabled(){return controls::attributes("PlayerBot.pvp")!=INVALID_FILE_ATTRIBUTES;}
struct State final:IEventResponseListener {
 char profile[24]="balanced";
 int map=0,mode=0,decision=-1,locks=0;
 DWORD dangerAt=0,breakAt=0,probe=0,evade=0,started=0,flee=0,scan=0,met=0,recent=0,rest=0;
 POINTS source{},base{};
 bool turned=false,done=false,resting=false,reported=false;
 UID opponent=0,attacker=0;
 Identity *owner=nullptr;
 IActor *me=nullptr;
 void OnResponse(IEvent* e) override;
};
struct Box { State value; }; State& self(){return part<Box>().value;}
bool active(){return self().map!=0;}
void State::OnResponse(IEvent* e){
 if(!e||!owner||!me||e->GetSrcPointer()!=(DWORD)me)return;
 Bind bind(owner);
 int len=0;auto p=e->GetContext(len);if(!p)return;
 UID src=0;int amount=0;
 if(e->GetID()==hurt&&len==sizeof(SS_HURTFUL_ACTION_CONTEXT)){
  SS_HURTFUL_ACTION_CONTEXT v;memcpy(&v,p,len);src=v.uidSource;amount=v.nDamHP;
 }else if(e->GetID()==threat&&len==sizeof(SS_BE_ENMITY_RESPONSP_CONTEXT)){
  SS_BE_ENMITY_RESPONSP_CONTEXT v;memcpy(&v,p,len);src=v.uidCreature;amount=v.nHurtValue;
 }else if(e->GetID()==dealt&&len==sizeof(SS_ENMITY_RESPONSP_CONTEXT)){
  SS_ENMITY_RESPONSP_CONTEXT v;memcpy(&v,p,len);src=v.uidCreature;amount=v.nHurtValue;
 }else return;

 if(!src||amount<=0)return;
 auto w=owner->host->GetGameWorld(map);auto t=w?w->GetThing(src):nullptr;
 if(!t||t==me)return;
 if(t->GetThingClass()==enThing_Class_NPC&&e->GetID()!=dealt){
  int kind=static_cast<ICreature*>(t)->GetCrtPropNum(enPROP_NPC_Type);
  if(kind==enNPCType_wild||kind==enNPCType_Camp){source=t->GetLoc();dangerAt=GetTickCount();}
 }else if(t->GetThingClass()==enThing_Class_Actor){
  auto p=static_cast<IActor*>(t);
  if(!hostile(me->GetCrtPropNum(enPROP_CampID),p->GetCrtPropNum(enPROP_CampID))||!knownBot(p->GetActorDBID()))return;
  if(e->GetID()!=dealt){attacker=src;recent=GetTickCount();}
  if(e->GetID()!=dealt)record("pvp incoming kind=%d enemy=%d damage=%d",int(e->GetID()),p->GetActorDBID(),amount);
 }
}
void setup(){
 auto& s=self();s=State{};
 GetPrivateProfileStringA("bot","personality","balanced",s.profile,sizeof(s.profile),currentBot->file_profile_ini);
 if(!enabled()||controls::attributes("PlayerBot.mine")==INVALID_FILE_ATTRIBUTES)return;
 s.owner=currentBot;s.mode=1;
 auto& d=worldState().dispatch;
 d.reserve=!strcmp(s.profile,"fighter")&&currentBot->slotNumber>=24&&currentBot->slotNumber%10==4&&controls::attributes("PlayerBot.reserve")!=INVALID_FILE_ATTRIBUTES;
 if(d.reserve&&!d.ticket){s.map=worldState().mapId;s.mode=2;return;}
 s.map=worldState().mapId=mine;
}
bool place(SActorLogin_Get& r){
 if(!active()||self().mode==2)return true;
 auto m=currentBot->host->GetMapContainer(mine);
 if(!m||!m->IsValid())return false;
 static int used[625][625]={};
 int slot=currentBot->slotNumber,k=(slot-1)%100;
 int x=308+(k%10-5)*6+(r.lCampID?1:4),y=248+(k/10-5)*6+3;
 auto& d=worldState().dispatch;
 if(d.reserve&&d.ticket){x=d.at.x+(r.lCampID?9:-9);y=d.at.y;}
 for(int rad=0;rad<70;rad++)for(int i=-rad;i<=rad;i++)for(int j=-rad;j<=rad;j++){
  if(max(abs(i),abs(j))!=rad)continue;
  POINTS p={short(x+i),short(y+j)};
  if(p.x<0||p.y<0||p.x>=625||p.y>=625)continue;
  if(used[p.x][p.y]&&used[p.x][p.y]!=slot)continue;
  if(!m->IsTileInMap(p.x,p.y)||m->IsBlock(p))continue;
  used[p.x][p.y]=slot;self().base=p;r.lCurMapID=mine;r.lCurMapLocX=p.x;r.lCurMapLocY=p.y;return true;
 }
 return false;
}
void enter(IActor* a){
 auto& s=self();s.me=a;s.started=GetTickCount();
 for(WORD id:{hurt,threat,dealt})if(!a->SubscibeMessage(id,&s,"Bot PvP"))record("pvp subscribe failed %d",int(id));
 record("pvp ready side=%d level=%d profile=%s",a->GetCrtPropNum(enPROP_CampID),a->GetCrtPropNum(enPROP_Actor_Exploit_Level),s.profile);
}
void leave(IActor* a){
 if(!active())return;
 auto& s=self();s.done=true;
 for(WORD id:{hurt,threat,dealt})a->UnSubscibeMessage(id,&s);
 s=State{};
}
}
