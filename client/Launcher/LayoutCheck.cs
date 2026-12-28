using System;
using System.Drawing;
using System.IO;
using System.Reflection;
using System.Windows.Forms;
class LayoutCheck {
 [STAThread] static void Main(string[] args){
  Application.EnableVisualStyles();
  var asm=Assembly.LoadFrom(Path.GetFullPath(args.Length>0?args[0]:"../统一客户端/英雄岛启动器.exe"));
  var t=asm.GetType("Launcher");
  var c=t.GetMethod("LoadSettings",BindingFlags.NonPublic|BindingFlags.Static).Invoke(null,null);
  var r=asm.GetType("RegisterDialog");
  if(args.Length>1)Console.WriteLine("Invalid request HTTP "+r.GetMethod("Send",BindingFlags.NonPublic|BindingFlags.Static).Invoke(null,new object[]{"!","invalid"}));
  var realm=((Array)c.GetType().GetProperty("servers").GetValue(c,null)).GetValue(0);
  foreach(var type in new[]{t,r})
  using(var f=(Form)Activator.CreateInstance(type,BindingFlags.Instance|BindingFlags.NonPublic,null,new object[]{type==t?c:realm},null)){
   f.Opacity=0; f.ShowInTaskbar=false; f.Show(); Console.WriteLine("Initial: "+f.ClientSize);
   foreach(int dpi in new[]{96,120,144,192,96}){
    type.GetMethod("ResizeForDpi",BindingFlags.Instance|BindingFlags.NonPublic).Invoke(f,new object[]{(float)dpi});
    using(var b=new Bitmap(f.Width,f.Height)){
     f.DrawToBitmap(b,new Rectangle(0,0,b.Width,b.Height));
     foreach(Control x in f.Controls){
      if(!f.ClientRectangle.Contains(x.Bounds))throw new Exception(x.Text);
      if(x is Label && TextRenderer.MeasureText(x.Text,x.Font).Width>x.Width)throw new Exception(x.Text);
      foreach(Control y in f.Controls)if(x!=y&&x.Bounds.IntersectsWith(y.Bounds))throw new Exception(x.Text+" overlaps "+y.Text);
     }
     Console.WriteLine("PASS "+dpi+" "+f.ClientSize);
     b.Save(type.Name+"dpi"+dpi+".png");
    }
   }
  }
 }
}


