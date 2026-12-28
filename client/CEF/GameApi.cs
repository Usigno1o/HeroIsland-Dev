using System;
using CefSharp;
using CefSharp.OffScreen;
partial class SkyPanel {
 const int Player=CursorOffset+16;
 static string Label(byte[] data,int start){
  int end=Array.IndexOf(data,(byte)0,start,64);
  if(end<0)end=start+64;
  string text=System.Text.Encoding.GetEncoding(936).GetString(data,start,end-start);
  var result=new System.Text.StringBuilder("\"");
  foreach(char c in text)result.Append("\\u").Append(((int)c).ToString("x4"));
  return result.Append("\"").ToString();
 }
 static int bossId,bossStarted;
 static string MonsterSample(string line){
  string[] p=line.Split(' ');
  int fast,hp,cap;
  if(p.Length!=6||p[0]!="@SKY1"||p[1]!="3"||p[5]!="END"||
     !int.TryParse(p[2],out fast)||fast<=0||!int.TryParse(p[3],out hp)||
     !int.TryParse(p[4],out cap)||hp<0||hp>cap)return null;
  return "{instanceId:"+fast+",monsterId:806003,hp:"+hp+",maxHp:"+cap+"}";
 }
 static void DeliverPush(ChromiumWebBrowser b){
  if(mem.ReadInt32(PushReady)!=1)return;
  byte[] buf=new byte[96];
  mem.ReadArray<byte>(PushData,buf,0,buf.Length);
  mem.Write(PushReady,0);
  int end=Array.IndexOf(buf,(byte)0);
  if(end<0)return;
  string sample=MonsterSample(System.Text.Encoding.ASCII.GetString(buf,0,end));
  if(sample==null)return;
  Log("SkyPush "+sample);
  b.ExecuteScriptAsync("window.gamePush("+sample+")");
 }
 static bool spawning;
 static string SpawnReply(string line,int id){
  string[] p=line.Split(' ');
  if(p.Length<5||p[0]!="@SKY1"||p[1]!="2"||p[2]!=id.ToString()||p[p.Length-1]!="END")return "UNKNOWN";
  if(p.Length==5){
   switch(p[3]){case "DENIED":case "BLOCKED":case "DEAD":case "COOLDOWN":case "MAP":return p[3];}
  }
  int fast;ushort x,y;
  if(p.Length!=9||p[3]!="OK"||p[4]!="806003"||!int.TryParse(p[5],out fast)||fast<=0||
    !ushort.TryParse(p[6],out x)||!ushort.TryParse(p[7],out y))return "UNKNOWN";
  return "{\"monsterId\":806003,\"instanceId\":"+fast+",\"tileX\":"+x+",\"tileY\":"+y+"}";
 }
 static void DeliverBoss(ChromiumWebBrowser b){
  if(mem.ReadInt32(BossReady)!=1)return;
  byte[] data=new byte[128];
  mem.ReadArray<byte>(BossData,data,0,data.Length);
  mem.Write(BossReady,0);
  int end=Array.IndexOf(data,(byte)0),id=mem.ReadInt32(Watch);
  if(end<0||id<=0||(mem.ReadInt32(Mask)&2)==0)return;
  string json=ParseBoss(System.Text.Encoding.ASCII.GetString(data,0,end),id,"4");
  Log("SkyBoss push "+id+" "+json);
  b.ExecuteScriptAsync("window.gameBossPush("+id+","+json+")");
 }
 static string ParseBoss(string line,int id,string method="1"){
  string[] p=line.Split(' ');
  if((p.Length<12||p.Length>14)||p[0]!="@SKY1"||p[1]!=method||p[2]!=id.ToString()||
     p[3]!="850022"||p[4]!="107"||p[p.Length-1]!="END")return "null";
  int[] a=new int[6];
  for(int i=0;i<6;i++)
   if(!int.TryParse(p[i+5],System.Globalization.NumberStyles.None,System.Globalization.CultureInfo.InvariantCulture,out a[i]))return "null";
  int state=a[0],hp=a[1],cap=a[2],x=a[3],y=a[4];
  if(state<1||state>3||x>65535||y>65535||a[5]<=0)return "null";
  string prefix="{\"id\":850022,\"mapId\":107,\"spawnX\":121,\"spawnY\":260,\"sampledAt\":"+a[5];
  int fast=0;
  if(p.Length>=13&&(!int.TryParse(p[11],out fast)||fast<0))return "null";
  prefix+=",\"instanceId\":"+(fast>0?fast.ToString():"null");
  if(p.Length==14){
   string hex=p[12];
   if(hex.Length==0||hex.Length>24||hex.Length%2!=0)return "null";
   byte[] tag=new byte[64];
   for(int i=0;i<hex.Length;i+=2)
    if(!byte.TryParse(hex.Substring(i,2),System.Globalization.NumberStyles.AllowHexSpecifier,System.Globalization.CultureInfo.InvariantCulture,out tag[i/2]))return "null";
   string label=System.Text.Encoding.UTF8.GetString(tag,0,hex.Length/2);
   var encoded=new System.Text.StringBuilder();
   foreach(char c in label)encoded.Append("\\u").Append(((int)c).ToString("x4"));
   prefix+=",\"label\":\""+encoded.ToString()+"\"";
  }
  prefix+=state==3?",\"tileX\":"+x+",\"tileY\":"+y:",\"tileX\":null,\"tileY\":null";
  if(state==1)return prefix+",\"status\":\"absent\",\"hp\":null,\"maxHp\":null}";
  if(cap<=0||hp>cap)return "null";
  return prefix+",\"status\":\""+(hp>0?"alive":"defeated")+"\",\"hp\":"+hp+",\"maxHp\":"+cap+"}";
 }
 static void PollBoss(ChromiumWebBrowser b){
  if(bossId==0)return;
  int ack=mem.ReadInt32(ReplyId);
  bool closed=(mem.ReadInt32(Mask)&2)==0;
  if(!closed&&ack!=bossId&&ack!=-bossId&&unchecked((uint)(Environment.TickCount-bossStarted))<2600)return;
  int id=bossId;bossId=0;
  mem.Write(Query,0);
  if(closed){Reply(b,id,false,"\"CLOSED\"");return;}
  if(ack!=id){
   string error=ack==-id?"UNAVAILABLE":"TIMEOUT";
   Log((spawning?"SkySummon ":"SkyRead ")+id+" "+error);Reply(b,id,false,"\""+error+"\"");return;
  }
  byte[] data=new byte[128];
  System.Threading.Thread.MemoryBarrier();
  mem.ReadArray<byte>(Payload,data,0,data.Length);
  int end=Array.IndexOf(data,(byte)0);
  string line=end<0?"":System.Text.Encoding.ASCII.GetString(data,0,end);
  if(spawning){
   string result=SpawnReply(line,id);
   bool ok=result.StartsWith("{");
   Log("SkySummon "+id+" "+result);
   Reply(b,id,ok,ok?result:"\""+result+"\"");return;
  }
  string json=ParseBoss(line,id);
  Reply(b,id,true,json);
 }
 static string PlayerJson(){
  int seq=mem.ReadInt32(Player);
  if(seq==0||(seq&1)!=0)return "null";
  byte[] data=new byte[172];
  System.Threading.Thread.MemoryBarrier();
  mem.ReadArray<byte>(Player,data,0,data.Length);
  System.Threading.Thread.MemoryBarrier();
  if(seq!=mem.ReadInt32(Player)||BitConverter.ToInt32(data,4)!=serial||
     unchecked((uint)(Environment.TickCount-BitConverter.ToInt32(data,8)))>1500)return "null";
  string[] keys={"level","hp","maxHp","mapId","tileX","tileY","x","y"};
  string json="{\"name\":"+Label(data,44)+",\"mapName\":"+Label(data,108);
  for(int k=0;k<keys.Length;k++)json+=",\""+keys[k]+"\":"+BitConverter.ToInt32(data,12+4*k);
  return json+"}";
 }
 static int pendingId,pendingValue;
 static readonly System.Collections.Generic.HashSet<int> seenRequests=new System.Collections.Generic.HashSet<int>();
 static void Reply(ChromiumWebBrowser b,int id,bool ok,string json){
  // ticket is a host-generated GUID. Payloads are local catalog data, integers or constants.
  b.ExecuteScriptAsync("window.gameReply('"+ticket+"',"+id+","+(ok?"true":"false")+","+json+")");
 }
 static void Api(ChromiumWebBrowser b,string message){
  if(message.Length>120)return;
  string[] p=message.Split(':');
  int id,arg;
  if(p.Length!=5||!int.TryParse(p[2],out id)||id<=0||!int.TryParse(p[4],out arg))return;
  using(var main=b.GetBrowser().MainFrame){
   if(main==null||!main.IsValid||main.Url!=new Uri(System.IO.Path.GetFullPath("index.html")).AbsoluteUri)return;
  }
  lock(sync){
   if(ticket==null||ticket!=p[1]||((p[3]=="teleport"||p[3]=="spawn")&&!seenRequests.Add(id)))return;

   if(p[3]=="unwatch"&&arg==850022){mem.Write(Watch,0);return;}
   if(mem.ReadInt32(0)!=1||(mem.ReadInt32(Mask)&(p[3]=="boss"||p[3]=="watch"||p[3]=="spawn"?2:1))==0){Reply(b,id,false,"\"CLOSED\"");return;}
   switch(p[3]){
    case "spawn":
    case "watch":
    case "boss":
     bool action=p[3]=="spawn";
     if(arg!=(action?806003:850022)){Reply(b,id,false,"\"INVALID_ID\"");return;}
     if(bossId!=0){Reply(b,id,false,"\"BUSY\"");return;}
     if(p[3]=="watch"){mem.Write(Watch,id);Log("SkyBoss watch "+id);}
     spawning=action;bossStarted=Environment.TickCount;bossId=id;
     mem.Write(ReplyId,0);mem.Write(Query,action?-id:id);return;
    case "player":Reply(b,id,true,PlayerJson());return;
    case "viewport":
     Reply(b,id,true,"{\"width\":"+mem.ReadInt32(Base-8)+",\"height\":"+mem.ReadInt32(Base-4)+"}");return;
    case "destinations":
     Reply(b,id,true,Catalog.Json);return;
    case "teleport":
     if(Array.IndexOf(Catalog.Ids,arg)<0){Reply(b,id,false,"\"INVALID_ID\"");return;}
     if(waiting){Reply(b,id,false,"\"BUSY\"");return;}
     pendingId=id;pendingValue=(serial<<8)|arg;
     submitted=Environment.TickCount;waiting=true;
     mem.Write(Travel,pendingValue);
     Log("travel queued id="+arg);return;
    default:Reply(b,id,false,"\"UNKNOWN_METHOD\"");return;
   }
  }
 }
 static void PollApi(ChromiumWebBrowser b){
  lock(sync){
   PollBoss(b);
   int result=mem.ReadInt32(Result);
   if(result!=0){
    mem.Write(Result,0);
    if(pendingId!=0&&(result==pendingValue||result==-pendingValue)){
     Reply(b,pendingId,result>0,result>0?"{\"status\":\"dispatched\",\"id\":"+(pendingValue&255)+"}":"\"REJECTED\"");
     Log((result>0?"travel dispatched id=":"travel rejected id=")+(pendingValue&255));
     pendingId=0;
    }
   }
   if(waiting&&unchecked((uint)(Environment.TickCount-submitted))>1800){
    if(pendingId!=0){
     mem.Write(Travel,0);Reply(b,pendingId,false,"\"TIMEOUT\"");Log("travel timeout");pendingId=0;
    }
    waiting=false;
   }
  }
 }
}



