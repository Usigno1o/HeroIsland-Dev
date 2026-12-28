// Match the client projection (two tile axes form a 2:1 diamond).
int direction(POINTS from,POINTS to){
 int dx=to.x-from.x,dy=to.y-from.y;
 if(!dx&&!dy)return -1;
 int x=2*(dx+dy),y=dx-dy;
 if(!x)return y>0?4:0;
 int slope=y*1000/x;
 if(abs(slope)>=1618)return y>0?4:0;
 // The original client uses the octal literal 0236 for three quadrants.
 if(abs(slope)<(x>0&&slope>=0?236:158))return x>0?2:6;
 return x>0?(y>0?3:1):(y>0?5:7);
}
void face(ICreature *c,POINTS to){
 auto from=c->GetLoc();
 int wanted=direction(from,to),old=c->GetCrtPropNum(enPROP_Dir);
 if(wanted<0||wanted==old)return;
 CS_StandCmd stand;stand.chClient=1;stand.chDir=char(wanted);
 c->OnMessage(MAKE_MSGID(MAINACTION_CIRCULTYPE_CSC,MAINACTION_MSGID_STAND),(LPCSTR)&stand,sizeof(stand));
 if(battle().trial)record("turn %d,%d -> %d,%d dir=%d want=%d actual=%d",from.x,from.y,to.x,to.y,old,wanted,c->GetCrtPropNum(enPROP_Dir));
}
