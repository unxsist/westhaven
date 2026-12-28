// The letter box between the brothers (IslandSpelersPost.h): a parcel comes once, also when the power goes at any step, and nobody writes in the save of the other.
#include "IslandSpelersPost.h"
#include <cstdio>
#include <map>
#include <set>
using namespace island::spelers;
static int Bad=0;
static void Check(bool good,const char* what,int at=-1) { if(!good) { std::printf("FAILED: %s (%d)\n",what,at); Bad++; } }
struct Cut {};
struct Shelf : Disk
{
    std::map<std::string,std::string> files; std::set<std::string> folders; int step=0,cut=-1; bool half=false;
    void Step() { if(step++==cut) throw Cut(); }
    bool Read(const std::string& p,std::string& o) override { const auto f=files.find(p); if(f==files.end()) return false; o=f->second; return true; }
    bool Write(const std::string& p,const std::string& b) override { try { Step(); } catch(Cut) { if(half) files[p]=b.substr(0,b.size()/2); throw; } files[p]=b; return true; }
    bool Move(const std::string& a,const std::string& b) override { Step(); if(!files.count(a)) return false; files[b]=files[a]; files.erase(a); return true; }
    bool Make(const std::string& p) override { Step(); folders.insert(p); return true; }
    bool Drop(const std::string& p) override { Step(); return files.erase(p)>0; }
    bool There(const std::string& p) override { return files.count(p)>0 || folders.count(p)>0; }
    int64_t When(const std::string&) override { return 0; }
    std::vector<Entry> List(const std::string&) override { return {}; }
    std::shared_ptr<void> Claim(const std::string&) override { return std::make_shared<int>(1); }
};
int main()
{
    // Given, seen, opened, thanked; and the save of the other is not touched by it.
    { Shelf d; d.folders={"S/Spelers/1","S/Spelers/2","S/Papa"}; d.files["S/Spelers/2/Westhaven.sav"]="his own"; Book b(d,"S"); Post p(d,b); Pakje one; one.van=1; one.rit="racer"; one.verf=0x1e88ff;
      Check(p.Geef(2,one,"2026-12-28_18-00-00"),"given"); Check(!p.Geef(1,one,"x"),"nobody gives himself something"); Check(d.files["S/Spelers/2/Westhaven.sav"]=="his own","his save is his own");
      std::vector<Pakje> had; auto lies=p.Kijk(2,had); Check(lies.size()==1 && lies[0].van==1 && lies[0].rit=="racer" && lies[0].verf==0x1e88ff,"there it lies"); Check(p.Kijk(1,had).empty(),"and not with somebody else");
      Krijgt(had,lies[0]); Check(p.Kijk(2,had).empty(),"opened: it does not come again");
      const auto back=PakjesUnpack(PakjesPack(had)); Check(back.size()==1 && back[0].id==lies[0].id && back[0].verf==0x1e88ff && back[0].rit=="racer","through his save and back");
      Check(p.Kijk(2,{}).size()==1,"the game fell over before he was saved: it comes once more"); p.Gelezen(2,back); Check(p.Kijk(2,{}).empty(),"read back out of his save: the note is gone");
      Check(p.Dank(1,2) && p.Bedankt(1)==2 && p.Bedankt(1)==Nobody,"thanked, once"); Check(!p.Dank(5,2),"not somebody who is not there any more");
      one.van=Papa; Check(p.Geef(1,one,"2026-12-28_18-01-00") && p.Kijk(1,{}).size()==1,"his father gives as well"); Check(p.Geef(Papa,Pakje{"",1,"bus",-1},"2026-12-28_18-02-00") && p.Kijk(Papa,{}).size()==1,"and gets"); }
    // One of each giver: the newest.
    { Shelf d; Book b(d,"S"); Post p(d,b); for(int i=0;i<5;i++) p.Geef(2,Pakje{"",1,"rit"+std::to_string(i),i},"2026-12-28_18-0"+std::to_string(i)+"-00"); p.Geef(2,Pakje{"",3,"boot",7},"2026-12-28_17-00-00");
      const auto l=p.Kijk(2,{}); Check(l.size()==2 && l[0].rit=="boot" && l[1].rit=="rit4","one of every giver, the oldest first"); }
    // The power goes at every step of giving, with half a file or none: there is a whole parcel or the one from before, never nonsense.
    for(int half=0;half<2;half++) for(int k=0;k<8;k++) {
        Shelf d; Book b(d,"S"); Post p(d,b); p.Geef(2,Pakje{"",1,"oud",1},"2026-12-28_18-00-00"); d.step=0; d.cut=k; d.half=half!=0; bool cut=false;
        try { p.Geef(2,Pakje{"",1,"nieuw",2},"2026-12-28_19-00-00"); } catch(Cut) { cut=true; }
        d.cut=-1; const auto l=p.Kijk(2,{}); Check(l.size()==1 && (l[0].rit=="oud" || l[0].rit=="nieuw") && (cut || l[0].rit=="nieuw"),"cut while giving",k);
    }
    // Nonsense in the letter box, and in the save.
    { Shelf d; Book b(d,"S"); Post p(d,b); for(const char* s:{"","pakje=","pakje=a,b,c","pakje=x,1,../../weg,3","pakje=x,1,racer,99999999","pakje=x,9,racer,1","pakje=x,2,racer,1"}) { d.files["S/Spelers/2/Post/pakje-1.txt"]=s; Check(p.Kijk(2,{}).empty(),s); }
      Check(PakjesUnpack("a,1,b,2;;;;x;1,2,3,4;q,1,bus,-1\r").size()==3,"what is good in a broken line stays"); std::string wild(20000,';'); Check(PakjesUnpack(wild).empty(),"a wild line"); 
      std::vector<Pakje> had; for(int i=0;i<60;i++) Krijgt(had,Pakje{"i"+std::to_string(i),1,"rit"+std::to_string(i%40),i}); Check(had.size()==Bewaard && had[0].id=="i59" && PakjesUnpack(PakjesPack(had)).size()==Bewaard,"two dozen, the newest first"); }
    std::printf(Bad?"%d NOT GOOD\n":"the post is good\n",Bad); return Bad?1:0;
}
