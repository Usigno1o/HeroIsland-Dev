namespace loadout {
constexpr char keys[]="1234QWER";
bool load(){
 timing::Scope measure(timing::NativeSkills);
 auto sm=currentBot->host->GetSkillManager();
 auto image=(const BYTE*)GetModuleHandleA("SkillServer.dll");
 if(!nativeSkills::checkedImage(sm,image)){record("native skill manager layout mismatch");return false;}
 if(loadState().heroes[0]==loadState().heroes[1])return false;
 Skill next[8]{};
 for(int h=0;h<2;h++){
  int hero=loadState().heroes[h];
  nativeSkills::Hero group{};
  if(hero<1||hero>=MAX_HERO_NUM||!nativeSkills::read(sm,image,nativeSkills::heroesOffset,hero,group)){
   record("native hero unavailable hero=%d",hero);return false;
  }
  for(int j=0;j<4;j++){
   int i=4*h+j,id=group.ids[j];
   if(id<=0||id>MAX_ACTOR_SKILL_NUM||id>MAX_SKILL_NUM){record("native invalid id=%d hero=%d",id,hero);return false;}
   nativeSkills::Skill info{};
   int cap=sm->GetSkillMaxLevel(WORD(id));
   if(!nativeSkills::read(sm,image,nativeSkills::skillsOffset,id,info)||!nativeSkills::valid(info,cap)){
    record("native skill mismatch id=%d type=%d cap=%d/%d attack=%d camp=%d",id,info.type,info.cap,cap,info.attack,info.camp);return false;
   }
   next[i]={BYTE(id),BYTE(min(cap,loadState().ranks[i])),nativeSkills::behavior(info.type),info.attack,info.camp};
  }
 }
 memcpy(loadState().skills,next,sizeof next);
 for(int i=0;i<8;i++){
  auto &s=loadState().skills[i];
  record("bar key=%c id=%d rank=%d program=%ld attack=%ld camp=%ld",keys[i],s.id,s.rank,s.program,s.attack,s.camp);
 }
 return true;
}
}
