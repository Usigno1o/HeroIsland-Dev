// Opt-in test for two verified test accounts only. No changes to engine hostility rules.
namespace fieldTrial {
constexpr int blue=19639, red=19734;
constexpr WORD hurt=MAKE_MSGID(MAINACTION_CIRCULTYPE_SS,MAINACTION_MSGID_HURTFUL);
constexpr WORD threat=MAKE_MSGID(MAINACTION_CIRCULTYPE_SS,MAINACTION_MSGID_BE_ENMITY);
constexpr WORD dealt=MAKE_MSGID(MAINACTION_CIRCULTYPE_SS,MAINACTION_MSGID_ENMITY);
bool pair(int a,int b,int side,int other){
 return (a==blue&&b==red&&side==1&&other==0)||(a==red&&b==blue&&side==0&&other==1);
}
struct State final:IEventResponseListener {
 char profile[24]="balanced";
 POINTS base{};
 DWORD dangerAt=0,breakAt=0,probe=0,evade=0;
 POINTS source{};int locks=0;bool resting=false;
 int decision=-1;
 int mode=0;
 DWORD flee=0;
 bool turned=false,reported=false;
 int map=0,swings=0,lastHp=0;
 DWORD started=0,met=0,last=0;
 UID uid=0,opponent=0;
 Identity* owner=nullptr;
 IActor* me=nullptr;
 bool done=false,hit=false,responding=false;
 void OnResponse(IEvent* e) override;
};
State blueState,redState;
State& self(){return currentBot->botId==red?redState:blueState;}
State& peer(){return currentBot->botId==red?blueState:redState;}
bool selected(){return (currentBot->slotNumber==9&&currentBot->botId==blue&&currentBot->botUserId==5697)||
 (currentBot->slotNumber==104&&currentBot->botId==red&&currentBot->botUserId==5792);}
bool active(){return selected()&&self().map!=0;}
void State::OnResponse(IEvent* e){
 if(!e||!owner||!me||(!mode&&done)||e->GetSrcPointer()!=(DWORD)me)return;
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
 if(mode&&amount>0&&src&&e->GetID()!=dealt&&src!=peer().uid){
  auto w=owner->host->GetGameWorld(map);auto t=w?w->GetThing(src):nullptr;
  if(t&&t->GetThingClass()==enThing_Class_NPC){
   int kind=static_cast<ICreature*>(t)->GetCrtPropNum(enPROP_NPC_Type);
   if(kind==enNPCType_wild||kind==enNPCType_Camp){
    source=t->GetLoc();dangerAt=GetTickCount();
    record("aggro hit tick=%lu uid=%lld damage=%d",dangerAt,src,amount);
   }
  }
  return;
 }
 if(done)return;
 if(src==0||src!=peer().uid||peer().map!=map||amount<=0)return;
 record("duel event tick=%lu kind=%d peer=%lld damage=%d",GetTickCount(),int(e->GetID()),src,amount);
 if(e->GetID()==dealt)peer().hit=true;else hit=true;
}
void setup(){
 if(!selected())return;
 auto& s=self();s=State{};
 if(controls::attributes("PlayerBot.duel")==INVALID_FILE_ATTRIBUTES)return;
 int map=0;FILE* f=fopen("PlayerBot.duel","r");if(!f)return;
 int mode=0,n=fscanf(f,"%d%d",&map,&mode);fclose(f);
 if(n<1||mode<0||mode>4||(mode&&map!=111)||(map!=111&&map!=121&&map!=10&&map!=23&&map!=98))return;
 auto w=currentBot->host->GetGameWorld(map);
 if(!w||w->IsDestroy()){record("duel unavailable map=%d",map);return;}
 GetPrivateProfileStringA("bot","personality","balanced",s.profile,sizeof(s.profile),currentBot->file_profile_ini);
 s.mode=mode;s.map=map;s.owner=currentBot;worldState().mapId=map;
}
bool place(SActorLogin_Get& r){
 if(!active())return true;
 auto m=currentBot->host->GetMapContainer(self().map);
 if(!m||!m->IsValid())return false;
 POINTS base=self().map==111?POINTS{237,468}:self().map==121?POINTS{146,105}:
             self().map==98?POINTS{300,310}:self().map==23?POINTS{210,218}:POINTS{147,390};
 if(self().mode>=3){
  if(peer().me&&peer().mode==self().mode)base=peer().base;
  else {
   auto w=currentBot->host->GetGameWorld(111);
   static IMonster* all[8192];int n=_countof(all);
   if(!w||!w->GetMonsterList(all,n)||n<1||n>_countof(all))return false;
   POINTS mobs[384];int k=0;
   auto dist=[](POINTS a,POINTS b){return max(abs(a.x-b.x),abs(a.y-b.y));};
   for(int i=0;i<n&&k<384;i++){
    auto c=reinterpret_cast<ICreature*>(all[i]);
    if(!c||c->GetThingClass()!=enThing_Class_NPC||c->IsDying()||c->GetCrtPropNum(enPROP_HP)<=0)continue;
    int kind=c->GetCrtPropNum(enPROP_NPC_Type);
    if((kind==enNPCType_wild||kind==enNPCType_Camp)&&c->GetCrtPropNum(enPROP_CampID)==2)mobs[k++]=c->GetLoc();
   }
   int best=-1;
   for(int i=0;i<k;i++)for(int sign:{1,-1}){
    // Place the first chase across a pack's edge, or the first retreat towards it.
    bool chase=self().mode==3;
    POINTS left={short(mobs[i].x+(chase?-4:7)),short(mobs[i].y+sign*(chase?5:2))};
    POINTS right={short(left.x+9),left.y};
    POINTS direct={short(left.x+(chase?4:-4)),left.y};
    POINTS away={direct.x,short(left.y+4*sign)};
    int close=0,nearby=0,pack=0;
    for(int j=0;j<k;j++){
     if(min(dist(left,mobs[j]),dist(right,mobs[j]))<5)++close;
     if(dist(direct,mobs[j])<=5)++pack;
     if(dist(away,mobs[j])<=5)++nearby;
    }
    int score=10*min(pack,4)-30*close-12*nearby;
    if(score<=best)continue;
    bool clear=true;
    for(int j=-1;j<=9;j++){
     POINTS p={short(left.x+j),left.y};
     if(!m->IsTileInMap(p.x,p.y)||m->IsBlock(p)){clear=false;break;}
    }
    if(clear&&m->IsTileInMap(away.x,away.y)&&!m->IsBlock(away)){base=left;best=score;}
   }
   record("duel edge monsters=%d score=%d base=%d,%d",k,best,base.x,base.y);
   if(best<0)return false;
  }
  self().base=base;
 }
 int width=self().mode?8:4;
 for(int i=0;i<625;i++){
  int x=base.x+(i%25+12)%25-12,y=base.y+(i/25+12)%25-12;
  bool ok=true;
  for(int j=0;j<=width;j++){
   POINTS p={short(x+j),short(y)};
   if(!m->IsTileInMap(p.x,p.y)||m->IsBlock(p)){ok=false;break;}
  }
  if(!ok)continue;
  r.lCurMapID=self().map;r.lCurMapLocX=x+(currentBot->botId==red?width:0);r.lCurMapLocY=y;
  return true;
 }
 return false;
}
void enter(IActor* a){
 auto& s=self();
 if(s.mode){
  a->AddCrtPropNum(enPROP_HP,a->GetCrtPropNum(enPROP_HP_Max)-a->GetCrtPropNum(enPROP_HP),enCrtProp_Update_NoSync);
  a->AddCrtPropNum(enPROP_MP,a->GetCrtPropNum(enPROP_MP_Max)-a->GetCrtPropNum(enPROP_MP),enCrtProp_Update_NoSync);
  record("duel rotation mode=%d mp=%d",s.mode,a->GetCrtPropNum(enPROP_MP));
 }
 s.me=a;s.uid=a->GetUID();s.lastHp=a->GetCrtPropNum(enPROP_HP);s.started=GetTickCount();
 for(WORD id:{hurt,threat,dealt})record("duel subscribe id=%d ok=%d",int(id),a->SubscibeMessage(id,&s,"Bot trial"));
 record("duel ready tick=%lu uid=%lld side=%d hp=%d",s.started,s.uid,a->GetCrtPropNum(enPROP_CampID),s.lastHp);
}
void leave(IActor* a){
 if(!active())return;
 auto& s=self();s.done=true;
 for(WORD id:{hurt,threat,dealt})a->UnSubscibeMessage(id,&s);
 s=State{};
}
}
