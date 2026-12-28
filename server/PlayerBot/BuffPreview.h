// Scene timer only, after the local bot identity check. No player lookup.
namespace preview {
constexpr long ids[]={372,374,380,430,431,432,489,490,524,978,980,981,984,1019,2000,2038,285,289,117,2100,2099,2102,147};

struct PreviewState {
 bool added[_countof(ids)]={};
 DWORD started=0;
 bool checked=false;
};
inline PreviewState& previewState(){return part<PreviewState>();}

int count(IStatusControl* s){
 int n=0;
 for(unsigned i=0;i<_countof(ids);++i)
  if(previewState().added[i]&&s->FindStatus(ids[i]*1000+1,FALSE))++n;
 return n;
}
void update(ICreature *c,DWORD now){
 if(!previewState().started&&controls::attributes(currentBot->file_buff20)==INVALID_FILE_ATTRIBUTES)return;
 if(previewState().checked)return;
 auto s=static_cast<IStatusControl*>(c->GetPart(enThingPart_Crt_Status));
 if(!s)return;
 if(previewState().started){
  if(now-previewState().started>=3000){
   record("buff20 verified=%d bot=%d",count(s),currentBot->botId);
   previewState().checked=true;
  }
  return;
 }
 if(!MoveFileExA(currentBot->file_buff20,currentBot->archive_buff20_used,MOVEFILE_REPLACE_EXISTING))return;
 previewState().started=now;
 for(unsigned i=0;i<_countof(ids)&&count(s)<20;++i){
  long id=ids[i]*1000+1;
  if(s->FindStatus(ids[i])||!s->CanAddStatus(id,c->GetUID()))continue;
  previewState().added[i]=s->AddStatus(id,c->GetUID(),600000)!=FALSE;
  if(previewState().added[i])record("buff20 added=%ld",id);
 }
 record("buff20 initial=%d duration=600000",count(s));
}
}

