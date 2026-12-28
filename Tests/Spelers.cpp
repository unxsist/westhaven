// Everybody his own island: the move of the save of before, new players, older copies, the bin. The disk here lives in memory and can be made to stop at any
// single step (the power goes, in the middle of a file too) or to refuse from any step on (full, read-only). After every one of those the game is started again,
// and then everything must be there. A last part does it once more on a real disk. With a file as argument: that save goes in and out and has to stay the same.
#include "../Source/Eiland/IslandSpelers.h"
#include <ctime>
#include <cstdio>
#include <functional>
#include <map>
#include <set>
#include <stdexcept>
using namespace island;
using namespace island::spelers;

static int bad=0;
#define CHECK(x) do { if(!(x)) { if(++bad<40) std::printf("  WRONG line %d: %s\n",__LINE__,#x); } } while(0)
#define CHECK_AT(x,what,k) do { if(!(x)) { if(++bad<40) std::printf("  WRONG line %d: %s (%s, step %d)\n",__LINE__,#x,what,int(k)); } } while(0)

struct PowerCut {};
struct Memory : Disk
{
    std::map<std::string,std::string> files; std::set<std::string> folders; std::set<std::string> held; std::map<std::string,int64_t> when; int64_t clock=1000;
    int step=0, cut=-1, torn=0, refuse=-1;          // cut: the power goes at this step; torn: 0 before it, 1 half of the file, 2 all of it as zeros. refuse: from here on nothing can be written
    bool Changes() { const int k=step++; if(k==cut) return false; if(refuse>=0 && k>=refuse) return false; return true; }
    bool Dies() const { return step-1==cut; }
    static std::string Above(const std::string& p) { const size_t s=p.rfind('/'); return s==std::string::npos?"":p.substr(0,s); }
    static bool In(const std::string& p,const std::string& f) { return p.size()>f.size() && p.compare(0,f.size(),f)==0 && p[f.size()]=='/'; }
    bool Read(const std::string& p,std::string& o) override { o.clear(); const auto f=files.find(p); if(f==files.end()) return false; o=f->second; return true; }
    bool Write(const std::string& p,const std::string& b) override
    {
        if(!Changes()) { if(Dies()) { if(torn==1) files[p]=b.substr(0,b.size()/2); if(torn==2) files[p]=std::string(b.size(),'\0'); throw PowerCut(); } return false; }
        if(!Above(p).empty() && !folders.count(Above(p))) return false;
        files[p]=b; when[p]=++clock; return true;
    }
    bool Move(const std::string& a,const std::string& b) override
    {
        if(!Changes()) { if(Dies()) { if(torn) Moves(a,b); throw PowerCut(); } return false; }
        return Moves(a,b);
    }
    bool Moves(const std::string& a,const std::string& b)
    {
        if(files.count(a)) { if(folders.count(b)) return false; files[b]=files[a]; when[b]=when[a]; files.erase(a); return true; }
        if(!folders.count(a) || folders.count(b) || files.count(b)) return false;
        std::map<std::string,std::string> f; for(auto& [p,t]:files) f[In(p,a)?b+p.substr(a.size()):p]=t; files=f;
        std::set<std::string> d; for(auto& p:folders) d.insert(p==a?b:In(p,a)?b+p.substr(a.size()):p); folders=d; return true;
    }
    bool Make(const std::string& p) override { if(folders.count(p)) return true; if(!Changes()) { if(Dies()) throw PowerCut(); return false; } for(std::string f=p;!f.empty();f=Above(f)) folders.insert(f); return true; }
    bool Drop(const std::string& p) override
    {
        if(!There(p)) return true;
        const bool goes=Changes(); int n=0;
        if(!goes && !Dies()) return false;
        for(auto i=files.begin();i!=files.end();) if(i->first==p || In(i->first,p)) { if(!goes && n++>0 && torn==0) throw PowerCut(); i=files.erase(i); } else ++i;      // cut: one file has gone, the rest has not
        if(!goes) throw PowerCut();
        for(auto i=folders.begin();i!=folders.end();) if(*i==p || In(*i,p)) i=folders.erase(i); else ++i;
        return true;
    }
    bool There(const std::string& p) override { return files.count(p) || folders.count(p); }
    int64_t When(const std::string& p) override { const auto w=when.find(p); return w==when.end()?0:w->second; }
    std::vector<Entry> List(const std::string& f) override
    {
        std::map<std::string,bool> all; for(auto& [p,t]:files) if(Above(p)==f) all[p.substr(f.size()+1)]=false; for(auto& p:folders) if(Above(p)==f && p!=f) all[p.substr(f.size()+1)]=true;
        std::vector<Entry> out; for(auto& [n,d]:all) out.push_back({n,d}); return out;
    }
    std::shared_ptr<void> Claim(const std::string& p) override { if(held.count(p)) return nullptr; held.insert(p); return std::shared_ptr<void>(new int(0),[this,p](void* v) { held.erase(p); delete static_cast<int*>(v); }); }
};

