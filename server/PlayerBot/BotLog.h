// One bounded queue per slot. Callbacks may run outside the timer thread.
namespace botlog {
struct Buffer {
 const char* file=nullptr;
 SRWLOCK lock=SRWLOCK_INIT;
 char data[16384]{};
 DWORD size=0,dropped=0;
 HANDLE stream=INVALID_HANDLE_VALUE;
 DWORD opened=0;
 void closeStream(){
  if(stream!=INVALID_HANDLE_VALUE)CloseHandle(stream);
  stream=INVALID_HANDLE_VALUE;
 }
 ~Buffer(){closeStream();}
 bool write(const char* path){
  if(!size)return true;
  if(stream==INVALID_HANDLE_VALUE){
   opened=GetTickCount();
   stream=CreateFileA(path,FILE_APPEND_DATA,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,
                       nullptr,OPEN_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
   if(stream==INVALID_HANDLE_VALUE)return false;
  }
  DWORD n=0;
  BOOL ok=WriteFile(stream,data,size,&n,nullptr);
  if(!ok||!n)closeStream();
  if(n&&n<=size){size-=n;if(size)memmove(data,data+n,size);}
  return ok&&!size;
 }
 void flush(bool finish=false){
  AcquireSRWLockExclusive(&lock);
  if(file&&write(file)&&dropped){
   size=sprintf_s(data,"%lu log overflow dropped=%lu\r\n",GetCurrentProcessId(),dropped);
   dropped=0;write(file);
  }
  if(finish||GetTickCount()-opened>=30000)closeStream();
  ReleaseSRWLockExclusive(&lock);
 }
 void append(const char* path,const char* line,DWORD len){
  AcquireSRWLockExclusive(&lock);
  if(file&&file!=path&&strcmp(file,path))closeStream();
  file=path;
  if(len>sizeof(data)-size)write(path);
  if(len<=sizeof(data)-size){memcpy(data+size,line,len);size+=len;}
  else ++dropped;
  ReleaseSRWLockExclusive(&lock);
 }
};

bool quiet=false;
void refresh(){
 static DWORD last=0;
 DWORD now=GetTickCount();
 if(!last||now-last>=5000){
  quiet=GetFileAttributesA("PlayerBot.quiet")!=INVALID_FILE_ATTRIBUTES;
  last=now;
 }
}
}
