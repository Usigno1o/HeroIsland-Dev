#include <windows.h>
#include <cstdio>
#include "IResourceMgr.h"
#include "ITrace.h"
struct Quiet : ITrace {
 void Release() override {}
 BOOL TraceLn(LPCSTR,...) override{return TRUE;}
 BOOL TraceErrorLn(LPCSTR s,...) override{puts(s);return TRUE;}
 BOOL TraceColorLn(COLORREF,LPCSTR,...) override{return TRUE;}
} trace;
#include "IScriptUpdate.h"
struct Reader:IScriptUpdateSink{
 BOOL OnScriptLoad(IScriptIterator *it,IResScript *,LPCSTR)override{
  if(!it)return FALSE;
  CVariant table(it);
  for(int i=1;i<table.Bound();i++){
   long id=table[i][0];
   if(id!=1000&&id!=6000&&id!=6100&&id!=6200&&id!=6300&&id!=6400&&id!=6500&&id!=6800&&id!=8000&&id!=8300)continue;
   printf("%ld ",id);
   for(int j=48;j<=55;j++)printf("%ld ",long(table[i][j]));
   puts("");
  }
  return TRUE;
 }
 BOOL OnScriptUpdate(IScriptIterator*,IResScript*,LPCSTR)override{return FALSE;}
};
void dump(IResObject* o){
 printf("%u %u %s ",o->GetID(),o->GetParentID(),o->GetObjectName());
 for(int i=0;i<o->GetPropertyCount();++i)printf("%s=%s;",o->GetPropertyName(i),o->GetPropertyValue(i));
 puts("");
 for(int i=0;i<o->GetSubObjectCount();++i)dump(o->GetSubObjectByIndex(i));
}
int main(int argc,char **argv){
 CIResMgrHelper helper;auto mgr=helper.Create(&trace);if(!mgr)return 2;
 if(argc==2){Reader r;CScriptUpdateManagerHelper sh;if(!sh.Create(mgr,&trace))return 4;return !sh.m_pManager->LoadScript(argv[1],&r);}
 BYTE key[]="abcd";
 auto doc=mgr->LoadResScript(argv[1],FALSE,strstr(argv[1],".scp")?nullptr:key);
 if(!doc)return 3;
 if(!strcmp(argv[2],"dump")){freopen(argv[3],"wb",stdout);dump(doc->GetResObjectRoot());doc->Release();return 0;}
 if(!strcmp(argv[2],"save")){bool ok=doc->SaveScript(argv[3],strstr(argv[3],".scp")?nullptr:key);doc->Release();return !ok;}
 if(!strcmp(argv[2],"order")){
 auto root=doc->GetResObject(1);
 int delta=0;
 for(int i=0;i<root->GetSubObjectCount();i++){
 auto o=root->GetSubObjectByIndex(i);
 int expected=1001+i,id=o->GetID();
 if(id-expected!=delta||expected==1481||expected==1482||expected==1553){
 printf("engine=%d data=%d params=%s\n",expected,id,o->GetPropertyString("Params"));
 delta=id-expected;
 }
 }
 doc->Release();return 0;}
 for(int i=2;i<argc;i++){
 int id=atoi(argv[i]);auto o=doc->GetResObject(id);
 if(!o)continue;
 printf("%d ",id);
 const char *props[]={"Params","Base_EffectID","Base_ConsumeMp","Base_PeerageNeed","Effect","Des","EffectPiece_7","EquipID","StatusID","EffectID","Skill_List"};
 for(auto field:props){auto v=o->GetPropertyString(field);if(v&&*v)printf("%s=%s ",field,v);}
 puts("");
 }
 doc->Release();
}





