namespace tactics {
enum Action {Fight,Chase,Flee,Disengage};
const char* label[]={"fight","chase","flee","escape"};
int nerve(const char* p,int friends){
 if(!strcmp(p,"fighter"))return 16;
 if(!strcmp(p,"merchant"))return -12;
 if(!strcmp(p,"casual"))return -6;
 if(!strcmp(p,"social"))return friends>1?10:-4;
 if(!strcmp(p,"grinder"))return 4;
 return 0;
}
struct View {
 int hp,other,level,rival,friends,foes,range;
 const char* profile;
 bool fleeing;
};
struct Choice {Action action;int score;};
Choice choose(View v){
 int levels=max(-10,min(10,v.level-v.rival));
 int numbers=max(-3,min(3,v.friends-v.foes));
 int score=v.hp-v.other+levels*4+numbers*30+nerve(v.profile,v.friends);
 // A retreat needs a better outlook before turning. Avoid chasing on critical HP.
 bool danger=score<(v.fleeing?-8:-25)||v.hp<=15||
  (v.hp<=35&&score<5)||(v.range>5&&score<-14);
 if(danger)return {v.range>=12?Disengage:Flee,score};
 return {v.range>5?Chase:Fight,score};
}
}
