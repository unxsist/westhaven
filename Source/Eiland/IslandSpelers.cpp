#include "IslandSpelers.h"
#include <algorithm>
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <chrono>
#include <ctime>
#include <filesystem>
#include <cwchar>
#include <set>
#include <system_error>
#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#include <share.h>
#include <sys/stat.h>
extern "C" {          // these four are all it needs of Windows
__declspec(dllimport) void* __stdcall CreateMutexW(struct _SECURITY_ATTRIBUTES*,int,const wchar_t*);
__declspec(dllimport) unsigned long __stdcall WaitForSingleObject(void*,unsigned long);
__declspec(dllimport) int __stdcall ReleaseMutex(void*);
__declspec(dllimport) int __stdcall CloseHandle(void*);
}
#else
#include <fcntl.h>
#include <sys/file.h>
#include <unistd.h>
#endif

namespace island::spelers
{
// ---------------------------------------------------------------- the disk of the PC
namespace
{
namespace fs=std::filesystem;
fs::path Path(const std::string& p) { return fs::path(std::u8string(p.begin(),p.end())); }
std::string Words(const fs::path& p) { const auto u=p.u8string(); return std::string(u.begin(),u.end()); }

struct PC : Disk
{
    bool Read(const std::string& path,std::string& out) override
    {
        out.clear();
#ifdef _WIN32
        FILE* f=nullptr; if(_wfopen_s(&f,Path(path).c_str(),L"rb") || !f) return false;
#else
        FILE* f=std::fopen(path.c_str(),"rb"); if(!f) return false;
#endif
        char part[65536]; size_t n=0; while((n=std::fread(part,1,sizeof part,f))>0) out.append(part,n);
        const bool good=!std::ferror(f); std::fclose(f); return good;
    }
    bool Write(const std::string& path,const std::string& bytes) override
    {
        // A save that Windows still had in its memory when the power went is a file of zeros. So it is only "written" when the disk says so.
#ifdef _WIN32
        int f=-1; if(_wsopen_s(&f,Path(path).c_str(),_O_WRONLY|_O_CREAT|_O_TRUNC|_O_BINARY,_SH_DENYWR,_S_IREAD|_S_IWRITE) || f<0) return false;
        const auto put=[&](const char* p,size_t n) { return _write(f,p,unsigned(n)); }; const auto flush=[&] { return _commit(f)==0; }; const auto shut=[&] { return _close(f)==0; };
#else
        const int f=::open(path.c_str(),O_WRONLY|O_CREAT|O_TRUNC,0644); if(f<0) return false;
        const auto put=[&](const char* p,size_t n) { return ::write(f,p,n); }; const auto flush=[&] { return ::fsync(f)==0; }; const auto shut=[&] { return ::close(f)==0; };
#endif
        size_t at=0; bool good=true;
        while(good && at<bytes.size()) { const auto n=put(bytes.data()+at,std::min<size_t>(bytes.size()-at,1u<<20)); good=n>0; if(good) at+=size_t(n); }
        good=good && flush(); const bool closed=shut(); return good && closed;
    }
    bool Move(const std::string& from,const std::string& to) override
    {
        std::error_code e; if(fs::is_directory(Path(from),e) && fs::exists(Path(to),e)) return false;
        fs::rename(Path(from),Path(to),e); return !e;
    }
    bool Make(const std::string& folder) override { std::error_code e; fs::create_directories(Path(folder),e); return fs::is_directory(Path(folder),e); }
    bool Drop(const std::string& path) override { std::error_code e; fs::remove_all(Path(path),e); return !fs::exists(Path(path),e); }
    bool There(const std::string& path) override { std::error_code e; return fs::exists(Path(path),e); }
    int64_t When(const std::string& path) override
    {
        std::error_code e; const auto t=fs::last_write_time(Path(path),e); if(e) return 0;
        return int64_t(std::time(nullptr))-int64_t(std::chrono::duration_cast<std::chrono::seconds>(fs::file_time_type::clock::now()-t).count());
    }
    std::vector<Entry> List(const std::string& folder) override
    {
        std::vector<Entry> all; std::error_code e;
        for(fs::directory_iterator i(Path(folder),e),end;!e && i!=end;i.increment(e)) { std::error_code sort; all.push_back({Words(i->path().filename()),i->is_directory(sort)}); }
        std::sort(all.begin(),all.end(),[](const Entry& a,const Entry& b) { return a.name<b.name; }); return all;
    }
    std::shared_ptr<void> Claim(const std::string& path) override
    {
        // Twice in the same game is a no as well.
        static std::atomic_flag door; static std::set<std::string>& own=*new std::set<std::string>;          // (never cleared away: whoever holds a claim when the game closes gives it back after everything static has gone) no std::mutex: with an older msvcp140.dll on the PC that falls over
        struct Hold { Hold() { while(door.test_and_set()) {} } ~Hold() { door.clear(); } }; const Hold hold;
        if(own.count(path)) return nullptr;
        const auto keep=[&](auto give) { own.insert(path); return std::shared_ptr<void>(new int(0),[path,give](void* p) { const Hold hold2; give(); own.erase(path); delete static_cast<int*>(p); }); };
#ifdef _WIN32
        // No open file but a mutex, which Windows gives free as soon as the thread that had it is gone. A game that fell over can hang on for minutes with
        // one thread that empties the graphics card, and his own card must not stay grey as long as that.
        uint64_t h=1469598103934665603ull; std::error_code e; for(const char c:Words(fs::absolute(Path(path),e))) { h^=uint8_t(c=='\\'?'/':c>='A' && c<='Z'?c+32:c); h*=1099511628211ull; }
        wchar_t name[64]; std::swprintf(name,64,L"Local\\WesthavenSpeler-%016llx",static_cast<unsigned long long>(h));
        void* m=CreateMutexW(nullptr,0,name); if(!m) return keep([] {});
        const unsigned long got=WaitForSingleObject(m,0); if(got!=0 && got!=0x80) { CloseHandle(m); return nullptr; }       // 0x80: whoever had it is gone
        return keep([m] { ReleaseMutex(m); CloseHandle(m); });
#else
        const int f=::open(path.c_str(),O_RDWR|O_CREAT|O_CLOEXEC,0644); if(f<0) return keep([] {});                        // a disk that takes nothing is no reason to say that everybody plays already
        if(::flock(f,LOCK_EX|LOCK_NB)) { ::close(f); return nullptr; }
        return keep([f] { ::close(f); });
#endif
    }
};
int Number(const std::string& s) { return int(std::strtol(s.c_str(),nullptr,10)); }
int Stars(const std::string& text) { const std::string v=Line(text,"stars"); return int(std::count(v.begin(),v.end(),'1')); }
int Points(const std::string& text) { int version=0; unsigned done=0; int xp=0; std::sscanf(Line(text,"story").c_str(),"%d %u %d",&version,&done,&xp); return xp; }
std::string Mark(const std::string& bytes)              // which save it was: how long, and a number made of all of it
{
    uint64_t h=1469598103934665603ull; for(const char c:bytes) { h^=uint8_t(c); h*=1099511628211ull; }
    char s[64]; std::snprintf(s,sizeof s,"%zu %016llx",bytes.size(),static_cast<unsigned long long>(h)); return s;
}
}

Disk& Real() { static PC pc; return pc; }

std::string Stamp()
{
    const std::time_t now=std::time(nullptr); std::tm t{};
#ifdef _WIN32
    localtime_s(&t,&now);
#else
    localtime_r(&now,&t);
#endif
    char s[32]; std::strftime(s,sizeof s,"%Y-%m-%d_%H-%M-%S",&t); return s;
}

// ---------------------------------------------------------------- the text of a save
std::string Plain(const std::string& b)
{
    if(b.size()>=3 && b.compare(0,3,"\xef\xbb\xbf")==0) return b.substr(3);
    if(b.size()<2 || b[0]!='\xff' || b[1]!='\xfe') return b;
    std::string out; out.reserve(b.size()/2);
    for(size_t i=2;i+1<b.size();i+=2) {
        uint32_t c=uint8_t(b[i])|uint32_t(uint8_t(b[i+1]))<<8;
        if(c>=0xd800 && c<0xdc00 && i+3<b.size()) { const uint32_t d=uint8_t(b[i+2])|uint32_t(uint8_t(b[i+3]))<<8; if(d>=0xdc00 && d<0xe000) { c=0x10000+((c-0xd800)<<10)+(d-0xdc00); i+=2; } }
        if(c<0x80) out+=char(c);
        else if(c<0x800) { out+=char(0xc0|c>>6); out+=char(0x80|(c&63)); }
        else if(c<0x10000) { out+=char(0xe0|c>>12); out+=char(0x80|(c>>6&63)); out+=char(0x80|(c&63)); }
        else { out+=char(0xf0|c>>18); out+=char(0x80|(c>>12&63)); out+=char(0x80|(c>>6&63)); out+=char(0x80|(c&63)); }
    }
    return out;
}
std::string Packed(const std::string& text)
{
    // With a strange letter in it the old game needs to be told which alphabet this is.
    return std::any_of(text.begin(),text.end(),[](char c) { return static_cast<unsigned char>(c)>127; })?"\xef\xbb\xbf"+text:text;
}
std::string Line(const std::string& text,const char* key)
{
    const std::string want=std::string(key)+"=";
    for(size_t at=0;at<text.size();) {
        const size_t end=std::min(text.find('\n',at),text.size());
        if(text.compare(at,want.size(),want)==0) { std::string v=text.substr(at+want.size(),end-at-want.size()); if(!v.empty() && v.back()=='\r') v.pop_back(); return v; }
        at=end+1;
    }
    return {};
}
static bool Has(const std::string& text,const char* key)
{
    const std::string want=std::string(key)+"="; return text.compare(0,want.size(),want)==0 || text.find("\n"+want)!=std::string::npos;
}
Health Check(const std::string& bytes)
{
    if(bytes.empty()) return Health::None;
    if(bytes[0]=='\xff' && bytes.size()%2) return Health::Broken;
    const std::string text=Plain(bytes);
    if(text.empty() || text.find('\0')!=std::string::npos || text.back()!='\n') return Health::Broken;
    if(!Has(text,"stars") || !Has(text,"story")) return Health::Broken;
    // Since 23 December the lines with what he built are the last ones: without them it was cut off exactly between two lines.
    if(Line(text,"land")=="2" && !Has(text,"bouw")) return Health::Broken;
    const std::string stars=Line(text,"stars");
    return std::all_of(stars.begin(),stars.end(),[](char c) { return c=='0' || c=='1'; })?Health::Good:Health::Broken;
}
bool Shrunk(const std::string& now,const std::string& before)
{
    const std::string a=Plain(now),b=Plain(before);
    return a.size()*10<b.size()*6 || Stars(a)+3<Stars(b) || Points(a)*2+20<Points(b);
}

// ---------------------------------------------------------------- the card
std::string Wie(int kleur,const std::string& naam) { return std::to_string(kleur)+","+naam; }
void ReadWie(const std::string& v,int& kleur,std::string& naam)
{
    if(v.empty()) return;
    const size_t c=v.find(','); const int k=Number(v); if(k>=0 && k<Tints) kleur=k;
    naam=c==std::string::npos?std::string():CleanName(v.substr(c+1));
}
const char* const Names[]={"","Grote broer","Kleine broer","Grote zus","Kleine zus","Papa","Mama","Opa","Oma","Vriend","Vriendin","Piloot","Racer","Kapitein","Bouwer"};
const int NameCount=int(sizeof Names/sizeof *Names);
std::string CleanName(const std::string& naam)
{
    std::string out; int many=0;
    for(size_t i=0;i<naam.size() && many<16;many++) {
        const unsigned char c=static_cast<unsigned char>(naam[i]); const size_t n=c<0x80?1:c<0xc0?1:c<0xe0?2:c<0xf0?3:4;
        if(c<0x80?(c>=32 && c!=127 && c!='=' && c!=','):n>1 && i+n<=naam.size()) out+=naam.substr(i,n);
        i+=n;
    }
    while(!out.empty() && out.back()==' ') out.pop_back();
    while(!out.empty() && out.front()==' ') out.erase(0,1);
    return out;
}
Card CardOf(const std::string& bytes,int id)
{
    static const int First[Most+1]={2,0,1,3,4,5,0};           // his own colour until somebody chooses another one: his father blue, the first one red
    Card c; c.id=id; c.kleur=First[id<0 || id>Most?0:id]; if(id==Papa) c.naam="Papa";
    const std::string text=Plain(bytes);
    c.stars=Stars(text); c.ride=Line(text,"ride"); if(const std::string m=Line(text,"music"); m=="0" || m=="1") c.music=Number(m);
    { const std::string r=Line(text,"records"); for(size_t at=0;at<r.size();) { const size_t to=std::min(r.find(',',at),r.size()); if(std::strtod(r.substr(at,to-at).c_str(),nullptr)>0.) c.cups++; at=to+1; } }
    { Saga s; s.Unpack(Line(text,"story")); c.look=s.look; c.look.grown=Line(text,"groot")=="1"?1:0; }
    { int breed=0,collar=0,met=0; if(std::sscanf(Line(text,"hond").c_str(),"%d,%d,%d",&breed,&collar,&met)==3 && met) c.breed=breed; }
    ReadWie(Line(text,"wie"),c.kleur,c.naam);
    return c;
}

// ---------------------------------------------------------------- a new one
Look Child(int which)
{
    // head (short, curly, spiky, wavy, ponytail, plaits, afro, buzz, bob), clothes, hat, skin, hair, and the colours of what he wears
    static const int Kind[Children][9]={{1,0,0,1,0,0,0,0,0},{2,0,0,0,3,3,1,1,0},{4,0,0,1,5,7,7,3,0},{6,0,0,4,1,2,2,0,0},{5,0,0,3,1,8,0,6,0},{0,0,0,2,6,5,3,4,0}};
    const int* k=Kind[((which%Children)+Children)%Children];
    Look l; l.head=k[0]; l.outfit=k[1]; l.hat=k[2]; l.skin=k[3]; l.hair=k[4]; l.top=k[5]; l.lower=k[6]; l.shoes=k[7]; l.hatTint=k[8]; return l;
}
std::string Fresh(int child,int kleur)
{
    Saga s; s.look=Child(child);
    return "land=2\nstars=\nwie="+Wie(kleur,"")+"\nspeler=0,0,0\nstory="+s.Pack()+"\nbouw=\n";
}

// ---------------------------------------------------------------- all of them
std::string Book::Folder(int id) const
{
    if(id==Papa) return saved_+"/Papa";
    return old_?saved_:Room_()+"/"+std::to_string(id<1?1:id);
}
bool Book::CopyAll(const std::string& from,const std::string& to,int deep)
{
    if(deep>6 || !disk_.Make(to)) return false;
    for(const auto& e:disk_.List(from)) {
        const std::string a=from+"/"+e.name,b=to+"/"+e.name;
        if(e.folder) { if(!CopyAll(a,b,deep+1)) return false; continue; }
        std::string bytes,back; if(!disk_.Read(a,bytes) || !disk_.Write(b,bytes) || !disk_.Read(b,back) || back!=bytes) return false;
    }
    return true;
}
// Everything into a folder with another name first. It only gets its real name when all of it is there and has been read back: either he is whole, or he is not there.
bool Book::Bring(int id)
{
    const std::string wet=Room_()+"/."+std::to_string(id)+".nieuw",old=saved_+"/Westhaven.sav"; std::string bytes,back;
    disk_.Drop(wet);
    bool good=disk_.Make(wet) && disk_.Read(old,bytes) && disk_.Write(wet+"/Westhaven.sav",bytes) && disk_.Read(wet+"/Westhaven.sav",back) && back==bytes;
    for(const char* with:{"Fotoboek","Kaart"}) if(good && disk_.There(saved_+"/"+with)) good=CopyAll(saved_+"/"+with,wet+"/"+with);
    if(good) good=disk_.Move(wet,Room_()+"/"+std::to_string(id));
    if(!good) disk_.Drop(wet);
    return good;
}
bool Book::Open(const std::string& stamp)
{
    old_=false;
    const std::string room=Room_(),done=room+"/Verhuisd.txt",sav=saved_+"/Westhaven.sav";
    if(!disk_.Make(room)) { old_=true; Say("the disk takes no folder: one player, on the old place"); return true; }
    // Two halves of one screen begin at the same moment: one of them moves, the other one waits for it.
    const auto mine=disk_.Claim(room+"/.verhuizing");
    if(!mine) return false;
    for(const auto& e:disk_.List(room)) if(e.folder && e.name.size()>6 && e.name[0]=='.' && e.name.compare(e.name.size()-6,6,".nieuw")==0) {
        Say("cut off last time, done again: "+e.name); disk_.Drop(room+"/"+e.name);
    }
    std::string was,text; const bool moved=disk_.Read(done,was); const bool there=disk_.Read(sav,text) && !text.empty();
    const std::string mark=there?Mark(text):std::string("0 none");
    const auto Remember=[&] { return disk_.Write(done+".new",mark+"\n"+stamp+"\n") && disk_.Move(done+".new",done); };
    if(moved && was.compare(0,mark.size(),mark)==0) return true;                  // the ordinary start
    if(!moved && disk_.There(room+"/1")) { Say("the move was whole, only the word of it was missing"); Remember(); return true; }
    if(!there) { if(!moved) Remember(); return true; }                            // a new PC: nothing to move
    if(!moved) {
        if(Bring(1)) { Say("the save of before is player 1 now ("+mark+")"); Remember(); }
        else { old_=true; Say("the move did not succeed: he plays on the old place, nothing is lost"); }
        return true;
    }
    // Moved already, and yet another save on the old place: somebody played the old game since, or put a save of another PC there.
    if(Check(text)!=Health::Good) { Say("another save on the old place, but it does not read"); return true; }
    std::string one; const bool same=disk_.Read(room+"/1/Westhaven.sav",one) && was.compare(0,Mark(one).size(),Mark(one))==0;
    if(same) {                               // he has not played here since: then this is simply how far he is now
        if(Save(1,text)) { Say("player 1 went on in the old game: brought up to date"); Remember(); }
        return true;
    }
    if(const int id=Free(); id!=Nobody && int(All().size())<Most && Bring(id)) { Say("another save on the old place: that is player "+std::to_string(id)+" now"); Remember(); }
    return true;
}

std::vector<int> Book::All()
{
    std::vector<int> all;
    const auto has=[&](const std::string& f) { return disk_.There(f+"/Westhaven.sav") || disk_.There(f+"/Westhaven.sav.new") || disk_.There(f+"/Kopie"); };
    if(old_) { if(has(saved_)) all.push_back(1); }
    else for(int i=1;i<=Most;i++) if(has(Folder(i))) all.push_back(i);
    if(has(Folder(Papa))) all.push_back(Papa);
    return all;
}
int Book::Free() { for(int i=1;i<=Most;i++) if(!disk_.There(Folder(i))) return i; return Nobody; }

std::vector<Card> Book::Cards(int mine)
{
    std::vector<Card> cards;
    for(const int id:All()) {
        const std::string f=Folder(id); std::string bytes; disk_.Read(f+"/Westhaven.sav",bytes);
        if(Check(bytes)!=Health::Good) {
            // His face stays on the screen, also when the save does not read: the newest good copy knows it too.
            std::string other; const auto older=Older(id);
            for(size_t i=older.size();i-->0;) if(disk_.Read(f+"/Kopie/"+older[i],other) && Check(other)==Health::Good) { bytes=other; break; }
        }
        Card c=CardOf(bytes,id); c.when=disk_.When(f+"/Westhaven.sav"); c.taken=id!=mine && !old_ && !Claim(id); cards.push_back(std::move(c));
    }
    return cards;
}

int Book::New(int child,int kleur,const std::string& stamp)
{
    if(!Room()) return Nobody;
    const int id=Free(); if(id==Nobody) return Nobody;
    const std::string wet=Room_()+"/."+std::to_string(id)+".nieuw",text=Fresh(child,kleur); std::string back;
    disk_.Drop(wet);
    if(!disk_.Make(wet) || !disk_.Write(wet+"/Westhaven.sav",text) || !disk_.Read(wet+"/Westhaven.sav",back) || back!=text || !disk_.Move(wet,Folder(id))) { disk_.Drop(wet); Say("no new player: the disk does not take it"); return Nobody; }
    Say("player "+std::to_string(id)+" is new ("+stamp+")"); Note(id); return id;
}

std::vector<std::string> Book::Older(int id)
{
    std::vector<std::string> all;
    for(const auto& e:disk_.List(Folder(id)+"/Kopie")) if(!e.folder && e.name.size()>4 && e.name[0]>='0' && e.name[0]<='9' && e.name.compare(e.name.size()-4,4,".sav")==0) all.push_back(e.name);
    std::sort(all.begin(),all.end()); return all;
}
std::string Book::Load(int id,const std::string& stamp,std::string& told)
{
    told.clear(); const std::string f=Folder(id),sav=f+"/Westhaven.sav"; std::string bytes,other;
    disk_.Read(sav,bytes); const Health is=Check(bytes); if(is==Health::Good) return bytes;
    std::string from;
    if(disk_.Read(sav+".new",other) && Check(other)==Health::Good) from="the one that was just being written";
    else { const auto older=Older(id); for(size_t i=older.size();i-->0 && from.empty();) if(disk_.Read(f+"/Kopie/"+older[i],other) && Check(other)==Health::Good) from="the copy "+older[i]; }
    if(is==Health::Broken) {                 // nothing is thrown away: what does not read is put beside the copies, for whoever wants to look at it
        disk_.Make(f+"/Kopie"); disk_.Write(f+"/Kopie/kapot-"+stamp+".sav",bytes);
    }
    if(from.empty()) { if(is==Health::Broken) told="the save does not read and there is no copy: he gets what is left of it"; return bytes; }
    told=std::string(is==Health::None?"the save is gone":"the save does not read")+": he goes on with "+from;
    Save(id,other); return other;
}
bool Book::Keep(int id,const std::string& stamp,std::string& told)
{
    const std::string f=Folder(id),k=f+"/Kopie",less=k+"/kleiner.txt"; std::string bytes,before;
    if(!disk_.Read(f+"/Westhaven.sav",bytes) || Check(bytes)!=Health::Good) { told="no copy: the save is not good"; return false; }
    auto older=Older(id);
    while(!older.empty() && (!disk_.Read(k+"/"+older.back(),before) || Check(before)!=Health::Good)) older.pop_back();
    if(!older.empty()) {
        if(before==bytes) { told="no copy: nothing changed since the last one"; return false; }
        if(Shrunk(bytes,before)) {
            // Suddenly much less: that must not push the good ones out. When it stays like that three evenings long, he meant it.
            std::string count; disk_.Read(less,count); const int n=Number(count)+1;
            if(n<3) { disk_.Write(less,std::to_string(n)+"\n"); told="no copy: much smaller than the last one, seen "+std::to_string(n)+" times"; return false; }
        }
    }
    if(disk_.There(less)) disk_.Drop(less);
    std::string back; const std::string wet=k+"/.nieuw",to=k+"/"+stamp+".sav";
    if(!disk_.Make(k) || !disk_.Write(wet,bytes) || !disk_.Read(wet,back) || back!=bytes || !disk_.Move(wet,to)) { told="no copy: the disk does not take it"; return false; }
    // Too many: first one that has a newer one of the same day behind it, else the oldest. An evening of changing places does not push last week out.
    const auto day=[](const std::string& name) { return name.substr(0,name.find('_')); };
    for(older=Older(id);older.size()>size_t(Copies);) { size_t out=0; for(size_t i=0;i+1<older.size();i++) if(day(older[i])==day(older[i+1])) { out=i; break; } disk_.Drop(k+"/"+older[out]); older.erase(older.begin()+std::ptrdiff_t(out)); }
    told="copy "+stamp+", "+std::to_string(older.size())+" of them now"; return true;
}
bool Book::Save(int id,const std::string& bytes)
{
    const std::string sav=Folder(id)+"/Westhaven.sav"; disk_.Make(Folder(id));
    return disk_.Write(sav+".new",bytes) && disk_.Move(sav+".new",sav);
}
void Book::Note(int id)
{
    std::string bytes; if(!disk_.Read(Folder(id)+"/Westhaven.sav",bytes) || Check(bytes)!=Health::Good) return;
    const Card c=CardOf(bytes,id); static const char* Colour[Tints]={"rood","groen","blauw","oranje","paars","zeegroen"};
    const std::string text="Gemaakt uit Westhaven.sav; het spel leest dit niet.\nnaam="+c.naam+"\nkleur="+Colour[c.kleur]+"\nsterren="+std::to_string(c.stars)+"\nbekers="+std::to_string(c.cups)+"\nlaatste rit="+c.ride+
        "\ngezicht="+std::to_string(c.look.head)+","+std::to_string(c.look.skin)+","+std::to_string(c.look.hair)+"\n";
    std::string was; if(!disk_.Read(Folder(id)+"/Speler.txt",was) || was!=text) disk_.Write(Folder(id)+"/Speler.txt",text);
}
bool Book::Name(int id,int kleur,const std::string& naam)
{
    const auto mine=Claim(id); if(!mine) return false;                       // he plays at this moment: then his own game writes it
    std::string bytes; if(!disk_.Read(Folder(id)+"/Westhaven.sav",bytes) || Check(bytes)!=Health::Good) return false;
    const std::string line="wie="+Wie(kleur,CleanName(naam)); std::string text=Plain(bytes);
    size_t at=text.compare(0,4,"wie=")==0?0:text.find("\nwie="); if(at==std::string::npos) at=text.find("bouw="),text.insert(at==std::string::npos?text.size():at,line+"\n");
    else { if(at) at++; const size_t end=text.find('\n',at); text.replace(at,end-at,line); }
    if(Check(text)!=Health::Good || !Save(id,Packed(text))) return false;
    Note(id); return true;
}
bool Book::Remove(int id,const std::string& stamp)
{
    if(old_ || !disk_.There(Folder(id))) return false;
    { const auto mine=Claim(id); if(!mine) return false; }
    if(!disk_.Make(Room_()+"/Bin") || !disk_.Move(Folder(id),Room_()+"/Bin/"+stamp+"-"+std::to_string(id))) { Say("player "+std::to_string(id)+" stays: the disk does not take it"); return false; }
    Say("player "+std::to_string(id)+" is in the bin"); return true;
}
bool Book::Binned() { if(old_) return false; for(const auto& e:disk_.List(Room_()+"/Bin")) if(e.folder) return true; return false; }
int Book::Back()
{
    if(old_) return Nobody;
    std::string last; for(const auto& e:disk_.List(Room_()+"/Bin")) if(e.folder && e.name>last) last=e.name;
    const size_t dash=last.rfind('-'); if(last.empty() || dash==std::string::npos) return Nobody;
    int id=Number(last.substr(dash+1));
    if(id==Papa?disk_.There(Folder(Papa)):id<1 || id>Most || disk_.There(Folder(id))) id=Free();
    if(id==Nobody || int(All().size())>=Most || !disk_.Move(Room_()+"/Bin/"+last,Folder(id))) return Nobody;
    Say("player "+std::to_string(id)+" is back out of the bin"); return id;
}
static std::string LastFile(const std::string& room,int side) { return room+(side==1?"/Laatst-rechts.txt":"/Laatst.txt"); }
int Book::Last(int side)
{
    const auto all=All(); std::string text; if(disk_.Read(LastFile(Room_(),side),text) && !text.empty()) { const int id=Number(text); if(std::find(all.begin(),all.end(),id)!=all.end()) return id; }
    if(side==1) return Papa;                 // the right half is his father's until somebody else sits there
    int best=Nobody; int64_t when=-1; for(const int id:all) if(id!=Papa) if(const int64_t t=disk_.When(Folder(id)+"/Westhaven.sav"); t>when) { when=t; best=id; }
    return best!=Nobody?best:all.empty()?Nobody:all.front();
}
void Book::Last(int side,int id) { const std::string f=LastFile(Room_(),side); std::string was; const std::string now=std::to_string(id)+"\n"; if(!disk_.Read(f,was) || was!=now) { if(disk_.Write(f+".new",now)) disk_.Move(f+".new",f); } }
}
