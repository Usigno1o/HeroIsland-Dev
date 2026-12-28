using System;
using System.IO;
using System.Linq;
using System.Drawing;
using System.Drawing.Imaging;
using System.Collections.Generic;
using System.Runtime.InteropServices;

sealed class Sprite:Bytes {
 public class Frame {
  public int Group,Number,Start,Size,X,Y,W,H,Index;
  public byte[] Change;
  public override string ToString(){return (Change!=null?"● ":"")+"动画 "+(Group+1).ToString("00")+"     帧 "+(Number+1).ToString("000");}
 }
 public List<Frame> Frames=new List<Frame>();
 byte[] data;
 int start,groups,index,table,shared;
 public Sprite(byte[] b){
  data=b;Need(b.Length>=20);
  if(U(b,0)==0x4647){
   Need(b.Length==I(b,2));Frames.Add(new Frame{W=I(b,6),H=I(b,10),Size=b.Length});return;
  }
  Need(I(b,0)==0x4b414550&&b[8]>=3&&b[8]<=6&&b[9]==8&&U(b,10)==256);
  bool multi=b[8]>=5;start=I(b,4);groups=multi?I(b,24):1;
  int n=I(b,multi?28:24);
  Need(n>0&&n<=150000&&groups>0&&groups<=150000);
  shared=U(b,18);index=16+U(b,16);table=index+(multi?groups*12:0);
  Need(shared<=256&&index==(multi?32:28)+shared*2&&table+16*n==start&&start<=b.Length);
  for(int g=0;g<groups;g++){
   int a=index+g*12, count=multi?I(b,a):n,offset=multi?I(b,a+8):0;
   Need(count>=0&&count<=n-Frames.Count&&(!multi||I(b,a+4)==Frames.Count));
   for(int i=0;i<count;i++){
    int p=table+16*Frames.Count;
    var f=new Frame{Group=g,Number=i,Index=p,Start=checked(start+offset+I(b,p)),Size=I(b,p+4),X=U(b,p+8),Y=U(b,p+10),W=U(b,p+12),H=U(b,p+14)};
    Need(f.Start>=start&&f.Size>=0&&f.Start<=b.Length-f.Size);Frames.Add(f);
   }
  }
  Need(Frames.Count==n);
 }
 static int RGB(int v){int r=v>>11,g=v>>5&63,b=v&31;return ((r*255/31)<<16)|((g*255/63)<<8)|(b*255/31);}
 static int Color16(int argb){return ((argb>>8)&0xf800)|((argb>>5)&0x7e0)|((argb>>3)&31);}
 int[] Palette(byte[] buf,int s){
  int n=buf[s+14],p=s+20;
  if(n==0){buf=data;p=index-shared*2;n=shared;}
  Need(n>0&&n<=256);
  return Enumerable.Range(0,n).Select(i=>RGB(U(buf,p+2*i))).ToArray();
 }
 public static Bitmap Picture(int w,int h,int[] pixels){
  var bmp=new Bitmap(w,h,PixelFormat.Format32bppArgb);
  var l=bmp.LockBits(new Rectangle(0,0,w,h),ImageLockMode.WriteOnly,bmp.PixelFormat);
  Marshal.Copy(pixels,0,l.Scan0,pixels.Length);bmp.UnlockBits(l);return bmp;
 }
 public static int[] Pixels(Bitmap bmp){
  int[] a=new int[checked(bmp.Width*bmp.Height)];
  var l=bmp.LockBits(new Rectangle(0,0,bmp.Width,bmp.Height),ImageLockMode.ReadOnly,PixelFormat.Format32bppArgb);
  try{for(int i=0;i<bmp.Height;i++)Marshal.Copy(IntPtr.Add(l.Scan0,i*l.Stride),a,i*bmp.Width,bmp.Width);}finally{bmp.UnlockBits(l);}return a;
 }
 public Bitmap Decode(Frame f){
  var b=f.Change??data;int s=f.Change==null?f.Start:0,len=f.Change==null?f.Size:b.Length;
  if(len==0)return new Bitmap(1,1);
  Need(len>=20&&U(b,s)==0x4647&&I(b,s+2)==len);
  int w=I(b,s+6),h=I(b,s+10);Need(w>0&&h>0&&w<=8192&&h<=8192&&w*h<=16777216);
  bool alpha=b[s+15]!=0;
  int p=checked(s+I(b,s+16));Need(p>=s+20+2*b[s+14]&&p<=s+len);
  int[] pal=Palette(b,s),pixels=new int[w*h];
  for(int y=0;y<h;y++){
   int end=checked(p+U(b,p));p+=2;Need(end>=p&&end<=s+len);int x=0;
   while(p<end){
    int c=b[p++],mode=c>>6,n=(c&63)+1;
    if(!alpha&&mode<2){n=c+1;mode=0;}
    Need(n<=w-x);
    if(mode==0){x+=n;continue;}
    int repeat=mode==1||(!alpha&&mode==2)?b[p++]:-1;
    for(int i=0;i<n;i++){
     int idx=repeat<0?b[p++]:repeat;
     int a=mode==1?repeat:alpha&&mode==3?b[p++]:31;
     Need(a<=31&&(mode==1||idx<pal.Length||idx==255));
     pixels[y*w+x++]=(a*255/31<<24)|(mode==1||idx==255?0:pal[idx]);
    }
   }
   Need(p==end);
  }
  return Picture(w,h,pixels);
 }
 public static byte[] Encode(Bitmap image,int[] palette=null){
  int w=image.Width,h=image.Height;Need(w<=8192&&h<=8192&&w*h<=16777216);
  int[] px=Pixels(image);bool own=palette==null;
  if(own){
   palette=px.Where(v=>((uint)v>>24)>0).GroupBy(Color16).OrderByDescending(g=>g.Count()).Take(255).Select(g=>RGB(g.Key)).ToArray();
   if(palette.Length==0)palette=new int[]{0};
  }
  var lookup=new Dictionary<int,byte>();
  using(var stream=new MemoryStream())using(var writer=new BinaryWriter(stream)){
   writer.Write((ushort)0x4647);writer.Write(0);writer.Write(w);writer.Write(h);
   writer.Write((byte)(own?palette.Length:0));writer.Write((byte)1);writer.Write(20+(own?palette.Length*2:0));
   if(own)foreach(int v in palette)writer.Write((ushort)Color16(v));
   for(int y=0;y<h;y++){
    long row=stream.Position;writer.Write((ushort)0);
    for(int x=0;x<w;){
     bool transparent=(px[y*w+x]&0xff000000)==0;
     int n=1;while(n<64&&x+n<w&&((px[y*w+x+n]&0xff000000)==0)==transparent)n++;
     writer.Write((byte)((transparent?0:192)+n-1));
     if(!transparent)for(int i=0;i<n;i++){
      int v=px[y*w+x+i],rgb=v&0xffffff;byte idx;
      if(!lookup.TryGetValue(rgb,out idx)){
       int best=int.MaxValue;idx=0;
       for(int j=0;j<palette.Length;j++){
        int r=(rgb>>16)-(palette[j]>>16),g=((rgb>>8)&255)-((palette[j]>>8)&255),b=(rgb&255)-(palette[j]&255);
        int d=r*r+g*g+b*b;if(d<best){idx=(byte)j;best=d;if(d==0)break;}
       }
       if(lookup.Count<65536)lookup[rgb]=idx;
      }
      writer.Write(idx);writer.Write((byte)((((uint)v>>24)*31+127)/255));
     }
     x+=n;
    }
    long end=stream.Position;stream.Position=row;writer.Write(checked((ushort)(end-row)));stream.Position=end;
   }
   byte[] result=stream.ToArray();Put(result,2,result.Length);return result;
  }
 }
 public void Replace(Frame f,Bitmap bmp){
  if(f.W!=bmp.Width||f.H!=bmp.Height)throw new Exception("请使用与原帧相同尺寸的图片。");
  f.Change=Encode(bmp,shared==0?null:Palette(data,f.Start));
 }
 public byte[] Build(){
  if(start==0)return Frames[0].Change??data;
  if(!Frames.Any(f=>f.Change!=null))return data;
  var head=new byte[start];Array.Copy(data,head,start);
  using(var s=new MemoryStream()){
   int off=0,groupStart=0;
   foreach(var f in Frames){
    if(f.Number==0&&table!=index){groupStart=off;Put(head,index+12*f.Group+8,off);}
    int size=f.Change==null?f.Size:f.Change.Length;
    Put(head,f.Index,off-groupStart);Put(head,f.Index+4,size);
    s.Write(f.Change??data,f.Change==null?f.Start:0,size);off=checked(off+size);
   }
   Put(head,20,off);return head.Concat(s.ToArray()).ToArray();
  }
 }
 public static byte[] Create(string[] names,string ext){
  bool group=ext==".msp";int count=names.Length;Need(count>0&&count<=4096);
  if(ext==".sfp"&&count!=1)throw new Exception("SFP 只能包含一张图片。");
  int t=group?44:28;byte[] head=new byte[t+count*16];
  Put(head,0,0x4b414550);Put(head,4,head.Length);head[8]=(byte)(group?5:3);head[9]=8;head[11]=1;
  Word(head,16,group?16:12);Put(head,24,group?1:count);
  if(group){Put(head,28,count);Put(head,32,count);}
  using(var s=new MemoryStream()){
   for(int i=0;i<count;i++)using(var pic=Images.Open(File.ReadAllBytes(names[i]),Path.GetExtension(names[i]))){
    byte[] buf=Encode(pic);if(ext==".sfp")return buf;
    int p=t+i*16;Put(head,p,(int)s.Length);Put(head,p+4,buf.Length);
    Word(head,p+12,pic.Width);Word(head,p+14,pic.Height);
    Need(s.Length+buf.Length<=268435456);s.Write(buf,0,buf.Length);
   }
   Put(head,20,(int)s.Length);return head.Concat(s.ToArray()).ToArray();
  }
 }
}