static std::string Sav(int stars,int xp,const std::string& more="",int bouw=300)
{
    Saga s; s.xp=xp; s.started=true; s.look=Child(1);
    std::string t="land=2\nstars="+std::string(size_t(stars),'1')+std::string(size_t(173-stars),'0')+"\nrecords=12.500,0.000,31.000,\nride=Aventador\nhond=2,1,1\n"+more+"story="+s.Pack()+"\nbouw="; t+=std::string(size_t(bouw),'7'); return t+"\n";
}
static std::string Wide(const std::string& t) { std::string o="\xff\xfe"; for(char c:t) { o+=c; o+='\0'; } return o; }
static void House(Memory& m,bool papa)
{
    m.folders={"S","S/Fotoboek","S/Fotoboek/oud","S/Kaart","S/Logs"}; m.files["S/Westhaven.sav"]=Sav(46,900); m.files["S/Fotoboek/een.jpg"]="JPG een"; m.files["S/Fotoboek/oud/twee.jpg"]="JPG twee";
    m.files["S/Kaart/Blad.bin"]=std::string("BIN\0kaart",9); m.files["S/Grafiek.txt"]="2 1"; m.files["S/Logs/x.log"]="log";
    if(papa) { m.folders.insert("S/Papa"); m.folders.insert("S/Papa/Fotoboek"); m.files["S/Papa/Westhaven.sav"]=Sav(1,20); m.files["S/Papa/Fotoboek/p.jpg"]="JPG papa"; }
}
static std::string Of(Memory& m,const std::string& p) { const auto f=m.files.find(p); return f==m.files.end()?"(none)":f->second; }
// Player 1 is the save of before, with its photographs and the sheet of the map, and the old place is what it was.
static bool Whole(Memory& m,const Memory& was)
{
    for(const char* f:{"Westhaven.sav","Fotoboek/een.jpg","Fotoboek/oud/twee.jpg","Kaart/Blad.bin"}) if(Of(m,std::string("S/Spelers/1/")+f)!=was.files.at(std::string("S/")+f)) return false;
    for(auto& [p,t]:was.files) if(Of(m,p)!=t) return false;
    for(auto& f:m.folders) if(f.find(".nieuw")!=std::string::npos) return false;
    return true;
}

