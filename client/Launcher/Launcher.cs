using System;
using System.IO;
using System.Text;
using System.Collections.Generic;
using System.Drawing;
using System.Diagnostics;
using System.Windows.Forms;
using System.Threading;
using System.Linq;
using System.Net;
using System.Runtime.InteropServices;
using System.Security.Cryptography;
using System.Web.Script.Serialization;

public class Realm {
 public string name {get;set;}
 public string ip {get;set;}
 public bool registration {get;set;}
 public int port {get;set;}
 public override string ToString(){return name;}
}
public class Settings {
 public Realm[] servers {get;set;}
 public string defaultProfile {get;set;}
}
class DpiWindow:Form {
 protected static readonly Color teal=Color.FromArgb(18,99,108),navy=Color.FromArgb(23,50,72);
 readonly List<Action<float>> layout=new List<Action<float>>();
 protected void Place(Control control,int x,int y,int w,int h,float pixels,bool bold=false){
  Controls.Add(control);
  Font own=null;
  layout.Add(scale=>{
   var old=own;
   own=new Font("Microsoft YaHei UI",pixels*scale,bold?FontStyle.Bold:FontStyle.Regular,GraphicsUnit.Pixel);
   control.Font=own;
   if(old!=null)old.Dispose();
   control.Bounds=Rectangle.Round(new RectangleF(x*scale,y*scale,w*scale,h*scale));
  });
  control.Disposed+=(s,e)=>{if(own!=null)own.Dispose();};
 }
 protected Label Caption(string text,int x,int y,int width,int height,float pixels,Color color,bool bold=false){
  var l=new Label{Text=text,ForeColor=color,TextAlign=ContentAlignment.MiddleLeft,UseMnemonic=false};
  Place(l,x,y,width,height,pixels,bold);return l;
 }
 protected void ResizeForDpi(float dpi){
  float scale=dpi/96f;
  SuspendLayout();
  ClientSize=Size.Round(new SizeF(408*scale,344*scale));
  foreach(var apply in layout)apply(scale);
  ResumeLayout(true);
 }
 protected override void WndProc(ref Message m){
  if(m.Msg==0x02E0 && layout!=null && layout.Count>0){
   var rect=(System.Drawing.Point)Marshal.PtrToStructure(m.LParam,typeof(System.Drawing.Point));
   ResizeForDpi(m.WParam.ToInt32()&65535);
   Location=rect;
   m.Result=IntPtr.Zero;return;
  }
  base.WndProc(ref m);
 }
}
class Launcher:DpiWindow {
 static readonly string root=AppDomain.CurrentDomain.BaseDirectory;
 static readonly string game=Path.Combine(root,"Game"),ini=Path.Combine(game,"config.ini");
 static readonly string[] ids={"cef","classic","wide","large","embedded"};
 static readonly string[] modes={"现代界面 · CEF     1280 × 800","经典界面     1000 × 700","宽屏     1600 × 900","大字     1280 × 800","内嵌 · WebView2     1280 × 800"};

