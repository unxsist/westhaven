// A PlayStation 5 controller that is not there: a pipe that says what one would say (-SonyPijp=<name>, IslandSamenBank.cpp). The reports are put
// together as the driver of Sony for Linux (hid-playstation.c) and SDL describe them; nobody here has one to record.
using System; using System.IO.Pipes; using System.Threading; using System.IO.MemoryMappedFiles;
public static class Zes {
  static readonly object Lock=new object(); static byte[] stick={128,128,128,128}, pull={0,0}, face={8,0,0}; static int change=0; static NamedPipeServerStream[] at=new NamedPipeServerStream[2]; static string name;
  public static volatile int Shape=0;        // 0 by cable, 1 without one, 2 without one and somebody asked for the long shape
  public static volatile bool Awake=false; public static volatile int Heard=0; static volatile bool stop=false;
  public static int Listening { get { int n=0; for(int i=0;i<2;i++) { var p=at[i]; if(p!=null && p.IsConnected) n++; } return n; } }
  static byte[] Say(int shape,int n) {
    byte[] r=new byte[shape==0?64:78]; lock(Lock) {
      int s=shape==2?2:1, p=shape==0?5:shape==1?8:6, f=shape==0?8:shape==1?5:9;
      r[0]=(byte)(shape==2?0x31:1); if(shape==2) { r[1]=(byte)((n&15)<<4|1); r[8]=(byte)n; } if(shape==0) r[7]=(byte)n;
      Array.Copy(stick,0,r,s,4); Array.Copy(pull,0,r,p,2); Array.Copy(face,0,r,f,3); if(shape==1) r[f+2]|=(byte)((n&63)<<2);
      // What else is in there: the gyroscope, the touch pad, the battery. Numbers that never stand still, and that are nobody's business.
      if(shape!=1) { var dice=new Random(n); for(int i=f+4;i<r.Length;i++) r[i]=(byte)dice.Next(256); }
    } return r; }
  static void Serve(int i) {
    while(!stop) {
      if(!Awake) { Thread.Sleep(20); continue; }
      NamedPipeServerStream p=null;
      try {
        p=new NamedPipeServerStream(name,PipeDirection.Out,4,PipeTransmissionMode.Message,PipeOptions.Asynchronous,0,16384); at[i]=p;
        var w=p.BeginWaitForConnection(null,null); while(!w.IsCompleted && Awake && !stop) Thread.Sleep(5);
        if(w.IsCompleted) { p.EndWaitForConnection(w); int seen=-1,n=0,shape=-1;
          while(Awake && !stop && p.IsConnected) {
            int c=change; if(Shape!=1 || c!=seen || shape!=Shape) { shape=Shape; seen=c; var r=Say(shape,++n); p.Write(r,0,r.Length); Heard++; }
            Thread.Sleep(4); } }
      } catch(Exception) { } finally { at[i]=null; if(p!=null) p.Dispose(); }
    } }
  public static void Begin(string pipe) { name=pipe; for(int i=0;i<2;i++) { int k=i; var t=new Thread(()=>Serve(k)); t.IsBackground=true; t.Start(); } }
  public static void End() { stop=true; Thread.Sleep(60); }
  static byte Lever(double v) { return (byte)Math.Max(0,Math.Min(255,Math.Round(127.5+127.5*v))); }
  public static void Stick(double lx,double ly,double rx,double ry) { lock(Lock) { stick=new byte[]{Lever(lx),Lever(-ly),Lever(rx),Lever(-ry)}; } Interlocked.Increment(ref change); }
  public static void Pull(double l,double r) { lock(Lock) { pull=new byte[]{(byte)(255*l),(byte)(255*r)}; } Interlocked.Increment(ref change); }
  // hat 0 to 7, 8 is nothing; then square 10 cross 20 circle 40 triangle 80, L1 1 R1 2 L2 4 R2 8 create 10 options 20 L3 40 R3 80, PS 1 touch pad 2 microphone 4
  public static void Face(int hat,int a,int b,int c) { lock(Lock) { face=new byte[]{(byte)(hat|a),(byte)b,(byte)c}; } Interlocked.Increment(ref change); }
  public static void Press(int hat,int a,int b,int c,int ms) { Face(hat,a,b,c); Thread.Sleep(ms); Face(8,0,0,0); }
}
public static class Helft {
  static MemoryMappedViewAccessor a; static MemoryMappedFile f;
  public static void Open() { f=MemoryMappedFile.CreateOrOpen("Local\\WesthavenSamen",176); a=f.CreateViewAccessor(0,176); }
  public static int Get(int at) { return a.ReadInt32(at); }
  public static void Put(int at,int v) { a.Write(at,v); }
}