static void Texts()
{
    const std::string good=Sav(46,900); CHECK(Check(good)==Health::Good); CHECK(Check("")==Health::None); CHECK(Check(Wide(good))==Health::Good); CHECK(Plain(Wide(good))==good);
    CHECK(Check(std::string(good.size(),'\0'))==Health::Broken); CHECK(Check("hallo\n")==Health::Broken); CHECK(Check(Wide(good)+"x")==Health::Broken);
    // Cut off anywhere at all: never good. (The last letter is the end of the last line.)
    int seen=0; for(size_t n=1;n<good.size();n++) if(Check(good.substr(0,n))==Health::Good) seen++; 
    CHECK(seen==0);
    for(size_t n=0;n<good.size();n+=7) { std::string half=good; for(size_t i=n;i<half.size();i++) half[i]='\0'; CHECK(Check(half)==Health::Broken); }
    const std::string old="stars=1100\nrecords=\nstory=2 0 0 0 1 1 1 0 0 1 0 0 0 0 0 -1\n"; CHECK(Check(old)==Health::Good);         // from before the new land
    CHECK(Line(good,"ride")=="Aventador"); CHECK(Line(good,"rid").empty()); CHECK(Line("a=1\r\nb=2\r\n","a")=="1"); CHECK(Line(good,"tars").empty());
    const Card c=CardOf(good,1); CHECK(c.stars==46 && c.cups==2 && c.ride=="Aventador" && c.breed==2 && c.kleur==0 && c.look.head==Child(1).head && c.naam.empty());
    const Card p=CardOf(Sav(1,20,"groot=1\n"),Papa); CHECK(p.naam=="Papa" && p.kleur==2 && p.look.grown==1);
    const Card n=CardOf(Sav(3,20,"wie=4,Grote zus\n"),2); CHECK(n.naam=="Grote zus" && n.kleur==4);
    CHECK(CardOf("wie=99,x\n",2).kleur==1); CHECK(CardOf("wie=-3\n",2).kleur==1); CHECK(CardOf("\x01\x02=\xff",3).stars==0);
    CHECK(CleanName("  Zo\xc3\xab, = \n")=="Zo\xc3\xab"); CHECK(CleanName("abcdefghijklmnopqrstuvwxyz").size()==16); CHECK(CleanName("ab\xe2").size()==2);
    for(int i=0;i<Children;i++) for(int k=0;k<i;k++) CHECK(Child(i).head!=Child(k).head);
    for(int i=1;i<NameCount;i++) CHECK(CleanName(Names[i])==Names[i]);
    // What a new one begins with is a new game: nothing done, the story not begun, not resting.
    for(int i=0;i<Children;i++) { const std::string f=Fresh(i,i); CHECK(Check(f)==Health::Good); Saga s; s.Unpack(Line(f,"story")); CHECK(!s.started && !s.resting && s.done==0 && s.quest<0 && s.wish<0 && s.xp==0 && s.guiding && s.look.head==Child(i).head && s.look.skin==Child(i).skin); CHECK(CardOf(f,2).kleur==i); CHECK(Line(f,"speler")=="0,0,0"); }
    CHECK(!Shrunk(good,good)); CHECK(Shrunk(Sav(46,900,"",5),good)); CHECK(Shrunk(Sav(2,900),good)); CHECK(Shrunk(Sav(46,10),good)); CHECK(!Shrunk(Sav(47,950),good)); CHECK(!Shrunk(Sav(46,900,"",200),good)); CHECK(!Shrunk(Wide(good),good));
}

