 static int bossId,bossStarted;
 static string ParseBoss(string line,int id){
  string[] p=line.Split(' ');
  if(p.Length!=12||p[0]!="@SKY1"||p[1]!="1"||p[2]!=id.ToString()||
     p[3]!="850022"||p[4]!="107"||p[11]!="END")return "null";
  int[] a=new int[6];
  for(int i=0;i<6;i++)
   if(!int.TryParse(p[i+5],System.Globalization.NumberStyles.None,System.Globalization.CultureInfo.InvariantCulture,out a[i]))return "null";
  int state=a[0],hp=a[1],cap=a[2],x=a[3],y=a[4];
  if(state<1||state>3||x>65535||y>65535||a[5]<=0)return "null";
  string prefix="{\"id\":850022,\"mapId\":107,\"spawnX\":121,\"spawnY\":260,\"sampledAt\":"+a[5];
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
   Log("SkyRead "+id+" "+error);Reply(b,id,false,"\""+error+"\"");return;
  }
  byte[] data=new byte[128];
  System.Threading.Thread.MemoryBarrier();
  mem.ReadArray<byte>(Payload,data,0,data.Length);
  int end=Array.IndexOf(data,(byte)0);
  string json=end<0?"null":ParseBoss(System.Text.Encoding.ASCII.GetString(data,0,end),id);
  Reply(b,id,true,json);
 }
