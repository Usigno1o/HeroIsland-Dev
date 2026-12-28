// Read-only x86 adapter for the test SkillServer.dll pinned by deploy.ps1.
// SkillManager.h: two interface pointers, load state, then the skill and hero arrays.
// Do not retain any manager-owned table/object across a callback.
namespace nativeSkills {
struct Prefix { const void* primary; const void* script; int loading; };
struct Hero { const void* methods; int ids[4]; };
struct Skill { const void* methods; int type,cap,attack,camp; };
constexpr int skillsOffset=sizeof(Prefix),heroesOffset=skillsOffset+sizeof(void*)*(MAX_SKILL_NUM+1);
static_assert(sizeof(void*)==4&&skillsOffset==12&&heroesOffset==0xfb0&&sizeof(Hero)==20&&sizeof(Skill)==20,"Check SkillServer layout");
bool inImage(const void* p,const BYTE* image){
 auto addr=uintptr_t(p),start=uintptr_t(image);
 return addr>=start&&addr-start<0x62000;
}
// The game collapses generic, dash and blink into one active skill category.
// Only passive and cancelable skills have distinct rotation behavior.
int behavior(int type){
 switch(type){
 case enSKILL_TYPE_INITIATIVE:return 1;
 case enSKILL_TYPE_PASSIVE:return 0;
 case enSKILL_TYPE_ABOLISHABLESTATUS:return 4;
 default:return -1;
 }
}
bool valid(const Skill& s,int cap){
 return cap>0&&s.cap==cap&&behavior(s.type)>=0&&
   s.attack>=0&&s.attack<enSKILL_ATTACK_TYPE_ERROR&&s.camp>=0&&s.camp<enSKILL_CAMP_TYPE_ERROR;
}
bool checkedImage(ISkillManager* sm,const BYTE* image){
 if(!sm||!image)return false;
 __try {
  const auto dos=reinterpret_cast<const IMAGE_DOS_HEADER*>(image);
  if(dos->e_magic!=IMAGE_DOS_SIGNATURE||dos->e_lfanew<=0||dos->e_lfanew>4096)return false;
  const auto nt=reinterpret_cast<const IMAGE_NT_HEADERS32*>(image+dos->e_lfanew);
  Prefix mgr;memcpy(&mgr,sm,sizeof mgr);
  return nt->Signature==IMAGE_NT_SIGNATURE&&nt->FileHeader.TimeDateStamp==0x501a2035&&
   nt->OptionalHeader.SizeOfImage==0x62000&&inImage(mgr.primary,image)&&inImage(mgr.script,image);
 }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
template<class T> bool read(ISkillManager* sm,const BYTE* image,int offset,int index,T& item){
 __try{
  const void* ptr=nullptr;
  memcpy(&ptr,(const BYTE*)sm+offset+index*sizeof(ptr),sizeof ptr);
  if(!ptr)return false;
  memcpy(&item,ptr,sizeof item);
  return inImage(item.methods,image);
 }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
}