static void Moves()
{
    { // Nothing there: a new PC.
        Memory m; m.folders={"S"}; Book b(m,"S"); CHECK(b.Open("t1")); CHECK(!b.Old() && b.All().empty() && b.Room() && b.Last(-1)==Nobody); const int one=b.New(0,3,"t1"); CHECK(one==1); CHECK(b.Last(-1)==1); CHECK(b.Cards()[0].kleur==3);
        // The next start does not take that for something to move, and neither does it when he is put away.
        Book c(m,"S"); CHECK(c.Open("t2")); CHECK(c.All().size()==1); CHECK(c.Remove(1,"t2")); Book d(m,"S"); d.Open("t3"); CHECK(d.All().empty()); CHECK(d.Binned()); CHECK(d.Back()==1); CHECK(!d.Binned() && d.All().size()==1);
    }
    for(const bool papa:{false,true}) {
        Memory was; House(was,papa); Memory whole=was; Book b(whole,"S"); CHECK(b.Open("t1")); CHECK(!b.Old()); CHECK(Whole(whole,was)); CHECK(b.All()==(papa?std::vector<int>{1,0}:std::vector<int>{1})); CHECK(b.Last(-1)==1 && b.Last(0)==1 && b.Last(1)==Papa);
        const int steps=whole.step; int cuts=0;
        for(int torn=0;torn<3;torn++) for(int k=0;k<steps;k++) {
            // The power goes at step k. And at the next start it goes again, at every step of that one.
            Memory m=was; m.cut=k; m.torn=torn; try { Book x(m,"S"); x.Open("t1"); } catch(const PowerCut&) { cuts++; }
            for(auto& [p,t]:was.files) CHECK_AT(Of(m,p)==t,"the old place",k);
            if(k%3==0) { Memory twice=m; twice.held.clear(); twice.step=0; twice.cut=k/3; twice.torn=torn; try { Book x(twice,"S"); x.Open("t2"); } catch(const PowerCut&) {} twice.cut=-1; twice.held.clear(); Book y(twice,"S"); CHECK(y.Open("t3")); CHECK_AT(Whole(twice,was),"cut twice",k); }
            m.cut=-1; m.held.clear(); Book y(m,"S"); CHECK(y.Open("t2")); CHECK_AT(!y.Old() && Whole(m,was),"cut",k); CHECK_AT(y.All()==b.All(),"cut",k);
            Book z(m,"S"); const auto before=m.files; CHECK(z.Open("t3")); CHECK_AT(before==m.files,"the start after that changes nothing",k);
        }
        CHECK(cuts>=3*(steps-1));
        for(int k=0;k<=steps;k++) {          // the disk takes nothing any more from step k on: he plays, and everything he had is there
            Memory m=was; m.refuse=k; Book x(m,"S"); CHECK(x.Open("t1")); for(auto& [p,t]:was.files) CHECK_AT(Of(m,p)==t,"refuse",k);
            std::string told; CHECK_AT(x.Load(1,"t1",told)==was.files["S/Westhaven.sav"] && told.empty(),"refuse",k); CHECK_AT(x.All().size()==b.All().size(),"refuse",k); CHECK_AT(Of(m,x.Folder(1)+"/Fotoboek/een.jpg")=="JPG een","refuse",k);
            if(x.Old()) { CHECK(x.New(1,1,"t")==Nobody); CHECK(!x.Room()); CHECK(!x.Remove(1,"t")); }
            m.refuse=-1; Book y(m,"S"); CHECK(y.Open("t2")); CHECK_AT(Whole(m,was),"afterwards it moves after all",k);
        }
        std::printf("the move%s: %d steps, cut off %d times and refused %d times, whole again every time\n",papa?" with his father":"",steps,cuts,steps+1);
    }
    { // A broken save moves as it is. Nothing better can be done for it, and nothing worse either.
        Memory m; House(m,false); const std::string half=m.files["S/Westhaven.sav"].substr(0,200); m.files["S/Westhaven.sav"]=half; Book b(m,"S"); CHECK(b.Open("t1")); CHECK(Of(m,"S/Spelers/1/Westhaven.sav")==half); std::string told; CHECK(b.Load(1,"t1",told)==half); CHECK(!told.empty()); CHECK(Of(m,"S/Spelers/1/Kopie/kapot-t1.sav")==half); CHECK(b.Cards().size()==1);
    }
    { // The other half of the screen is at it.
        Memory m; House(m,true); Book a(m,"S"),b(m,"S"); auto hold=m.Claim("S/Spelers/.verhuizing"); CHECK(!a.Open("t")); hold.reset(); CHECK(a.Open("t")); CHECK(b.Open("t")); auto he=a.Claim(1); CHECK(bool(he)); CHECK(!b.Claim(1)); for(const Card& c:b.Cards()) CHECK(c.taken==(c.id==1)); for(const Card& c:a.Cards(1)) CHECK(!c.taken); CHECK(!b.Remove(1,"t")); CHECK(!b.Name(1,3,"x")); he.reset(); CHECK(bool(b.Claim(1)));
    }
    { // Back to package 8 for an afternoon, before he played here: he simply goes on. After he played here: nothing is lost, it is one player more.
        Memory m; House(m,false); { Book b(m,"S"); b.Open("t1"); } const std::string later=Sav(60,1500); m.files["S/Westhaven.sav"]=later; { Book b(m,"S"); b.Open("t2"); CHECK(b.All().size()==1); CHECK(Of(m,"S/Spelers/1/Westhaven.sav")==later); b.Save(1,Sav(70,1700)); }
        const std::string again=Sav(65,1600); m.files["S/Westhaven.sav"]=again; { Book b(m,"S"); b.Open("t3"); CHECK(b.All().size()==2); CHECK(Of(m,"S/Spelers/2/Westhaven.sav")==again); CHECK(Of(m,"S/Spelers/1/Westhaven.sav")==Sav(70,1700)); } { Book b(m,"S"); b.Open("t4"); CHECK(b.All().size()==2); }
        m.files["S/Westhaven.sav"]="kapot"; { Book b(m,"S"); b.Open("t5"); CHECK(b.All().size()==2); }
    }
}

