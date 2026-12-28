using System;
using System.IO;
using System.Linq;
using System.Drawing;
class Check:Bytes {
 static int frames=0,errors=0,files=0;
 static void Test(string name,byte[] b,bool all){
  try{
   var s=new Sprite(b);files++;
   foreach(var f in s.Frames){
    if(!all&&f.Number!=0)continue;
    using(var bitmap=s.Decode(f)){frames++;}
   }
  }catch(Exception e){if(errors++<8)Console.WriteLine(name+" "+e.Message+" "+e.StackTrace.Split('\n')[0]);}
 }
 public static int Main(string[] args){
  var root=args[0];string sample="示例动作.msp";
  int bundles=0,entries=0;
  string temp=Path.GetTempFileName();
  try{
   using(var a=new Archive(Path.Combine(root,"Res","bmp.fsp"))){
    var first=a.Items.First(x=>x.Name!=null&&x.Name.EndsWith(".sfp"));
    var original=new Sprite(a.Get(first));
    using(var pic=original.Decode(original.Frames[0])){
     pic.SetPixel(0,0,Color.Magenta);original.Replace(original.Frames[0],pic);
    }
    first.Change=original.Build();
    using(var output=File.Create(temp))a.Write(output);
    using(var copy=new Archive(temp)){
     Need(copy.Items.Count==a.Items.Count);
     for(int i=1;i<a.Items.Count;i++){
      Need(a.Items[i].Name==copy.Items[i].Name&&a.Get(a.Items[i]).SequenceEqual(copy.Get(copy.Items[i])));
     }
     Console.WriteLine("FSP roundtrip OK: "+(a.Items.Count-1));
    }
   }
  }finally{File.Delete(temp);}
  using(var big=new Archive(Path.Combine(root,"Res","Bodypart.fsp"))){
   var original=new Sprite(big.Get(big.Items[1]));
   var target=original.Frames[8];
   using(var bmp=original.Decode(target)){bmp.SetPixel(0,0,Color.Transparent);original.Replace(target,bmp);}
   var copy=new Sprite(original.Build());
   for(int i=0;i<copy.Frames.Count;i++){
    var x=original.Frames[i];var y=copy.Frames[i];
    Need(x.X==y.X&&x.Y==y.Y&&x.Group==y.Group);
    using(var p=original.Decode(x))using(var q=copy.Decode(y))Need(Sprite.Pixels(p).SequenceEqual(Sprite.Pixels(q)));
   }
   Console.WriteLine("MSP roundtrip OK: "+copy.Frames.Count);
  }
  Test(sample,File.ReadAllBytes(sample),true);
  foreach(string ext in new[]{".sfp",".mfp",".msp"}){
   var names=Directory.GetFiles("../sample","*.bmp").OrderBy(x=>x).Take(ext==".sfp"?1:3).ToArray();
   byte[] b=Sprite.Create(names,ext);
   var s=new Sprite(b);Need(s.Frames.Count==names.Length);
   using(var bmp=s.Decode(s.Frames.Last())){
    bmp.SetPixel(0,0,Color.Magenta);s.Replace(s.Frames.Last(),bmp);
    var rebuilt=new Sprite(s.Build());
    using(var pic=rebuilt.Decode(rebuilt.Frames.Last()))Need(pic.GetPixel(0,0).ToArgb()==Color.Magenta.ToArgb());
   }
   Test(ext,s.Build(),true);
  }
  foreach(var path in Directory.EnumerateFiles(root,"*",SearchOption.AllDirectories)){
   string ext=Path.GetExtension(path).ToLowerInvariant();
   if(ext==".fsp"){
    try{using(var a=new Archive(path)){
     bundles++;entries+=a.Items.Count-1;
     var item=a.Items.Skip(1).FirstOrDefault();
     if(item!=null&&item.Name.EndsWith("fp",StringComparison.OrdinalIgnoreCase))Test(item.Name,a.Get(item),false);
     if(item!=null&&item.Name.EndsWith(".msp"))Test(item.Name,a.Get(item),true);
    }}catch(Exception e){if(errors++<8)Console.WriteLine(path+" "+e.Message);}
   }else if(new[]{".msp",".sfp",".mfp"}.Contains(ext))Test(path,File.ReadAllBytes(path),true);
  }
  Console.WriteLine("bundles="+bundles+" entries="+entries+" files="+files+" frames="+frames+" errors="+errors);return errors;
 }
}
