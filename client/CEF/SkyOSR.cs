using System;
using System.Diagnostics;
using System.IO;
using System.Drawing;
using System.Drawing.Imaging;
using System.Runtime.InteropServices;
using System.Threading;
using CefSharp;
using CefSharp.OffScreen;
class SkyOSR{
 [DllImport("Trial.dll",CallingConvention=CallingConvention.Cdecl)]static extern int Render(IntPtr p,int pitch,int x,int y,int w,int h,IntPtr output);
 const int X=756,Y=91,W=454,H=618;
 static readonly object gate=new object();
 static readonly int[] pixels=new int[W*H];
 static int frames,goal=-1;
 static double cost,latency;
 static Stopwatch input=new Stopwatch();
 static AutoResetEvent updated=new AutoResetEvent(false);
 static bool Selected(int y){
  int hits=0;
  for(int j=y-10;j<y+10;j++)for(int x=15;x<20;x++){
   int c=pixels[j*W+x],r=c>>16&255,g=c>>8&255,b=c&255;
   if(g>r+30&&b>r+30&&r<155)hits++;
  }
  return hits>12;
 }
 static void Paint(object sender,OnPaintEventArgs e){
  if(e.IsPopup||e.Width!=W||e.Height!=H)return;
  e.Handled=true;
  lock(gate){
   var t=Stopwatch.StartNew();
   var handle=GCHandle.Alloc(pixels,GCHandleType.Pinned);
   try{
    int error=Render(e.BufferHandle,W,X,Y,W,H,handle.AddrOfPinnedObject());
    if(error!=0)throw new Exception("canvas "+error);
   }finally{handle.Free();}
   cost+=t.Elapsed.TotalMilliseconds;frames++;
   if(goal>0&&Selected(goal)&&!Selected(goal==492?335:492)){
    latency=input.Elapsed.TotalMilliseconds;goal=-1;updated.Set();
   }
  }
 }
 static void Save(string file){
  lock(gate)using(var bmp=new Bitmap(W,H,PixelFormat.Format32bppArgb)){
   var data=bmp.LockBits(new Rectangle(0,0,W,H),ImageLockMode.WriteOnly,PixelFormat.Format32bppArgb);
   Marshal.Copy(pixels,0,data.Scan0,pixels.Length);
   bmp.UnlockBits(data);bmp.Save(file,ImageFormat.Png);
  }
 }
 static bool ScaledClick(IBrowserHost host,Rectangle panel,int x,int y){
  if(!panel.Contains(x,y))return false;
  return Click(host,X+(x-panel.Left)*W/panel.Width,Y+(y-panel.Top)*H/panel.Height);
 }
 static bool Click(IBrowserHost host,int x,int y){
  if(x<X||y<Y||x>=X+W||y>=Y+H)return false;
  var p=new MouseEvent(x-X,y-Y,CefEventFlags.None);
  host.SendMouseMoveEvent(p,false);
  host.SendMouseClickEvent(p,MouseButtonType.Left,false,1);
  host.SendMouseClickEvent(p,MouseButtonType.Left,true,1);return true;
 }
 static int Test(string root){
  var loaded=new ManualResetEvent(false);
  using(var browser=new ChromiumWebBrowser(new Uri(Path.Combine(root,"index.html")).AbsoluteUri,automaticallyCreateBrowser:false)){
   browser.Size=new Size(W,H);browser.Paint+=Paint;
   browser.FrameLoadEnd+=(s,e)=>{if(e.Frame.IsMain)loaded.Set();};
   browser.CreateBrowser();
   if(!loaded.WaitOne(15000))throw new Exception("load timeout");
      var closed=new ManualResetEvent(false);
   browser.JavascriptMessageReceived+=(s,e)=>{if((e.Message as string)=="back")closed.Set();};
   browser.ExecuteScriptAsync(File.ReadAllText(Path.Combine(root,"inside.js")).Replace("chrome.webview.postMessage","CefSharp.PostMessage"));
   Thread.Sleep(800);
   Save("cef-first.png");
   Console.WriteLine("frames {0}, initial {1}",frames,Selected(335));
   if(!Selected(335))return 2;
   var times=new double[12];
   {var host=browser.GetBrowser().GetHost();
    host.SetFocus(true);
    if(Click(host,X-1,Y+492))return 3;
    for(int i=0;i<times.Length;i++){
     int y=i%2==0?492:335;
     lock(gate){goal=y;input.Restart();}
     Click(host,X+110,Y+y);
     if(!updated.WaitOne(3000)){Save("miss.png");return 4;}
     times[i]=latency;
     Console.WriteLine("click {0} {1:F1}ms",y,latency);
     Thread.Sleep(180);
     if(i==0)Save("cef-selected.png");
    }
   }
   var wheel=browser.GetBrowser().GetHost();
   wheel.SendMouseWheelEvent(new MouseEvent(115,340,CefEventFlags.None),0,-240);
   Thread.Sleep(500);
   var scroll=browser.EvaluateScriptAsync("document.getElementById('list').scrollTop").Result;
   Console.WriteLine("scrollTop "+scroll.Result);
   if(!scroll.Success||Convert.ToDouble(scroll.Result)<=0)return 5;
   // Map a logical game point in a scaled panel to its fixed rendering surface.
   var panel=new Rectangle(590,108,355,483);
   if(ScaledClick(wheel,panel,589,125))return 6;
   if(!ScaledClick(wheel,panel,895,130)||!closed.WaitOne(2000))return 7;
   Console.WriteLine("scaled close PASS");
   Array.Sort(times);
   Console.WriteLine("PASS median {0:F1}ms max {1:F1}ms canvas avg {2:F2}ms frames {3}",(times[5]+times[6])/2,times[11],cost/frames,frames);
  }
  return 0;
 }
 [STAThread]static int Main(string[] args){
  Directory.SetCurrentDirectory(AppDomain.CurrentDomain.BaseDirectory);Console.WriteLine("init");var settings=new CefSettings();settings.LogFile=Path.GetFullPath("osr.log");settings.LogSeverity=LogSeverity.Fatal;settings.Locale="zh-CN";settings.WindowlessRenderingEnabled=true;
  settings.CefCommandLineArgs["disable-gpu"]="1";
  settings.CefCommandLineArgs["disable-background-networking"]="1";
  settings.RootCachePath=Path.GetFullPath("cef-cache");
  if(!Cef.Initialize(settings))return 10;
  Console.WriteLine("initialized");try{return Test(Path.GetFullPath(args[0]));}catch(Exception e){Console.WriteLine(e);return 11;}finally{Cef.Shutdown();}
 }
}