static void Copies5()
{
    Memory m; House(m,true); Book b(m,"S"); b.Open("t"); std::string told;
    const auto count=[&] { int n=0; for(const auto& e:m.List("S/Spelers/1/Kopie")) n+=e.name[0]>='0' && e.name[0]<='9'; return n; };
    for(int i=0;i<9;i++) { char s[8]; std::snprintf(s,sizeof s,"2-%02d",i); b.Save(1,Sav(46+i,900+i*10)); CHECK(b.Keep(1,s,told)); CHECK(!b.Keep(1,std::string(s)+"b",told)); CHECK(count()==std::min(i+1,Copies)); }
    CHECK(Of(m,"S/Spelers/1/Kopie/2-08.sav")==Sav(54,980)); CHECK(!m.files.count("S/Spelers/1/Kopie/2-03.sav"));
    {   // Four evenings, and then one on which they change places ten times: of that day only the last one stays, the other evenings are all there.
        Memory d; House(d,false); Book e(d,"S"); CHECK(e.Open("t1")); std::string say;
        for(int n=20;n<24;n++) { e.Save(1,Sav(46+n-20,900+n)); CHECK(e.Keep(1,"2026-12-"+std::to_string(n)+"_18-00-00",say)); }
        for(int n=10;n<20;n++) { e.Save(1,Sav(50,1000+n)); CHECK_AT(e.Keep(1,"2026-12-27_"+std::to_string(n)+"-00-00",say),"wissel",n); }
        for(int n=20;n<24;n++) CHECK_AT(d.files.count("S/Spelers/1/Kopie/2026-12-"+std::to_string(n)+"_18-00-00.sav")==1,"avond",n);
        CHECK(Of(d,"S/Spelers/1/Kopie/2026-12-27_19-00-00.sav")==Sav(50,1019)); int all=0; for(const auto& f:d.List("S/Spelers/1/Kopie")) all+=f.name[0]=='2'; CHECK(all==5);
        e.Save(1,Sav(51,1100)); CHECK(e.Keep(1,"2026-12-28_09-00-00",say)); CHECK(!d.files.count("S/Spelers/1/Kopie/2026-12-20_18-00-00.sav")); CHECK(d.files.count("S/Spelers/1/Kopie/2026-12-21_18-00-00.sav")==1);
    }
    // Broken, cut off, gone: he goes on with the newest good one, the log says so, and the broken one is still there.
    for(const std::string& wrong:{std::string(5000,'\0'),Sav(54,980).substr(0,120),std::string("???\n"),std::string()}) {
        if(wrong.empty()) m.files.erase("S/Spelers/1/Westhaven.sav"); else m.files["S/Spelers/1/Westhaven.sav"]=wrong;
        CHECK(!b.Keep(1,"2-99",told)); CHECK(count()==5); CHECK(b.Cards()[0].stars==54); CHECK(b.Load(1,"k",told)==Sav(54,980)); CHECK(!told.empty()); if(!wrong.empty()) CHECK(Of(m,"S/Spelers/1/Kopie/kapot-k.sav")==wrong);
        CHECK(Of(m,"S/Spelers/1/Westhaven.sav")==Sav(54,980)); CHECK(b.Load(1,"k",told)==Sav(54,980) && told.empty());
    }
    m.files["S/Spelers/1/Kopie/2-08.sav"]=std::string(300,'\0'); m.files["S/Spelers/1/Westhaven.sav"]="x"; CHECK(b.Load(1,"k",told)==Sav(53,970));
    // The power went between "written" and "in its place".
    m.files.erase("S/Spelers/1/Westhaven.sav"); m.files["S/Spelers/1/Westhaven.sav.new"]=Sav(55,999); CHECK(b.All()[0]==1); CHECK(b.Load(1,"k",told)==Sav(55,999)); CHECK(!m.files.count("S/Spelers/1/Westhaven.sav.new"));
    // Suddenly much smaller: twice no, the third evening yes, and an ordinary evening in between begins the count again.
    m.files.erase("S/Spelers/1/Kopie/2-08.sav"); b.Save(1,Sav(55,999)); CHECK(b.Keep(1,"3-0",told)); b.Save(1,Sav(1,5)); CHECK(!b.Keep(1,"3-1",told)); CHECK(!b.Keep(1,"3-2",told)); b.Save(1,Sav(56,1005)); CHECK(b.Keep(1,"3-3",told)); b.Save(1,Sav(1,5)); CHECK(!b.Keep(1,"3-4",told)); CHECK(!b.Keep(1,"3-5",told)); CHECK(b.Keep(1,"3-6",told)); CHECK(count()==5);
    // The power goes at every step of writing a save, making a copy, a new player, putting away and getting back.
    const Memory was=m; const std::string before=Of(m,"S/Spelers/1/Westhaven.sav"),after=Sav(57,1100); int cuts=0;
    const std::vector<std::pair<const char*,std::function<void(Book&)>>> deeds={{"save",[&](Book& x) { x.Save(1,after); }},{"copy",[&](Book& x) { std::string t; x.Save(1,after); x.Keep(1,"4-0",t); }},{"new",[&](Book& x) { x.New(3,3,"4"); }},{"away",[&](Book& x) { x.Remove(1,"4"); }},{"back",[&](Book& x) { x.Remove(1,"4"); x.Back(); }},
        {"last",[&](Book& x) { x.Last(-1,1); x.Last(1,1); }},{"name",[&](Book& x) { x.Name(1,4,"Racer"); }},{"note",[&](Book& x) { x.Note(1); }},{"broken",[&](Book& x) { x.Save(1,"?"); std::string t; x.Load(1,"9",t); }}};
    for(const auto& [what,deed]:deeds) for(int torn=0;torn<3;torn++) for(int k=0;;k++) {
        Memory n=was; n.step=0; n.cut=k; n.torn=torn; bool died=false; try { Book x(n,"S"); deed(x); } catch(const PowerCut&) { died=true; cuts++; }
        n.cut=-1; n.held.clear(); Book y(n,"S"); CHECK(y.Open("5")); std::string t; const auto all=y.All();
        if(all[0]!=1) { CHECK_AT(y.Binned() && y.Back()==1,what,k); }
        const std::string now=y.Load(1,"5",t); const bool fine=Check(now)==Health::Good && (now==before || now==after || Line(now,"wie")=="4,Racer" || std::string(what)=="broken"); CHECK_AT(fine,what,k);
        for(const int id:y.All()) if(id>1) CHECK_AT(Check(Of(n,y.Folder(id)+"/Westhaven.sav"))==Health::Good,what,k);
        for(const auto& e:n.List("S/Spelers/1/Kopie")) if(e.name[0]>='0' && e.name[0]<='9') CHECK_AT(Check(n.files["S/Spelers/1/Kopie/"+e.name])==Health::Good,what,k);
        const int last=y.Last(-1); CHECK_AT(last>=0 && last<=Most,what,k); CHECK_AT(Of(n,"S/Papa/Fotoboek/p.jpg")=="JPG papa",what,k);
        if(!died) break;
    }
    std::printf("writing, copying, new, away, back: cut off %d times, a good save every time\n",cuts);
}

