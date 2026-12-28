namespace growth {

struct GrowthState {
 int cap=0,previous=0;
 DWORD last=0,delay=0;
};
inline GrowthState& growthState(){return part<GrowthState>();}

bool eligible(int level,int xp,int need,int limit){
 return level>0&&level<limit&&limit<=99&&need>0&&xp>=need;
}
void snapshot(IActor* a,const char* tag){
 record("growth %s level=%d xp=%d need=%d maxHP=%d maxMP=%d magic=%d",tag,
 a->GetCrtPropNum(enPROP_Actor_Exploit_Level),a->GetCrtPropNum(enPROP_Actor_Exploit_Cur),
 a->GetCrtPropNum(enPROP_Actor_NextL_E),a->GetCrtPropNum(enPROP_HP_Max),
 a->GetCrtPropNum(enPROP_MP_Max),a->GetCrtPropNum(enPROP_Magic_A));
}
void init(IActor* a,int limit){
 growthState().cap=limit;growthState().previous=a->GetCrtPropNum(enPROP_Actor_Exploit_Cur);
 growthState().last=GetTickCount();growthState().delay=5000;snapshot(a,"login");
}
void tick(IActor* a){
 timing::Scope perfScope(timing::Growth);
 if(a->IsDying()||a->GetActorDBID()!=currentBot->botId||a->GetMapID()!=worldState().mapId)return;
 DWORD now=GetTickCount();if(now-growthState().last<growthState().delay)return;
 growthState().last=now;growthState().delay=5000;
 int level=a->GetCrtPropNum(enPROP_Actor_Exploit_Level);
 int xp=a->GetCrtPropNum(enPROP_Actor_Exploit_Cur);
 int need=a->GetCrtPropNum(enPROP_Actor_NextL_E);
 if(xp!=growthState().previous){record("growth delta=%d xp=%d level=%d",xp-growthState().previous,xp,level);growthState().previous=xp;}
 if(!eligible(level,xp,need,growthState().cap))return;
 snapshot(a,"request");
 currentBot->host->GetEventServer()->FireAction(nullptr,0,MAKE_MSGID(MAINACTION_CIRCULTYPE_CSC,MAINACTION_MSGID_UPGRADE_EL),a->GetEventSrcTypeID(),(DWORD)a);
 int after=a->GetCrtPropNum(enPROP_Actor_Exploit_Level);
 growthState().previous=a->GetCrtPropNum(enPROP_Actor_Exploit_Cur);
 snapshot(a,after==level+1?"up":"blocked");
 if(after==level)growthState().delay=60000;
 else if(after!=level+1||growthState().previous!=xp-need){record("growth unexpected result, paused");growthState().cap=0;}
}
}
