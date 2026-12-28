template<class Users>
bool available(Users *users,int actor,int user,const char* name){
 return users&&actor>0&&user>0&&name&&*name&&!users->GetActorByActorID(actor)&&
        !users->GetActorByUserID(user)&&!users->GetActor(name);
}
// Observe the same lookups as the original social plugins, without sending logins.
void inspectIdentity(IThing* p){
 auto users=currentBot->host->GetUserListManager();
 if(!users){record("identity global unavailable");return;}
 auto a=actorState().session.actor;
 record("identity scene=1 id=%lu user=%lu globalById=%d globalByName=%d globalByUser=%d globalCount=%d",
  a->GetActorDBID(),a->GetUserDBID(),users->GetActorByActorID(currentBot->botId)==a,
  users->GetActor(p->GetName())==a,users->GetActorByUserID(actorState().args.nUserDBID)==a,users->CountActorNumber());
 record("identity plugins friend=%d party=%d guild=%d",currentBot->host->GetPlugin(eRelationPlugin)!=nullptr,
  currentBot->host->GetPlugin(eTeamPlugin)!=nullptr,currentBot->host->GetPlugin(eConsortiaPlugin)!=nullptr);
 static SActorUpdate_Set data{};
 int len=sizeof(data);
 if(!p->OnGetDBContext((char*)&data,len)){record("identity export failed");return;}
 auto c=static_cast<ICreature*>(p);
 bool ok=!strncmp(data.szName,p->GetName(),sizeof(data.szName))&&data.lCurMapID==p->GetMapID()&&
  data.lCurMapLocX==p->GetLoc().x&&data.lCurMapLocY==p->GetLoc().y&&
  data.lCurHP==c->GetCrtPropNum(enPROP_HP)&&data.lCurPW==c->GetCrtPropNum(enPROP_MP);
 record("identity export matches=%d map=%d pos=%d,%d hp=%d mp=%d clan=%ld",ok,
  data.lCurMapID,data.lCurMapLocX,data.lCurMapLocY,data.lCurHP,data.lCurPW,data.lClanID);
}