static void Six()
{
    Memory m; House(m,true); Book b(m,"S"); b.Open("t"); std::string told;
    for(int i=0;i<4;i++) CHECK(b.New(i,i+1,"t")==i+2); CHECK(!b.Room()); CHECK(b.New(0,0,"t")==Nobody); CHECK(b.All()==(std::vector<int>{1,2,3,4,5,0})); CHECK(b.Cards().size()==6);
    b.Last(-1,3); CHECK(b.Last(-1)==3 && b.Last(0)==3 && b.Last(1)==Papa); b.Last(1,4); CHECK(b.Last(1)==4 && b.Last(-1)==3);
    CHECK(b.Remove(3,"2026-01-01_10-00-00")); CHECK(b.Last(-1)!=3 && b.Last(-1)!=Nobody); CHECK(b.Remove(Papa,"2026-01-02_10-00-00")); CHECK(!m.There("S/Papa")); CHECK(b.All().size()==4); CHECK(b.Room());
    CHECK(b.Back()==Papa); CHECK(Of(m,"S/Papa/Westhaven.sav")==Sav(1,20)); CHECK(Of(m,"S/Papa/Fotoboek/p.jpg")=="JPG papa");
    // Somebody else has his number meanwhile: he gets another one.
    const std::string three=Of(m,"S/Spelers/Bin/2026-01-01_10-00-00-3/Westhaven.sav"); CHECK(b.New(5,0,"t")==3); CHECK(b.Back()==Nobody); CHECK(b.Remove(2,"2026-01-03_10-00-00")); CHECK(b.Back()==2); CHECK(b.Remove(2,"2025-01-03_10-00-00")); CHECK(b.Back()==2); CHECK(Of(m,"S/Spelers/2/Westhaven.sav")==three); CHECK(b.Binned());
    CHECK(b.Name(4,5,"Kapitein")); const Card c=b.Cards()[3]; CHECK(c.id==4 && c.naam=="Kapitein" && c.kleur==5); CHECK(b.Name(4,2,"Zo\xc3\xab")); CHECK(b.Cards()[3].naam=="Zo\xc3\xab"); CHECK(Of(m,"S/Spelers/4/Westhaven.sav").compare(0,3,"\xef\xbb\xbf")==0); CHECK(b.Name(4,2,"")); CHECK(Of(m,"S/Spelers/4/Westhaven.sav").compare(0,5,"land=")==0);
    CHECK(b.Name(1,1,"Racer")); CHECK(CardOf(Of(m,"S/Spelers/1/Westhaven.sav"),1).naam=="Racer"); CHECK(CardOf(Of(m,"S/Spelers/1/Westhaven.sav"),1).stars==46);      // a save that had no such line yet
    CHECK(Of(m,"S/Spelers/1/Speler.txt").find("naam=Racer")!=std::string::npos);
}

