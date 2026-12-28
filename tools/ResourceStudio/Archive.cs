using System;
using System.IO;
using System.Text;
using System.Collections.Generic;
using System.Linq;

class Bytes {
 public static int I(byte[] b,int p){return BitConverter.ToInt32(b,p);}
 public static int U(byte[] b,int p){return BitConverter.ToUInt16(b,p);}
 public static void Put(byte[] b,int p,int v){BitConverter.GetBytes(v).CopyTo(b,p);}
 public static void Word(byte[] b,int p,int v){BitConverter.GetBytes(checked((ushort)v)).CopyTo(b,p);}
 public static void Need(bool ok){if(!ok)throw new InvalidDataException("资源结构不受支持或文件不完整。");}
 public static void Save(string name,Action<Stream> write){
  string tmp=name+"."+Guid.NewGuid().ToString("N")+".tmp";
  using(var f=new FileStream(tmp,FileMode.CreateNew,FileAccess.Write)){
   try{write(f);}catch{f.Close();File.Delete(tmp);throw;}
  }
  try{File.Move(tmp,name);}finally{if(File.Exists(tmp))File.Delete(tmp);}
 }
}
sealed class Archive:Bytes,IDisposable {
 public class Item{
  public string Name;
  public byte[] Header,Change;
  public override string ToString(){return (Change==null?"":"●  ")+Name;}
 }
 public readonly List<Item> Items=new List<Item>();
 public readonly string Source;
 FileStream input;
 byte[] head,map;
 static byte[] Read(Stream s,int pos,int size){
  Need(pos>=0&&size>=0&&size<=268435456&&pos<=s.Length-size);
  s.Position=pos;var b=new byte[size];int done=0;
  while(done<size){int n=s.Read(b,done,size-done);Need(n>0);done+=n;}return b;
 }
 public void Dispose(){if(input!=null)input.Dispose();}
 public Archive(string file){
  Source=file;
  try{
   input=File.Open(file,FileMode.Open,FileAccess.Read,FileShare.Read);
   head=Read(input,0,28);int count=I(head,8),at=I(head,16);
   Need(I(head,0)==0x4b434150&&count>=1&&count<=150000&&at>=100&&input.Length==at+68L*count);
   map=Read(input,at,count*68);
   var names=new HashSet<string>(StringComparer.OrdinalIgnoreCase);
   for(int i=0;i<count;i++){
    int p=I(map,i*68+64);byte[] h=Read(input,p,72);
    Need(p>=28&&I(h,0)==0x4b434c42&&I(h,4)==1&&I(h,64)==(i==0?0:1));
    if(i==0){Items.Add(new Item{Header=h});continue;}
    string name=Encoding.GetEncoding(936).GetString(map,68*i,64).Split('\0')[0];
    Need(name.Length>0&&name.IndexOfAny(Path.GetInvalidFileNameChars())<0&&name.TrimEnd(' ','.')==name&&names.Add(name));
    Need(I(h,8)==0&&I(h,44)==I(h,48)&&I(h,48)>=0&&I(h,52)==p+72&&p+72L+I(h,48)<=at);
    Items.Add(new Item{Name=name,Header=h});
   }
  }catch{Dispose();throw;}
 }
 public byte[] Get(Item e){return e.Change??Read(input,I(e.Header,52),I(e.Header,48));}
 public void Extract(string folder){
  Need(!Directory.Exists(folder));Directory.CreateDirectory(folder);
  foreach(var e in Items.Skip(1)){
   Need(!System.Text.RegularExpressions.Regex.IsMatch(e.Name,@"^(con|prn|aux|nul|com\d|lpt\d)(\.|$)",System.Text.RegularExpressions.RegexOptions.IgnoreCase));
   var b=Get(e);Save(Path.Combine(folder,e.Name),s=>s.Write(b,0,b.Length));
  }
 }
 public void Write(Stream f){
  var table=(byte[])map.Clone();var header=(byte[])head.Clone();
  int pos=28;
  for(int i=0;i<Items.Count;i++){
   Put(table,68*i+64,pos);
   pos=checked(pos+72+(Items[i].Change==null?I(Items[i].Header,48):Items[i].Change.Length));
  }
  Put(header,12,28);Put(header,16,pos);f.Write(header,0,28);
  for(int i=0;i<Items.Count;i++){
   var e=Items[i];var b=(byte[])e.Header.Clone();int p=checked((int)f.Position);
   Need(p==I(table,i*68+64));
   Put(b,56,i==0?0:I(table,(i-1)*68+64));Put(b,60,i+1==Items.Count?0:I(table,(i+1)*68+64));
   byte[] data=i==0?new byte[0]:Get(e);
   Put(b,44,data.Length);Put(b,48,data.Length);Put(b,52,i==0?0:p+72);
   f.Write(b,0,72);f.Write(data,0,data.Length);
  }
  f.Write(table,0,table.Length);
 }
}