 ComboBox server=new ComboBox(),profile=new ComboBox();
 Label endpoint=new Label();
 [DllImport("kernel32.dll",CharSet=CharSet.Unicode,SetLastError=true)]
 static extern bool WritePrivateProfileString(string section,string key,string value,string file);
 [DllImport("kernel32.dll",CharSet=CharSet.Unicode)]
 static extern int GetPrivateProfileString(string section,string key,string def,StringBuilder value,int size,string file);
 static string Read(string key){
  var b=new StringBuilder(256);GetPrivateProfileString("Option",key,"",b,b.Capacity,ini);return b.ToString();
 }
 static void Set(string key,string value){
  if(!WritePrivateProfileString("Option",key,value,ini)||Read(key)!=value)throw new IOException("无法保存游戏配置 "+key);
 }
 static Settings LoadSettings(){
  var c=new JavaScriptSerializer().Deserialize<Settings>(File.ReadAllText(Path.Combine(root,"servers.json")));
  if(c==null||c.servers==null||c.servers.Length==0||Array.IndexOf(ids,c.defaultProfile)<0)throw new Exception("请检查 servers.json 的服务器列表和默认预设。");
  foreach(var r in c.servers){
   IPAddress a;
   if(r==null||String.IsNullOrWhiteSpace(r.name)||r.port<1||r.port>65535||!IPAddress.TryParse(r.ip,out a)||a.AddressFamily!=System.Net.Sockets.AddressFamily.InterNetwork||a.ToString()!=r.ip)throw new Exception("请填写完整 IPv4 地址和 1 到 65535 的端口。");
  }
  return c;
 }
 static string Hash(string file){
  if(!File.Exists(file))return "-";
  using(var h=SHA256.Create())using(var f=File.OpenRead(file))return BitConverter.ToString(h.ComputeHash(f)).Replace("-","").ToLowerInvariant();
 }
 static bool Running(){return Process.GetProcessesByName("GameNew").Length!=0;}
 static void Apply(int index,Realm realm){
  if(Running())throw new Exception("请先正常退出正在运行的游戏。");
  if(!File.Exists(ini))throw new Exception("找不到 Game\\config.ini。");
  var changes=new List<string[]>();
  using(var reader=new StreamReader(typeof(Launcher).Assembly.GetManifestResourceStream("profiles.tsv"))){
   string line;
   while((line=reader.ReadLine())!=null){
    var row=line.Split('\t');
    string dst=Path.Combine(game,row[0]),want=row[index+1],old=Hash(dst);
    if(old==want)continue;
    if(!row.Skip(1).Contains(old))throw new Exception("文件已被更新或缺失，请先核对 "+row[0]);
    string src=Path.Combine(root,"Profiles",want);
    if(want!="-"&&Hash(src)!=want)throw new Exception("预设文件缺失或损坏 "+row[0]);
    changes.Add(new[]{dst,old,want});
   }
  }
  var orig=File.ReadAllBytes(ini);
  var undo=new Stack<string[]>();
  try{
   foreach(var change in changes){
    if(change[1]!="-"){
     using(var f=File.Open(change[0],FileMode.Open,FileAccess.ReadWrite,FileShare.None)){}
     if(Hash(Path.Combine(root,"Profiles",change[1]))!=change[1])throw new Exception("旧预设缺失，无法安全切换。");
    }
   }
   foreach(var change in changes){undo.Push(change);Replace(change[0],change[2]);}
   string port=realm.port.ToString();
   if(Read("SERVER")!=realm.ip||Read("PORT")!=port){
    Set("PASSWORD","");Set("LOGIN","");Set("SERVER",realm.ip);Set("PORT",port);
   }
   if(!File.Exists(Path.Combine(game,"GameNew.exe")))throw new Exception("找不到 GameNew.exe。");
  } catch {
   while(undo.Count>0){var change=undo.Pop();Replace(change[0],change[1]);}
   if(!File.ReadAllBytes(ini).SequenceEqual(orig))File.WriteAllBytes(ini,orig);
   throw;
  }
 }
 static void Replace(string file,string hash){
  if(hash=="-"){File.Delete(file);return;}
  string tmp=file+"."+Guid.NewGuid().ToString("N")+".tmp";
  try{
   File.Copy(Path.Combine(root,"Profiles",hash),tmp);
   if(File.Exists(file))File.Replace(tmp,file,null);else File.Move(tmp,file);
  }finally{if(File.Exists(tmp))File.Delete(tmp);}
 }
 static ProcessStartInfo StartInfo(int index){
  var info=new ProcessStartInfo(Path.Combine(game,"GameNew.exe"),"-h forheros"){WorkingDirectory=game,UseShellExecute=false};
  if(index==2)info.EnvironmentVariables["__COMPAT_LAYER"]="HIGHDPIAWARE";
  if(index==3)info.EnvironmentVariables.Remove("__COMPAT_LAYER");
  return info;
 }
 Launcher(Settings c){
  AutoScaleMode=AutoScaleMode.None;Text="英雄岛启动器";
  StartPosition=FormStartPosition.CenterScreen;MaximizeBox=false;FormBorderStyle=FormBorderStyle.FixedSingle;ShowIcon=false;
  BackColor=Color.FromArgb(247,249,250);
  var muted=Color.FromArgb(83,101,118);
  Caption("英雄岛",21,13,124,39,24,navy,true);
  var note=Caption("进入游戏后登录账号",151,17,235,34,13,muted);
  note.TextAlign=ContentAlignment.MiddleRight;
  Caption("服务器",22,63,106,24,14,navy,true);
  endpoint=Caption("",135,63,251,24,13,teal);endpoint.TextAlign=ContentAlignment.MiddleRight;
  Caption("显示预设",22,138,180,24,14,navy,true);
  foreach(var b in new[]{server,profile}){
   b.DropDownStyle=ComboBoxStyle.DropDownList;
   b.AccessibleName=b==server?"服务器":"显示预设";
   Place(b,24,b==server?91:166,360,32,16);
  }
  var register=new Button{Text="注册账号",FlatStyle=FlatStyle.Flat,ForeColor=teal};
  register.Click+=(s,e)=>{using(var dlg=new RegisterDialog((Realm)server.SelectedItem))dlg.ShowDialog(this);};
  server.SelectedIndexChanged+=(s,e)=>{var r=(Realm)server.SelectedItem;register.Enabled=r.registration&&r.ip=="127.0.0.1"&&r.port==4203;endpoint.Text=r.ip+":"+r.port;};
  server.Items.AddRange(c.servers);server.SelectedIndex=0;
  var detail=Caption("",22,201,364,24,13,muted);
  profile.SelectedIndexChanged+=(s,e)=>{detail.Text=profile.SelectedIndex==0?"包含新版传送和 BOSS 面板":"切换到现代界面（CEF）可使用新版面板";};
  profile.Items.AddRange(modes);profile.SelectedIndex=Array.IndexOf(ids,c.defaultProfile);
  var start=new Button{Text="启动游戏",BackColor=teal,ForeColor=Color.White,FlatStyle=FlatStyle.Flat};
  start.FlatAppearance.BorderSize=0;Place(register,24,243,110,46,14);Place(start,146,243,238,46,16,true);AcceptButton=start;
  var footer=Caption("服务器列表可在 servers.json 中编辑",22,298,364,28,12,muted);
  footer.TextAlign=ContentAlignment.MiddleCenter;
  using(var graphics=Graphics.FromHwnd(IntPtr.Zero))ResizeForDpi(graphics.DpiX);
  start.Click+=(s,e)=>{
   try{
    start.Enabled=false;UseWaitCursor=true;
    int i=profile.SelectedIndex;Apply(i,(Realm)server.SelectedItem);
    Process.Start(StartInfo(i));Close();
   }catch(Exception err){MessageBox.Show(err.Message,"启动失败");}
   finally{UseWaitCursor=false;start.Enabled=true;}
  };
 }
 [STAThread] static int Main(string[] args){
  bool test=args.Length==1&&args[0]=="--check";
  try{
   bool acquired;
   using(var mutex=new Mutex(true,"Local\\IslandLauncherProfilesV1",out acquired)){
    if(!acquired)throw new Exception("启动器已经打开。");
    var cfg=LoadSettings();
    Application.EnableVisualStyles();Application.SetCompatibleTextRenderingDefault(false);
    using(var app=new Launcher(cfg)){
     if(test){
      if(!File.Exists(Path.Combine(root,"launcher-test.flag")))throw new Exception("请在独立测试目录验证。");
      var r=new Realm{name="test",ip="192.0.2.7",port=4321};
      foreach(int i in new[]{0,1,2,3,4,0}){
       Apply(i,r);
       if(Read("SERVER")!=r.ip||Read("PORT")!="4321")throw new Exception("INI");
       File.AppendAllText(Path.Combine(root,"check.txt"),ids[i]+" "+Hash(Path.Combine(game,"MapView.dll"))+"\r\n");
      }
      Apply(0,cfg.servers[0]);return 0;
     }
     Application.Run(app);
    }
   }
   return 0;
  }catch(Exception e){if(test)File.WriteAllText(Path.Combine(root,"check-error.txt"),e.ToString());else MessageBox.Show(e.Message,"英雄岛");return 1;}
 }
}
sealed class RegisterDialog:DpiWindow {
 internal static int Send(string name,string password){
  var req=(HttpWebRequest)WebRequest.Create("http://127.0.0.1:14203/register");
  req.Proxy=null;req.AllowAutoRedirect=false;req.Method="POST";
  req.ContentType="application/json";req.Headers["X-Island"]="launcher";
  req.Timeout=15000;req.ReadWriteTimeout=15000;
  byte[] bytes=Encoding.UTF8.GetBytes(new JavaScriptSerializer().Serialize(new {name,password}));
  req.ContentLength=bytes.Length;
  try{
   using(var stream=req.GetRequestStream())stream.Write(bytes,0,bytes.Length);
   using(var response=(HttpWebResponse)req.GetResponse())return (int)response.StatusCode;
  }catch(WebException e){
   using(var r=e.Response as HttpWebResponse)return r==null?0:(int)r.StatusCode;
  }finally{Array.Clear(bytes,0,bytes.Length);}
 }
 internal RegisterDialog(Realm realm){
  Text="注册账号";AutoScaleMode=AutoScaleMode.None;StartPosition=FormStartPosition.CenterParent;
  MaximizeBox=MinimizeBox=ShowIcon=ShowInTaskbar=false;FormBorderStyle=FormBorderStyle.FixedDialog;
  BackColor=Color.FromArgb(247,249,250);
  var muted=Color.FromArgb(83,101,118);
  Caption("注册账号",21,12,148,40,22,navy,true);
  var target=Caption(realm.name,175,16,210,32,13,teal);
  target.TextAlign=ContentAlignment.MiddleRight;target.AutoEllipsis=true;
  Caption("账号用小写字母开头，限 4–16 位小写字母或数字",21,57,366,22,12,muted);
  Caption("密码限 8–16 位字母或数字，请使用测试专用密码",21,80,366,22,12,muted);
  var fields=new TextBox[3];
  string[] labels={"账号","密码","确认密码"};
  for(int i=0;i<3;i++){
   Caption(labels[i],22,114+43*i,73,30,14,navy,true);
   fields[i]=new TextBox{MaxLength=16,UseSystemPasswordChar=i>0,AccessibleName=labels[i],ImeMode=ImeMode.Disable};
   Place(fields[i],100,115+43*i,284,30,16);
  }
  var status=Caption("",21,235,366,27,12,Color.Firebrick);
  var cancel=new Button{Text="取消",DialogResult=DialogResult.Cancel,FlatStyle=FlatStyle.Flat,ForeColor=teal};
  var submit=new Button{Text="创建账号",FlatStyle=FlatStyle.Flat,BackColor=teal,ForeColor=Color.White};
  submit.FlatAppearance.BorderSize=0;
  Place(cancel,24,274,100,44,14);Place(submit,136,274,248,44,15,true);
  AcceptButton=submit;CancelButton=cancel;
  using(var g=Graphics.FromHwnd(IntPtr.Zero))ResizeForDpi(g.DpiX);
  FormClosing+=(s,e)=>{if(!submit.Enabled&&e.CloseReason==CloseReason.UserClosing)e.Cancel=true;};
  submit.Click+=(s,e)=>{
   var name=fields[0].Text;var pass=fields[1].Text;
   if(!System.Text.RegularExpressions.Regex.IsMatch(name,@"\A[a-z][a-z0-9]{3,15}\z")||name.StartsWith("yxdplayerbot",StringComparison.Ordinal)){status.Text="请检查账号格式，或换一个账号。";return;}
   if(!System.Text.RegularExpressions.Regex.IsMatch(pass,@"\A[A-Za-z0-9]{8,16}\z")){status.Text="请检查密码长度和字符。";return;}
   if(pass!=fields[2].Text){status.Text="两次输入的密码不一致。";return;}
   submit.Enabled=cancel.Enabled=false;foreach(var f in fields)f.Enabled=false;
   status.ForeColor=teal;status.Text="正在创建账号…";
   var worker=new System.ComponentModel.BackgroundWorker();
   worker.DoWork+=(a,b)=>{b.Result=Send(name,pass);};
   worker.RunWorkerCompleted+=(a,b)=>{
    int code=b.Error==null?(int)b.Result:0;
    worker.Dispose();submit.Enabled=cancel.Enabled=true;foreach(var f in fields)f.Enabled=true;
    fields[1].Clear();fields[2].Clear();
    if(code==201){MessageBox.Show(this,"账号已创建，请启动游戏并在游戏内登录。","注册成功");DialogResult=DialogResult.OK;return;}
    status.ForeColor=Color.Firebrick;
    status.Text=code==409?"账号已存在，请换一个。":code==429?"请求过于频繁，请稍后再试。":code==400?"请检查账号和密码格式。":"暂时无法确认注册结果，请检查测试服和注册服务。";
   };
   worker.RunWorkerAsync();
  };
 }
}
