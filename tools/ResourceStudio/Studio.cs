using System;
using System.IO;
using System.Linq;
using System.Collections.Generic;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Windows.Forms;
using System.Diagnostics;

class Surface:Panel {public Surface(){DoubleBuffered=true;ResizeRedraw=true;}}
class Studio:Form {
 static Color Ink=Color.FromArgb(25,46,65),Mint=Color.FromArgb(0,118,113),Paper=Color.FromArgb(242,246,249),Gray=Color.FromArgb(82,103,122);
 const string Pictures="图片|*.png;*.bmp;*.tga;*.jpg;*.jpeg";
 const string All="游戏资源|*.fsp;*.sfp;*.mfp;*.msp;*.png;*.bmp;*.tga;*.jpg;*.jpeg";
 const string Sample="示例动作.msp";
 readonly TextBox search=new TextBox();
 readonly ListBox list=new ListBox(),frames=new ListBox();
 readonly Surface view=new Surface();
 readonly Timer timer=new Timer{Interval=125};
 readonly ComboBox zoom=new ComboBox(),speed=new ComboBox();
 readonly Label location=new Label(),title=new Label(),meta=new Label(),count=new Label(),status=new Label(),side=new Label();
 readonly Button play=new Button(),brush=new Button(),erase=new Button(),swatch=new Button(),undo=new Button(),save=new Button();
 readonly List<Action<int,int>> place=new List<Action<int,int>>();
 readonly List<object> entries=new List<object>();
 readonly Stack<Bitmap> history=new Stack<Bitmap>();
 Archive archive;Archive.Item item;
 string source,ext;
 Sprite sprite;
 Bitmap bitmap;
 bool dirty,editing,drawing,loading,busy;
 int tool;
 Rectangle target;
 Color color=Color.FromArgb(233,74,60);
 float scale;
 int D(int a){return (int)Math.Round(a*scale);}
 T At<T>(T c,string text,int x,int y,int w,int h,int size=10,bool bold=false) where T:Control {
  c.Text=text;c.Font=new Font("Microsoft YaHei UI",size, bold?FontStyle.Bold:FontStyle.Regular,GraphicsUnit.Point);
  c.ForeColor=Ink;
  place.Add((width,height)=>c.SetBounds(D(x<0?width+x:x),D(y<0?height+y:y),D(w<=0?width+w:w),D(h<=0?height+h:h)));
  Controls.Add(c);
  if(c is Label){var l=c as Label;l.TextAlign=ContentAlignment.MiddleLeft;l.AutoEllipsis=true;l.UseMnemonic=false;}
  if(c is ListBox){var l=c as ListBox;l.IntegralHeight=false;l.BorderStyle=BorderStyle.None;l.HorizontalScrollbar=true;l.ItemHeight=D(27);l.DrawMode=DrawMode.OwnerDrawFixed;
   l.DrawItem+=(s,e)=>{
    if(e.Index<0||e.Index>=l.Items.Count)return;
    bool active=(e.State&DrawItemState.Selected)!=0;
    using(var fill=new SolidBrush(active?Color.FromArgb(214,241,237):Color.White))e.Graphics.FillRectangle(fill,e.Bounds);
    TextRenderer.DrawText(e.Graphics,Display(l.Items[e.Index]),l.Font,new Rectangle(D(9),e.Bounds.Top,l.ClientSize.Width-D(11),e.Bounds.Height),active?Mint:Ink,TextFormatFlags.VerticalCenter|TextFormatFlags.EndEllipsis|TextFormatFlags.NoPrefix);
   };
  }
  return c;
 }
 static string Display(object v){return v is string?Path.GetFileName((string)v):v.ToString();}
 Button Btn(string txt,int x,int y,int w,Action action,Button c=null,bool accent=false){
  c=At(c??new Button(),txt,x,y,w,34,10,true);c.FlatStyle=FlatStyle.Flat;c.FlatAppearance.BorderSize=0;
  c.BackColor=accent?Mint:Color.White;c.ForeColor=accent?Color.White:Ink;c.Cursor=Cursors.Hand;
  c.Click+=(s,e)=>Run(action);return c;
 }
 void Run(Action a){
  try{a();}catch(Exception e){Stop();status.Text=e.Message;MessageBox.Show(this,e.Message,"资源管理器",MessageBoxButtons.OK,MessageBoxIcon.Information);}
 }
 void LayoutNow(){
  int w=(int)Math.Round(ClientSize.Width/scale),h=(int)Math.Round(ClientSize.Height/scale);
  SuspendLayout();foreach(var apply in place)apply(w,h);ResumeLayout();view.Invalidate();
 }
 public Studio(string initial){
  AutoScaleMode=AutoScaleMode.None;using(var g=Graphics.FromHwnd(IntPtr.Zero))scale=g.DpiX/96f;
  Text="英雄岛 · 资源管理器";BackColor=Paper;StartPosition=FormStartPosition.CenterScreen;
  MinimumSize=new Size(D(960),D(590));
  ClientSize=new Size(Math.Min(D(1160),Screen.PrimaryScreen.WorkingArea.Width-D(32)),Math.Min(D(740),Screen.PrimaryScreen.WorkingArea.Height-D(76)));
  At(new Label(),"   英雄岛   /   资源管理器",0,0,244,64,14,true).BackColor=Ink;Controls[0].ForeColor=Color.White;
  Btn("打开文件",254,15,96,OpenDialog);Btn("浏览目录",360,15,96,Folder);
  Btn("图片制包",466,15,96,Create);Btn("导出全部", -244,15,103,ExportAll);
  Btn("另存为…",-130,15,110,SaveAs,save,true);
  Btn("导入同名",-357,15,103,Import);
  At(side,"资源列表",18,75,218,31,11,true);
  At(search,"",18,111,216,29);search.BorderStyle=BorderStyle.FixedSingle;
  At(list,"",18,148,216,-214);
  At(count,"",18,-65,216,29,9).ForeColor=Gray;
  At(title,"选择一个资源",254,74,-500,35,13,true);
  At(meta,"",254,109,-500,29,9).ForeColor=Gray;
  At(view,"",254,148,-500,-294);
  At(new Label(),"动作与帧",-225,75,204,31,11,true);
  Btn("播放",-225,110,96,Play,play,true);
  At(speed,"",-119,112,99,30);speed.DropDownStyle=ComboBoxStyle.DropDownList;
  speed.Items.AddRange(new object[]{"4 fps","8 fps","12 fps","16 fps","24 fps"});speed.SelectedIndex=1;
  speed.SelectedIndexChanged+=(s,e)=>timer.Interval=1000/new[]{4,8,12,16,24}[speed.SelectedIndex];
  At(frames,"",-225,148,205,-294);
  Btn("替换图片",-225,-132,97,Replace);Btn("导出 PNG",-119,-132,99,Export);
  Btn("还原当前帧",-225,-87,205,Restore);
  Btn("画笔",254,-132,65,()=>Tool(1),brush);Btn("橡皮",327,-132,65,()=>Tool(2),erase);
  Btn("",400,-132,42,Pick,swatch);swatch.BackColor=color;
  Btn("撤销",450,-132,66,Undo,undo);
  At(zoom,"",-349,-129,103,31);zoom.DropDownStyle=ComboBoxStyle.DropDownList;
  zoom.Items.AddRange(new object[]{"适应窗口","100%","200%","400%","800%","1600%"});zoom.SelectedIndex=0;
  zoom.SelectedIndexChanged+=(s,e)=>view.Invalidate();
  Btn("导出整组帧",254,-87,114,ExportFrames);
  Btn("提取单项",376,-87,96,ExtractOne);
  At(location,"",482,-86,-728,33,9).ForeColor=Gray;
  At(status,"",0,-34,0,34,9);status.BackColor=Ink;status.ForeColor=Color.White;
  search.TextChanged+=(s,e)=>Run(()=>RefreshList(null));
  search.Enter+=(s,e)=>{status.Text="    输入文件名筛选资源，清空后显示全部。";};
  list.SelectedIndexChanged+=(s,e)=>{if(!loading&&list.SelectedIndex>=0)Run(SelectEntry);};
  list.DoubleClick+=(s,e)=>{if(list.SelectedItem is string&&Path.GetExtension((string)list.SelectedItem).ToLowerInvariant()==".fsp")Run(()=>OpenPath((string)list.SelectedItem));};
  frames.SelectedIndexChanged+=(s,e)=>{if(!loading&&frames.SelectedIndex>=0)Run(ShowFrame);};
  timer.Tick+=(s,e)=>Run(()=>{
   var f=Current;if(f==null){Stop();return;}
   int n=frames.SelectedIndex+1;
   frames.SelectedIndex=n<sprite.Frames.Count&&sprite.Frames[n].Group==f.Group?n:frames.SelectedIndex-f.Number;
  });
  view.Paint+=Draw;
  view.MouseDown+=(s,e)=>{if(bitmap!=null&&tool>0&&target.Contains(e.Location)){Stop();drawing=true;Remember((Bitmap)bitmap.Clone());view.Capture=true;PaintAt(e);}};
  view.MouseMove+=(s,e)=>{if(drawing)PaintAt(e);};
  view.MouseUp+=(s,e)=>{drawing=false;view.Capture=false;};
  view.MouseCaptureChanged+=(s,e)=>drawing=false;
  AllowDrop=true;DragEnter+=(s,e)=>e.Effect=e.Data.GetDataPresent(DataFormats.FileDrop)?DragDropEffects.Copy:DragDropEffects.None;
  DragDrop+=(s,e)=>Run(()=>OpenPath(((string[])e.Data.GetData(DataFormats.FileDrop))[0]));
  Resize+=(s,e)=>LayoutNow();LayoutNow();
  FormClosing+=(s,e)=>{if(busy||!Discard())e.Cancel=true;};
  FormClosed+=(s,e)=>{timer.Dispose();ClearPicture();if(archive!=null)archive.Dispose();};
  Shown+=(s,e)=>Run(()=>{if(File.Exists(initial)||Directory.Exists(initial))OpenPath(initial);else status.Text="    打开文件，或把资源包拖到窗口中。";});
 }
 Sprite.Frame Current{get{return frames.SelectedItem as Sprite.Frame;}}
 bool Discard(){Stop();return !dirty||MessageBox.Show(this,"当前修改还未另存，确定放弃吗？","未保存的修改",MessageBoxButtons.YesNo)==DialogResult.Yes;}
 protected override void OnPaint(PaintEventArgs e){
  base.OnPaint(e);using(var b=new SolidBrush(Ink))e.Graphics.FillRectangle(b,0,0,Width,D(64));
 }
 void Stop(){timer.Stop();play.Text="播放";view.Invalidate();}
 void Play(){if(timer.Enabled){Stop();return;}if(Current==null)return;Tool(0);timer.Start();play.Text="暂停";}
 void Tool(int n){Stop();tool=tool==n?0:n;brush.ForeColor=tool==1?Color.White:Ink;brush.BackColor=tool==1?Mint:Color.White;erase.ForeColor=tool==2?Color.White:Ink;erase.BackColor=tool==2?Mint:Color.White;view.Cursor=tool==0?Cursors.Default:Cursors.Cross;}
 void Pick(){using(var d=new ColorDialog{Color=color,FullOpen=true})if(d.ShowDialog()==DialogResult.OK){color=d.Color;swatch.BackColor=color;if(tool!=1)Tool(1);}}
 void ClearPicture(){if(bitmap!=null)bitmap.Dispose();bitmap=null;foreach(var b in history)b.Dispose();history.Clear();editing=false;view.Invalidate();}
 void PaintAt(MouseEventArgs e){
  if(!target.Contains(e.Location)||bitmap==null)return;
  int x=(e.X-target.X)*bitmap.Width/target.Width,y=(e.Y-target.Y)*bitmap.Height/target.Height;
  bitmap.SetPixel(x,y,tool==1?color:Color.Transparent);Changed();
 }
 void Changed(){editing=dirty=true;view.Invalidate();status.Text="    有未保存的修改   ·   另存为新文件后生效。游戏帧会按 16 位色和调色板转换。";}
 void Undo(){if(history.Count>0){bitmap.Dispose();bitmap=history.Pop();Changed();}}
 void Draw(object sender,PaintEventArgs e){
  var g=e.Graphics;g.Clear(Color.FromArgb(220,228,235));
  int d=D(13);using(var b=new SolidBrush(Color.FromArgb(234,239,243)))for(int y=0;y<view.Height;y+=d)for(int x=y/d%2*d;x<view.Width;x+=2*d)g.FillRectangle(b,x,y,d,d);
  if(bitmap==null)return;
  int w=bitmap.Width,h=bitmap.Height,dx=0,dy=0;
  if(timer.Enabled&&Current!=null){
   var set=sprite.Frames.Where(f=>f.Group==Current.Group).ToArray();int x=set.Min(f=>f.X),y=set.Min(f=>f.Y);
   w=Math.Max(w,set.Max(f=>f.X+f.W)-x);h=Math.Max(h,set.Max(f=>f.Y+f.H)-y);dx=Current.X-x;dy=Current.Y-y;
  }
  double z=zoom.SelectedIndex<=0?Math.Min(12,Math.Min((view.Width-24.0)/w,(view.Height-24.0)/h)):1<<(zoom.SelectedIndex-1);
  target=new Rectangle((view.Width-(int)(w*z))/2+(int)(dx*z),(view.Height-(int)(h*z))/2+(int)(dy*z),Math.Max(1,(int)(bitmap.Width*z)),Math.Max(1,(int)(bitmap.Height*z)));
  g.InterpolationMode=InterpolationMode.NearestNeighbor;g.PixelOffsetMode=PixelOffsetMode.Half;
  g.DrawImage(bitmap,target,0,0,bitmap.Width,bitmap.Height,GraphicsUnit.Pixel);
 }
 void Remember(Bitmap b){
  int limit=Math.Max(1,Math.Min(32,16777216/(b.Width*b.Height)));
  if(history.Count>=limit){
   var old=history.ToArray();history.Clear();old[old.Length-1].Dispose();
   for(int i=old.Length-2;i>=0;i--)history.Push(old[i]);
  }
  history.Push(b);
 }
 void OpenDialog(){
  using(var d=new OpenFileDialog{Filter=All}){
   string res=Path.GetFullPath(Path.Combine(AppDomain.CurrentDomain.BaseDirectory,@"..\..\等级上限工作区\本地实测\统一客户端\Game\Data\Res"));
   if(Directory.Exists(res)&&Path.GetFileName(source)==Sample)d.InitialDirectory=res;
   if(d.ShowDialog()==DialogResult.OK)OpenPath(d.FileName);
  }
 }
 void Folder(){using(var d=new FolderBrowserDialog{Description="选择资源目录"})if(d.ShowDialog()==DialogResult.OK)OpenPath(d.SelectedPath);}
 void OpenPath(string path){
  if(!Discard())return;
  bool folder=Directory.Exists(path),fsp=!folder&&Path.GetExtension(path).ToLowerInvariant()==".fsp";
  var files=new List<object>();Archive next=null;
  if(fsp){next=new Archive(path);files.AddRange(next.Items.Skip(1).OrderBy(x=>x.Name));}
  else if(folder)files.AddRange(Directory.GetFiles(path).Where(x=>All.Split('|')[1].Split(';').Contains("*"+Path.GetExtension(x).ToLowerInvariant())).OrderBy(x=>x));
  else files.Add(path);
  if(archive!=null)archive.Dispose();archive=next;
  entries.Clear();entries.AddRange(files);dirty=false;item=null;sprite=null;source=path;
  ClearPicture();frames.Items.Clear();side.Text=fsp?Path.GetFileName(path):"资源列表";title.Text="选择一个资源";meta.Text="";location.Text=path;
  loading=true;search.Clear();loading=false;RefreshList(null);
 }
 void RefreshList(object unused){
  if(loading)return;
  loading=true;list.BeginUpdate();list.Items.Clear();
  foreach(var v in entries)if(Display(v).IndexOf(search.Text,StringComparison.OrdinalIgnoreCase)>=0)list.Items.Add(v);
  list.EndUpdate();loading=false;count.Text=list.Items.Count+" / "+entries.Count+" 项  ·  上方可搜索";
  if(list.Items.Count>0&&bitmap==null)list.SelectedIndex=0;
 }
 void Flush(){
  if(!editing)return;
  if(sprite!=null)sprite.Replace(Current,bitmap);
  else if(archive!=null)item.Change=Images.SaveImage(bitmap,ext);
  editing=false;frames.Invalidate();list.Invalidate();
 }
 void CommitItem(){
  Flush();
  if(archive!=null&&item!=null&&sprite!=null&&sprite.Frames.Any(f=>f.Change!=null))item.Change=sprite.Build();
  list.Invalidate();
 }
 void SelectEntry(){
  Stop();
  if(archive==null&&dirty){
   if(!Discard()){loading=true;list.SelectedItem=source;loading=false;return;}
   editing=false;
  }
  CommitItem();ClearPicture();sprite=null;frames.Items.Clear();play.Enabled=false;
  item=list.SelectedItem as Archive.Item;
  if(item==null){source=(string)list.SelectedItem;dirty=false;}
  string name=item==null?Path.GetFileName(source):item.Name;
  title.Text=name;ext=Path.GetExtension(name).ToLowerInvariant();location.Text=source;meta.Text="";
  if(ext==".fsp"){status.Text="    双击左侧资源包查看内部文件。";return;}
  byte[] data;
  if(item==null){Bytes.Need(new FileInfo(source).Length<=268435456);data=File.ReadAllBytes(source);}else data=archive.Get(item);
  if(new[]{".sfp",".mfp",".msp"}.Contains(ext)){
   sprite=new Sprite(data);frames.BeginUpdate();frames.Items.AddRange(sprite.Frames.ToArray());frames.EndUpdate();
   play.Enabled=sprite.Frames.Count>1;frames.SelectedIndex=0;
  }else if(Pictures.Split('|')[1].Split(';').Contains("*"+ext)){
   bitmap=Images.Open(data,ext);UpdateInfo();
  }else status.Text="    此类型仅支持原文件导出。";
 }
 void ShowFrame(){
  if(editing&&bitmap!=null&&last!=null){sprite.Replace(last,bitmap);frames.Invalidate();}
  ClearPicture();last=Current;bitmap=sprite.Decode(Current);UpdateInfo();
 }
 Sprite.Frame last;
 void UpdateInfo(){
  string info=ext.TrimStart('.').ToUpperInvariant()+"    "+bitmap.Width+" × "+bitmap.Height;
  if(Current!=null)info+="    偏移 "+Current.X+", "+Current.Y+"    共 "+frames.Items.Count+" 帧";
  meta.Text=info;view.Invalidate();status.Text=dirty?"    有未保存的修改，另存时不会覆盖原文件。":"    拖入文件可打开   ·   选择动作后点击播放   ·   画笔与橡皮按单个像素工作";
 }
 void Replace(){
  if(bitmap==null)return;Stop();
  using(var d=new OpenFileDialog{Filter=Pictures})if(d.ShowDialog()==DialogResult.OK){
   var next=Images.Open(File.ReadAllBytes(d.FileName),Path.GetExtension(d.FileName));
   if(next.Size!=bitmap.Size){next.Dispose();throw new Exception("替换图片尺寸必须为 "+bitmap.Width+" × "+bitmap.Height+"。");}
   Remember(bitmap);bitmap=next;Changed();
  }
 }
 void Restore(){
  if(bitmap==null)return;Stop();
  if(Current!=null){Current.Change=null;editing=false;ShowFrame();frames.Invalidate();}
  else{ClearPicture();bitmap=Images.Open(item==null?File.ReadAllBytes(source):archive.Get(item),ext);UpdateInfo();}
 }
 string Destination(string name,string extension){
  using(var d=new SaveFileDialog{FileName=Path.GetFileNameWithoutExtension(name)+"_新版"+extension,Filter=extension+" 文件|*"+extension,OverwritePrompt=false}){
   if(d.ShowDialog()!=DialogResult.OK)return null;
   if(File.Exists(d.FileName)||!String.Equals(Path.GetExtension(d.FileName),extension,StringComparison.OrdinalIgnoreCase))throw new Exception("请选择尚不存在的文件，扩展名须为 "+extension+"。");
   return d.FileName;
  }
 }
 void Background(string message,Action work,Action success){
  var worker=new System.ComponentModel.BackgroundWorker();
  busy=true;Enabled=false;UseWaitCursor=true;status.Text="    "+message;
  worker.DoWork+=(s,e)=>work();
  worker.RunWorkerCompleted+=(s,e)=>{
   busy=false;Enabled=true;UseWaitCursor=false;worker.Dispose();
   if(e.Error!=null)Run(()=>{throw e.Error;});else success();
  };
  worker.RunWorkerAsync();
 }
 void SaveAs(){
  Stop();if(archive==null&&bitmap==null)return;
  string path=Destination(source,archive==null?ext:".fsp");if(path==null)return;
  CommitItem();
  Action saved=()=>{dirty=false;status.Text="    已另存到 "+path;};
  if(archive!=null){Background("正在写入新的 FSP 包，请稍候…",()=>Bytes.Save(path,archive.Write),saved);return;}
  var bytes=sprite==null?Images.SaveImage(bitmap,ext):sprite.Build();
  Bytes.Save(path,s=>s.Write(bytes,0,bytes.Length));saved();
 }
 void Export(){
  Stop();if(bitmap==null)return;string p=Destination(title.Text,".png");if(p!=null){Bytes.Save(p,s=>bitmap.Save(s,System.Drawing.Imaging.ImageFormat.Png));status.Text="    已导出 "+p;}
 }
 void Import(){
  Stop();if(archive==null)throw new Exception("请先打开需要更新的 FSP 包，再选择包含同名资源的目录。");
  using(var d=new FolderBrowserDialog{Description="选取含有同名文件的文件夹，仅导入有变化的条目"}){
   if(d.ShowDialog()!=DialogResult.OK)return;
   CommitItem();
   var updates=new Dictionary<Archive.Item,byte[]>();long size=0;
   foreach(var e in archive.Items.Skip(1)){
    var path=Path.Combine(d.SelectedPath,e.Name);
    if(!File.Exists(path))continue;
    Bytes.Need(new FileInfo(path).Length<=268435456);
    var b=File.ReadAllBytes(path);
    if(b.SequenceEqual(archive.Get(e)))continue;
    size+=b.Length;if(size>268435456)throw new Exception("一次最多导入 256 MB 的改动，请分批处理。");
    string suffix=Path.GetExtension(path).ToLowerInvariant();
    if(new[]{".mfp",".msp",".sfp"}.Contains(suffix)){
     var test=new Sprite(b);
     foreach(var frame in test.Frames)using(test.Decode(frame)){}
    }else if(Pictures.Split('|')[1].Split(';').Contains("*"+suffix))using(Images.Open(b,suffix)){}
    else continue;
    updates.Add(e,b);
   }
   if(updates.Count==0)throw new Exception("未找到有变化的同名图片或动画。");
   if(MessageBox.Show(this,"替换 "+updates.Count+" 个同名资源？这些修改将在另存时写入新包。","批量导入",MessageBoxButtons.OKCancel)!=DialogResult.OK)return;
   foreach(var pair in updates)pair.Key.Change=pair.Value;
   dirty=true;list.Invalidate();
   if(item!=null&&updates.ContainsKey(item)){sprite=null;editing=false;loading=true;search.Clear();loading=false;RefreshList(null);list.SelectedItem=item;}
   status.Text="    已导入 "+updates.Count+" 个资源，请另存新包。";
  }
 }
 void ExtractOne(){
  Stop();
  if(archive==null||item==null)throw new Exception("此功能用于从 FSP 里单独取出一个文件，请先选择包内条目。");
  CommitItem();
  using(var d=new SaveFileDialog{FileName=item.Name,OverwritePrompt=false}){
   if(d.ShowDialog()!=DialogResult.OK)return;
   var b=archive.Get(item);Bytes.Save(d.FileName,s=>s.Write(b,0,b.Length));status.Text="    已提取 "+d.FileName;
  }
 }
 void ExportFrames(){
  if(sprite==null){Export();return;}
  ExportToFolder(false);
 }
 void ExportAll(){ExportToFolder(archive!=null);}
 void ExportToFolder(bool package){
  Stop();if(sprite==null&&archive==null){Export();return;}
  using(var d=new FolderBrowserDialog{Description=!package?"选择动画帧 PNG 输出位置":"选择 FSP 解包位置（保留包内原格式）"}){
   if(d.ShowDialog()!=DialogResult.OK)return;
   string dest=Path.Combine(d.SelectedPath,Path.GetFileNameWithoutExtension(package?source:title.Text)+"_导出_"+DateTime.Now.ToString("yyyyMMdd_HHmmss"));
   CommitItem();
   Background("正在导出资源，请稍候…",()=>{
    if(package)archive.Extract(dest);
    else{
     Directory.CreateDirectory(dest);
     foreach(var f in sprite.Frames)using(var b=sprite.Decode(f)){
      string p=Path.Combine(dest,String.Format("{0:000}_{1:0000}_x{2}_y{3}.png",f.Group+1,f.Number+1,f.X,f.Y));
      Bytes.Save(p,s=>b.Save(s,System.Drawing.Imaging.ImageFormat.Png));
     }
    }
   },()=>status.Text="    已导出到 "+dest);
  }
 }
 void Create(){
  Stop();using(var input=new OpenFileDialog{Multiselect=true,Filter=Pictures,Title="按文件名顺序制包，MSP 生成一个动作"}){
   if(input.ShowDialog()!=DialogResult.OK)return;
   using(var d=new SaveFileDialog{Filter="多帧动画|*.mfp|单动作组|*.msp|单帧图像|*.sfp",OverwritePrompt=false}){
    if(d.ShowDialog()!=DialogResult.OK)return;
    string suffix=Path.GetExtension(d.FileName).ToLowerInvariant();
    Bytes.Need(new[]{".sfp",".msp",".mfp"}.Contains(suffix)&&!File.Exists(d.FileName));
    byte[] b=Sprite.Create(input.FileNames.OrderBy(x=>x,StringComparer.OrdinalIgnoreCase).ToArray(),suffix);
    Bytes.Save(d.FileName,s=>s.Write(b,0,b.Length));OpenPath(d.FileName);
   }
  }
 }
 [STAThread] public static void Main(string[] args){
  Application.EnableVisualStyles();Application.SetCompatibleTextRenderingDefault(false);
  string sample=Path.Combine(AppDomain.CurrentDomain.BaseDirectory,Sample);
  using(var win=new Studio(args.Length==0?sample:args[0]))Application.Run(win);
 }
}
