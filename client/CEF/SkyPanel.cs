using System;
using System.Diagnostics;
using System.IO;
using System.IO.MemoryMappedFiles;

using System.Threading;
using System.Drawing;
using CefSharp;
using CefSharp.OffScreen;

partial class SkyPanel {
 const int W=454,H=1320,Base=40+256*12;
 const int CursorOffset=Base+4*W*H;
 sealed class CursorHandler:CefSharp.Handler.DisplayHandler {
  protected override bool OnCursorChange(IWebBrowser control,IBrowser browser,IntPtr handle,CefSharp.Enums.CursorType type,CefSharp.Structs.CursorInfo info){
   if(ending)return true;
   int icon=0;
   switch(type){
    case CefSharp.Enums.CursorType.Hand:icon=1;break;
    case CefSharp.Enums.CursorType.IBeam:icon=2;break;
    case CefSharp.Enums.CursorType.NoDrop:
    case CefSharp.Enums.CursorType.NotAllowed:icon=7;break;
   }
   mem.Write(CursorOffset,icon);
   return true;
  }
 }
 static MemoryMappedViewAccessor mem;
 static volatile bool ready,ending;
 const int Query=Mask+4,ReplyId=Query+4,Payload=ReplyId+4,PushReady=Payload+128,ToastTick=PushReady+4,PushData=ToastTick+4,Watch=PushData+96,BossReady=Watch+4,BossData=BossReady+4,MapSize=BossData+128;
 const int Mask=CursorOffset+16+172,Session=CursorOffset+4,Travel=CursorOffset+8,Result=CursorOffset+12;
 static int serial=1,submitted; static string ticket;
 static volatile bool waiting;
 static readonly object sync=new object();
 static void Log(string s){lock(sync)File.AppendAllText("SkyPanel.log",DateTime.Now.ToString("HH:mm:ss.fff ")+s+Environment.NewLine);}
 static unsafe void Paint(object o,OnPaintEventArgs e){
  if(e.IsPopup||e.Width!=W||e.Height!=H||ending)return;
  e.Handled=true;
  byte* p=null;
  mem.SafeMemoryMappedViewHandle.AcquirePointer(ref p);
  try{
   int serial=mem.ReadInt32(4)+1;
   ushort* dst=(ushort*)(p+Base+(serial&1)*W*H*2);
   uint* src=(uint*)e.BufferHandle;
   for(int i=0;i<W*H;i++){
    uint c=src[i];dst[i]=(ushort)(((c>>8)&0xf800)|((c>>5)&0x7e0)|((c>>3)&31));
   }
   Thread.MemoryBarrier();mem.Write(4,serial);
  }finally{mem.SafeMemoryMappedViewHandle.ReleasePointer();}
 }
 static void Input(IBrowserHost host,int m,int w,int l){
  if(m==256||m==257||m==258){
   host.SendKeyEvent(new KeyEvent{Type=m==258?KeyEventType.Char:m==257?KeyEventType.KeyUp:KeyEventType.RawKeyDown,WindowsKeyCode=w,NativeKeyCode=l});return;
  }
  var pt=new MouseEvent((short)l,(short)(l>>16),(w&1)!=0?CefEventFlags.LeftMouseButton:CefEventFlags.None);
  switch(m){
   case 0x200:case 0x2a3:host.SendMouseMoveEvent(pt,m==0x2a3);break;
   case 0x201:case 0x202:case 0x203:host.SendMouseClickEvent(pt,MouseButtonType.Left,m==0x202,1);break;
   case 0x20a:host.SendMouseWheelEvent(pt,0,w>>16);break;
  }
 }
 static void Run(Process game){
  var page=new Uri(Path.GetFullPath("index.html")).AbsoluteUri;
  using(var b=new ChromiumWebBrowser(page,automaticallyCreateBrowser:false)){
   b.DisplayHandler=new CursorHandler();b.Size=new Size(W,H);b.Paint+=Paint;
   b.JavascriptMessageReceived+=(s,e)=>{
    if(ending)return;
    string message=e.Message as string;
    if(message==null)return;
    if(message.StartsWith("game1:",StringComparison.Ordinal)){
     try{Api(b,message);}catch(Exception ex){Log("api error "+ex.Message);}
     return;
    }
    switch(message){
     case "toast":mem.Write(ToastTick,Environment.TickCount);Log("toast visible");break;
     case "ready":ready=true;Log("ready");break;
     case "focus":mem.Write(28,1);break;
     case "blur":mem.Write(28,0);break;
     case "picked":Log("destination selected");break;
    }
   };
   b.FrameLoadEnd+=(s,e)=>{
    if(e.Frame.IsMain&&e.Url==page)b.ExecuteScriptAsync(File.ReadAllText("inside.js"));
   };
   b.CreateBrowser();
   int prev=0;bool seen=false;
   while(!game.HasExited){
    mem.Write(16,Environment.TickCount);if(!seen&&mem.ReadInt32(Base-4)>0){Log("client paint surface "+mem.ReadInt32(Base-8)+"x"+mem.ReadInt32(Base-4));seen=true;}
    if(ready&&mem.ReadInt32(4)>0){
     var h=b.GetBrowser().GetHost();
     DeliverBoss(b);
     DeliverPush(b);
     PollApi(b);
     if(mem.ReadInt32(0)==0){mem.Write(Session,serial);mem.Write(0,1);}
     int visible=mem.ReadInt32(Mask)&3;
     if(visible!=prev){
      lock(sync){
       if(prev==0){ticket=Guid.NewGuid().ToString("N");seenRequests.Clear();}
       b.ExecuteScriptAsync("window.gameOpen(\'"+ticket+"\',"+visible+")");
      }
      h.SetFocus(visible!=0);Log("windows="+visible);prev=visible;
     }
     int i=mem.ReadInt32(8)&255;
     while(i!=(mem.ReadInt32(12)&255)){
      int offset=32+12*i;
      int message=mem.ReadInt32(offset);
      if(visible!=0||message==8||message==0x200||message==0x2a3){
       if(message==8)b.ExecuteScriptAsync("document.activeElement?.blur()");
       else Input(h,message,mem.ReadInt32(offset+4),mem.ReadInt32(offset+8));
      }
      i=(i+1)&255;mem.Write(8,i);
     }
    }
    Thread.Sleep(prev!=0?5:25);
   }
   ending=true;mem.Write(0,0);
  }
 }
 [STAThread]static int Main(string[] args){
  Directory.SetCurrentDirectory(AppDomain.CurrentDomain.BaseDirectory);
  try{
   if(args.Length!=2||args[0]!="native")return 2;
   using(var game=Process.GetProcessById(int.Parse(args[1])))
   using(var map=MemoryMappedFile.OpenExisting("Local\\IslandCefView_"+game.Id))
   using(mem=map.CreateViewAccessor(0,MapSize)){
    Log("start pid="+game.Id);
    var settings=new CefSettings{Locale="zh-CN",WindowlessRenderingEnabled=true,RootCachePath=Path.GetFullPath("cef-rpc-cache"),LogSeverity=LogSeverity.Error,LogFile=Path.GetFullPath("cef.log")};
    settings.CefCommandLineArgs["disable-gpu"]="1";
    settings.CefCommandLineArgs["disable-background-networking"]="1";
    if(!Cef.Initialize(settings))return 3;
    try{Run(game);}finally{ending=true;Cef.Shutdown();}
   }
   Log("exit");return 0;
  }catch(Exception e){Log(e.ToString());return 1;}
 }
}














