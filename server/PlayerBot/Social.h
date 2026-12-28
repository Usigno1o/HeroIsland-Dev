namespace social {
constexpr DWORD testId=19630;
struct Whisper {
 DWORD token=0,since=0,last=0;int sender=0;
 char name[32]{},body[241]{},answer[157]{};
};
void incoming(const char*,int,DWORD);
struct Inbox {
 DWORD friendship=0,party=0,guild=0;
 long clan=0;
 void receive(const char* buf,int n,DWORD now){
  if(!buf||n<3)return;
  WORD root;memcpy(&root,buf,2);buf+=2;n-=2;
  if(root==CMD_ROOT_CONSORTIA&&n==sizeof(SConsortiaAddCorpsReq)){
   SConsortiaAddCorpsReq req;memcpy(&req,buf,sizeof req);
   if(req.head.sSubCmdId==em_eConsortia_CorpsAdd_Req&&req.head.lActorID==currentBot->botId&&
      req.lConsortiaID>0&&!strncmp(req.szCdaName,"test",sizeof req.szCdaName)){
    guild=now;clan=req.lConsortiaID;
    record("guild received from test id=%ld",clan);
   }
  }
  if(root==CMD_ROOT_CHAT&&n>=sizeof(SChatMsgHeader)){
   SChatMsgHeader h{};memcpy(&h,buf,sizeof h);
   if(h.nChannel==CHANNEL_PRIVATE)incoming(buf,n,now);
  }
  if(root==CMD_ROOT_RELATION&&n>=sizeof(SRelationMsgHeader)){
   SRelationMsgHeader h{};memcpy(&h,buf,sizeof h);
   record("social relation cmd=%d len=%d",h.sSubCmdId,n);
   if(h.sSubCmdId!=eRELATION_ADD_Req||n!=sizeof(SRelationReq))return;
   SRelationReq req;memcpy(&req,buf,sizeof req);
   if(req.head.lActorID==currentBot->botId&&req.lType==FG_FRIEND&&req.lRelationID==testId&&
      !strncmp(req.szRelationName,"test",sizeof req.szRelationName))friendship=now;
  }
  if(root==CMD_ROOT_TEAM){
   record("social team cmd=%u len=%d",BYTE(*buf),n);
   if(n!=sizeof(STeamInviteRequest))return;
   STeamInviteRequest req;memcpy(&req,buf,sizeof req);
   if(req.nCmd==TR_INVITE&&req.dwInviteeId==currentBot->botId&&req.dwInvitorId==testId&&
      !strncmp(req.szInvitorName,"test",sizeof req.szInvitorName))party=now;
  }
 }
};
struct SocialState {
 Inbox inbox;Whisper whisper;
 DWORD since,last;
 int old=-1,oldBot=-1;
};
inline SocialState& socialState(){return part<SocialState>();}

void publish(IActor* a,bool leaving=false){
 auto center=currentBot->host->GetCenterClient();
 if(!center){record("social center unavailable");return;}
 SCenterActorInfor info{};
 info.chLogin=leaving?1:0;info.chLoginType=0;
 info.nUserID=a->GetUserDBID();info.lActorID=a->GetActorDBID();
 lstrcpynA(info.szName,a->GetName(),sizeof info.szName);
 info.lConsortiaID=a->GetCrtPropNum(enPROP_Actor_ClanID);
 info.chCampID=a->GetCrtPropNum(enPROP_CampID);
 info.byLevel=a->GetCrtPropNum(enPROP_Actor_Exploit_Level);
 BOOL login=leaving?center->ActorLogout(info.lActorID):center->ActorLogin(info.lActorID,info.szName);
 BOOL notice=login&&center->SendToPlugin(S_CS_ROOT_MSGKEY_ACTOR,SRC_TYPE_ID_ACTOR,(char*)&info,sizeof info);
 record("social center %s=%d notice=%d",leaving?"logout":"login",login,notice);
}
void guildCheck(IActor* bot){
 
 
 DWORD now=GetTickCount();
 if(socialState().last&&now-socialState().last<1000)return;
 socialState().last=now;
 int member=bot->GetCrtPropNum(enPROP_Actor_ClanID);
 if(member!=socialState().oldBot){socialState().oldBot=member;record("guild bot clan=%d",member);}
 auto users=currentBot->host->GetUserListManager();
 auto a=users?users->GetActorByActorID(testId):nullptr;
 if(!a||strcmp(a->GetName(),"test")){socialState().since=0;return;}
 int id=a->GetCrtPropNum(enPROP_Actor_ClanID);
 if(id!=socialState().old){socialState().old=id;record("guild test clan=%d",id);}
 if(!socialState().since){socialState().since=now;return;}
 if(now-socialState().since<5000||controls::attributes("PlayerBot.guild")==INVALID_FILE_ATTRIBUTES)return;
 auto plugin=static_cast<IConsortia*>(currentBot->host->GetPlugin(eConsortiaPlugin));
 if(!plugin||!MoveFileExA("PlayerBot.guild","Log/PlayerBot.guild.used",MOVEFILE_REPLACE_EXISTING))return;
 if(id!=0){record("guild existing preserved=%d",id);return;}
 char name[]="\xc2\xf3\xcb\xeb\xd4\xb6\xd5\xf7\xcd\xc5";
 BOOL sent=plugin->CreateConsortia(currentBot->host->GetServerID(),0,name,testId,0);
 record("guild create test sent=%d",sent);
}
void tick(IActor* actor){
 timing::Scope perfScope(timing::Social);
 guildCheck(actor);
 if(!socialState().inbox.friendship&&!socialState().inbox.party&&!socialState().inbox.guild)return;
 auto pending=socialState().inbox;socialState().inbox={};
 auto users=currentBot->host->GetUserListManager();auto dispatch=currentBot->host->GetMessageDispatch();
 if(!users||!dispatch||users->GetActorByActorID(currentBot->botId)!=actor)return;
 auto sender=users->GetActorByActorID(testId);
 if(!sender||strcmp(sender->GetName(),"test"))return;
 auto now=GetTickCount();
 if(pending.guild&&now-pending.guild<5000&&pending.clan>0&&
    sender->GetCrtPropNum(enPROP_Actor_ClanID)==pending.clan&&actor->GetCrtPropNum(enPROP_Actor_ClanID)==0){
  SConsortiaAddCorpsRes ack;
  ack.head.sSubCmdId=em_eConsortia_CorpsAdd_Res;ack.head.sRet=1;
  ack.head.lActorID=currentBot->botId;ack.lConsortiaID=pending.clan;
  dispatch->DispatchRootCmd(CMD_ROOT_CONSORTIA,actor,(char*)&ack,sizeof ack);
  record("guild accepted sent id=%ld",pending.clan);
 }
 if(pending.friendship&&now-pending.friendship<5000){
  SRelationReq ack;
  ack.head.sSubCmdId=eRELATION_ADD_Ack;ack.head.sRet=100;
  ack.head.lActorID=currentBot->botId;ack.lRelationID=testId;ack.lType=FG_FRIEND;
  strcpy(ack.szRelationName,"test");
  dispatch->DispatchRootCmd(CMD_ROOT_RELATION,actor,(char*)&ack,sizeof ack);
  record("social friend accepted sent to test");
 }
 if(pending.party&&now-pending.party<5000){
  STeamInviteAnswer ack;ack.nCmd=TA_INVITE;ack.nResult=TEAM_AGREE;
  ack.invitor.dwId=testId;ack.invitee.dwId=currentBot->botId;
  strcpy(ack.invitor.szName,"test");strcpy(ack.invitee.szName,currentBot->botName);
  ack.invitor.nHead=sender->GetCrtPropNum(enPROP_Actor_HeadID);
  dispatch->DispatchRootCmd(CMD_ROOT_TEAM,actor,(char*)&ack,sizeof ack);
  record("social team accepted sent to test");
 }
}
}
