using System;
using System.IO;
using System.Drawing;
using System.Drawing.Imaging;

class Images:Bytes {
 public static Bitmap Open(byte[] b,string ext){
  if(!ext.Equals(".tga",StringComparison.OrdinalIgnoreCase)){
   using(var s=new MemoryStream(b))using(var pic=Image.FromStream(s,false,true)){
    Need((long)pic.Width*pic.Height<=16777216);return new Bitmap(pic);
   }
  }
  int w=U(b,12),h=U(b,14),step=b[16]/8,p=18+b[0];
  Need(w>0&&h>0&&(long)w*h<=16777216&&b[1]==0&&(b[2]==2||b[2]==10)&&(step==3||step==4));
  int[] pixels=new int[w*h];int k=0,v=0;
  while(k<pixels.Length){
   int c=b[2]==10?b[p++]:0;
   for(int j=0;j<=(c&127);j++){
    if(c<128||j==0){v=b[p]|b[p+1]<<8|b[p+2]<<16|(step==4?b[p+3]:255)<<24;p+=step;}
    int x=k%w,y=k/w;
    pixels[((b[17]&32)==0?h-1-y:y)*w+((b[17]&16)==0?x:w-1-x)]=v;k++;
   }
  }
  return Sprite.Picture(w,h,pixels);
 }
 public static byte[] SaveImage(Bitmap bmp,string ext){
  using(var s=new MemoryStream()){
   if(ext==".tga"){
    var hdr=new byte[18];hdr[2]=2;Word(hdr,12,bmp.Width);Word(hdr,14,bmp.Height);hdr[16]=32;hdr[17]=40;
    s.Write(hdr,0,18);var writer=new BinaryWriter(s);foreach(int v in Sprite.Pixels(bmp))writer.Write(v);
   }else bmp.Save(s,ext==".jpg"||ext==".jpeg"?ImageFormat.Jpeg:ext==".bmp"?ImageFormat.Bmp:ImageFormat.Png);
   return s.ToArray();
  }
 }
}
