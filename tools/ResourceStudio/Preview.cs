using System;
using System.Drawing;
using System.Windows.Forms;
using System.Reflection;
class Preview {
 [STAThread] static void Main(string[] args){
  Application.EnableVisualStyles();Application.SetCompatibleTextRenderingDefault(false);
  using(var w=new Studio(args[0])){
   w.Opacity=0;w.ShowInTaskbar=false;w.Show();Application.DoEvents();
   using(var b=new Bitmap(w.Width,w.Height)){
    w.DrawToBitmap(b,new Rectangle(0,0,b.Width,b.Height));
    using(var p=new Bitmap(b,b.Width/2,b.Height/2))p.Save("preview.png");
   }
   const BindingFlags flags=BindingFlags.Instance|BindingFlags.NonPublic;
   var frames=(ListBox)typeof(Studio).GetField("frames",flags).GetValue(w);
   var draw=typeof(Studio).GetField("bitmap",flags);
   if(frames.Items.Count>=3){
    ((Bitmap)draw.GetValue(w)).SetPixel(0,0,Color.Magenta);
    typeof(Studio).GetMethod("Changed",flags).Invoke(w,null);
    frames.SelectedIndex=2;frames.SelectedIndex=0;
    if(((Bitmap)draw.GetValue(w)).GetPixel(0,0).ToArgb()!=Color.Magenta.ToArgb())throw new Exception("Edit lost");
    typeof(Studio).GetMethod("Restore",flags).Invoke(w,null);
    if(((Bitmap)draw.GetValue(w)).GetPixel(0,0).ToArgb()==Color.Magenta.ToArgb())throw new Exception("Restore failed");
    Console.WriteLine("Edit, switch and restore OK");
   }
  }
 }
}
