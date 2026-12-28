// Only for the SHA256-pinned x86 test scene. Mirror LogoutStateSink after the DB ack.
void detach(){
 timing::Scope perfScope(timing::Logout);
 auto world=currentBot->host->GetGameWorld(worldState().mapId);
 auto users=currentBot->host->GetUserListManager();
 auto a=actorState().session.actor;
 life::lifeState().phase=life::Failed;
 if(!a||!users||!world||users->GetActorByActorID(currentBot->botId)!=a||
   users->GetActorByUserID(currentBot->botUserId)!=a||users->GetActor(currentBot->botName)!=a||
   world->GetActorByActorID(currentBot->botId)!=a||world->GetThing(follow::movement().uid)!=a){
   record("detach identity mismatch");return;
 }
 const auto base=(const BYTE*)GetModuleHandleA(nullptr);
 // CGlobalUserList::RemoveActor is nonvirtual. Check the stock logout call and step tags.
 int rel=0;memcpy(&rel,base+0x46a03,4);
 if(base[0x46a02]!=0xe8||0x46a07+rel!=0x88f4||base[0x469ee]!=0x30||base[0x46a0d]!=0x31){
  record("detach incompatible host");return;
 }
 using Remove=void(__thiscall*)(IGlobalUserList*,IActor*);
 reinterpret_cast<Remove>(const_cast<BYTE*>(base)+0x88f4)(users,a);
 if(!available(users,currentBot->botId,currentBot->botUserId,currentBot->botName)){record("detach global failed");return;}
 if(!worldState().crossing)worldState().dispatch={};
 follow::risk::board.remove(currentBot->botId);
 follow::risk::riskState().aid=follow::risk::Aid{};
 follow::risk::riskState().history.streak={};
 fieldTrial::leave(a);
 a->UnSubscibeMessage(follow::risk::eventId,&follow::risk::riskState().listener);
 UID old=follow::movement().uid;
 if(!currentBot->host->RemoveThing(a)||world->GetActorByActorID(currentBot->botId)||world->GetThing(old)){
  record("detach scene failed");return;
 }
 if(!worldState().crossing)follow::schedule::detached(GetTickCount());
 actorState().session.actor=nullptr;actorState().session.closed=true;memset(actorState().session.flags,0,sizeof actorState().session.flags);
 follow::movement().uid=0;follow::movement().waiting=false;follow::returnState().recovery={};
 follow::movement().progress=follow::movement().retry=0;
 {
  using namespace follow::combat;
  battle().focus=battle().watched=0;battle().cursor=0;battle().sequence=0;battle().hold=battle().start=battle().lastScan=battle().lastSwing=battle().action=battle().lastEnemy=battle().lastCancel=0;
  battle().conserve=battle().trial=false;avoidance().nextSkip=avoidance().changed=avoidance().lastLife=0;memset(avoidance().blocked,0,sizeof avoidance().blocked);
 }
 social::socialState().whisper={};social::socialState().inbox={};life::lifeState().loaded=life::lifeState().goodsPending=0;
 life::lifeState().reading=life::lifeState().actorPending=life::lifeState().saveError=life::lifeState().requested=false;
 life::lifeState().phase=life::Idle;follow::movement().attempted=false;
 record(worldState().crossing?"life transfer uid=%lld globalCount=%d":"life detached uid=%lld globalCount=%d",old,users->CountActorNumber());
}
