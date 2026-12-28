

namespace loadout {
constexpr BYTE level=15;
struct Item {BYTE slot;long id;};
constexpr WORD basicAttack=3; // magic book, both hands
constexpr Item items[]={
 {1,8000},{3,6800},{4,6200},{5,6400},{6,1000},
 {7,8300},{8,8300},{9,8300},{10,8300},
 {12,6500},{13,6200},{14,6300},{15,6100},{16,8000},{17,6000}
};
struct Skill {BYTE id,rank;long program,attack,camp;};

struct LoadState {
 Skill skills[8]{};
 BYTE heroes[2]={1,13};
 int amounts[3]={10,10,10};
 BYTE ranks[8]={3,3,4,2,4,4,3,2};
};
inline LoadState& loadState(){return part<LoadState>();}

static_assert(sizeof(SSkillInfo)==3 && sizeof(SGoodsGet_GetSet)==97,"review packed fields");
static_assert(sizeof(SGoodsGet_Get)==133 && sizeof(SActorLogin_Get::BattSkillBuffer)==308,"review buffers");
void fill(SActorLogin_Get &r,SGoodsGet_Get &header,char *records,int actor){
 r.lExploitLevel=level;
 auto b=r.BattSkillBuffer;
 memset(b,0,sizeof(r.BattSkillBuffer));
 b[0]=b[MAX_ACTOR_HERO_NUM]=loadState().heroes[0];
 b[1]=b[MAX_ACTOR_HERO_NUM+1]=loadState().heroes[1];
 b+=MAX_ACTOR_HERO_NUM+MAX_ACTOR_ENABLE_HERO_NUM;
 for(auto s:loadState().skills){
  *b++=s.id;
  SSkillInfo info={s.rank,0};
  memcpy(b,&info,sizeof(info));b+=sizeof(info);
 }
 header.lGoodsNum=0;
 for(auto e:items){
  SGoodsGet_GetSet g;
  g.lGoodsID=e.id;g.lContainerID=enBag_Equip_Packet;g.lPlace=e.slot;
  g.lTime=-1;g.lNum=1;g.lFlag=7;g.lTradeCount=0;
  g.lCurMaxEndure=g.lCurEndure=12800;
  // Dedicated test IDs, used only for first-time initialization.
  memcpy(g.ItemName,"BOTSET",6);memcpy(g.ItemName+6,&actor,4);
  g.ItemName[10]=25;g.ItemName[12]=e.slot;
  memcpy(records+header.lGoodsNum*sizeof(g),&g,sizeof(g));++header.lGoodsNum;
 }
 int place=BAGS_SIZE_MAX;
 const int supplies[]={80249,102,202};
 for(int id:supplies){
 SGoodsGet_GetSet material;
 material.lGoodsID=id;material.lContainerID=enBag_Equip_Packet;
 material.lPlace=place;material.lNum=loadState().amounts[place-BAGS_SIZE_MAX];if(!material.lNum){++place;continue;};material.lTime=-1;material.lFlag=1;material.lTradeCount=0;
 memcpy(material.ItemName,"BOTSET",6);memcpy(material.ItemName+6,&actor,4);
 material.ItemName[10]=25;material.ItemName[12]=place++;
 memcpy(records+header.lGoodsNum*sizeof(material),&material,sizeof(material));++header.lGoodsNum;
 }
}
bool checkSkills(const BYTE *b){
 if(b[0]!=loadState().heroes[0]||b[1]!=loadState().heroes[1]||b[18]!=loadState().heroes[0]||b[19]!=loadState().heroes[1])return false;
 b+=20;
 for(auto s:loadState().skills){
  bool found=false;
  for(int off=0;off+4<=sizeof(SActorLogin_Get::BattSkillBuffer)-20&&b[off];off+=4)
   if(b[off]==s.id&&b[off+1]==s.rank)found=true;
  if(!found)return false;
 }
 return true;
}
bool checkItems(const BYTE *data,int count){
 if(count!=_countof(items))return false;
 for(auto e:items){
  bool found=false;
  for(int i=0;i<count;i++){
   SGoodsGet_GetSet g;memcpy(&g,data+i*sizeof(g),sizeof(g));
   if(g.lPlace==e.slot&&g.lGoodsID==e.id&&g.lNum==1&&g.lTime==-1&&g.lCurEndure>0)found=true;
  }
  if(!found)return false;
 }
 return true;
}
}