static void OnDisk(const char* his)
{
    Disk& d=Real(); const std::string s="spelers-proef \xc3\xa9/Saved"; d.Drop("spelers-proef \xc3\xa9"); CHECK(d.Make(s+"/Fotoboek/x")); std::string save=Sav(46,900);
    if(his) { CHECK(d.Read(his,save)); CHECK(Check(save)==Health::Good); const Card c=CardOf(save,1); std::printf("the save that was given: %zu letters, %d stars, %d cups, reads well: %s\n",save.size(),c.stars,c.cups,Check(save)==Health::Good?"yes":"NO"); }
    const std::string photo(300000,'\xd8'); CHECK(d.Write(s+"/Westhaven.sav",save) && d.Write(s+"/Fotoboek/x/a.jpg",photo)); std::string told,got;
    { Book b(d,s); CHECK(b.Open(Stamp())); CHECK(!b.Old()); CHECK(b.All()==std::vector<int>{1}); CHECK(b.Load(1,"t",told)==save && told.empty()); CHECK(d.Read(b.Folder(1)+"/Fotoboek/x/a.jpg",got) && got==photo); CHECK(d.Read(s+"/Westhaven.sav",got) && got==save);
      CHECK(b.Keep(1,Stamp(),told)); auto mine=b.Claim(1); CHECK(bool(mine)); CHECK(!b.Claim(1)); CHECK(b.Cards()[0].taken); CHECK(!b.Remove(1,"weg")); mine.reset(); CHECK(!b.Cards()[0].taken);
      CHECK(b.Save(1,Sav(47,950))); CHECK(d.Read(b.Folder(1)+"/Westhaven.sav",got) && got==Sav(47,950)); CHECK(b.New(2,2,"t")==2); CHECK(b.Remove(1,Stamp())); CHECK(b.All()==std::vector<int>{2}); CHECK(b.Back()==1); CHECK(b.Load(1,"t",told)==Sav(47,950)); }
    { Book b(d,s); CHECK(b.Open(Stamp())); CHECK(b.All()==(std::vector<int>{1,2})); const int64_t age=int64_t(std::time(nullptr))-b.Cards()[0].when; CHECK(age>=-2 && age<120); }
    CHECK(d.Drop("spelers-proef \xc3\xa9")); CHECK(!d.There(s));
}

int main(int count,char** words)
{
    std::setvbuf(stdout,nullptr,_IONBF,0);
    Texts(); Moves(); Copies5(); Six(); OnDisk(count>1?words[1]:nullptr);
    if(bad) { std::printf("%d WRONG\n",bad); return 1; }
    std::printf("Spelers: all good\n"); return 0;
}
