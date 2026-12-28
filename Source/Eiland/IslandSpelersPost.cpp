#include "IslandSpelersPost.h"
#include <algorithm>
#include <cstdlib>

namespace island::spelers
{
namespace
{
bool Tidy(const std::string& s,size_t most) { return !s.empty() && s.size()<=most && std::all_of(s.begin(),s.end(),[](unsigned char c) { return (c>='a' && c<='z') || (c>='A' && c<='Z') || (c>='0' && c<='9') || c=='_' || c=='-'; }); }
bool Whole(const Pakje& p) { return Tidy(p.id,40) && Tidy(p.rit,40) && p.van>=0 && p.van<=Most && p.verf>=-1 && p.verf<=0xffffff; }
std::string One(const Pakje& p) { return p.id+","+std::to_string(p.van)+","+p.rit+","+std::to_string(p.verf); }
Pakje From(const std::string& s)
{
    std::vector<std::string> part(1); for(const char c:s) if(c==',') part.emplace_back(); else part.back()+=c;
    Pakje p; if(part.size()<4) return p;
    p.id=part[0]; p.van=std::atoi(part[1].c_str()); p.rit=part[2]; p.verf=std::atoi(part[3].c_str()); return p;
}
}

std::string PakjesPack(const std::vector<Pakje>& had) { std::string s; for(const Pakje& p:had) s+=(s.empty()?"":";")+One(p); return s; }
std::vector<Pakje> PakjesUnpack(const std::string& line)
{
    std::vector<Pakje> all; size_t at=0;
    while(at<=line.size() && all.size()<Bewaard) {
        const size_t end=std::min(line.find(';',at),line.size()); std::string s=line.substr(at,end-at); while(!s.empty() && (s.back()=='\r' || s.back()=='\n')) s.pop_back();
        if(const Pakje p=From(s); Whole(p)) all.push_back(p);
        at=end+1;
    }
    return all;
}
void Krijgt(std::vector<Pakje>& had,const Pakje& nieuw)
{
    had.erase(std::remove_if(had.begin(),had.end(),[&](const Pakje& p) { return p.rit==nieuw.rit || p.id==nieuw.id; }),had.end());
    had.insert(had.begin(),nieuw); if(had.size()>Bewaard) had.resize(Bewaard);
}

// Beside it first, then in its place: a reader never finds half a note.
bool Post::Put(int id,const std::string& name,const std::string& text)
{
    const std::string at=Box(id)+"/"+name; return disk_.Make(Box(id)) && disk_.Write(at+".new",text) && disk_.Move(at+".new",at);
}
bool Post::Geef(int aan,Pakje p,const std::string& stamp)
{
    p.id=stamp+"-"+std::to_string(p.van); return aan!=p.van && aan>=0 && Whole(p) && Put(aan,"pakje-"+std::to_string(p.van)+".txt","pakje="+One(p)+"\n");
}
std::vector<Pakje> Post::Kijk(int id,const std::vector<Pakje>& had)
{
    std::vector<Pakje> all;
    for(int van=0;van<=Most;van++) {
        std::string text; if(van==id || !disk_.Read(Box(id)+"/pakje-"+std::to_string(van)+".txt",text)) continue;
        std::string s=Line(text,"pakje"); while(!s.empty() && (s.back()=='\r' || s.back()=='\n')) s.pop_back();
        const Pakje p=From(s); if(!Whole(p) || p.van!=van || std::any_of(had.begin(),had.end(),[&](const Pakje& h) { return h.id==p.id; })) continue;
        all.push_back(p);
    }
    std::sort(all.begin(),all.end(),[](const Pakje& a,const Pakje& b) { return a.id<b.id; });         // in the order in which they were given
    return all;
}
void Post::Gelezen(int id,const std::vector<Pakje>& had)
{
    for(int van=0;van<=Most;van++) {
        const std::string at=Box(id)+"/pakje-"+std::to_string(van)+".txt"; std::string text; if(!disk_.Read(at,text)) continue;
        std::string s=Line(text,"pakje"); while(!s.empty() && (s.back()=='\r' || s.back()=='\n')) s.pop_back();
        const Pakje p=From(s); if(std::any_of(had.begin(),had.end(),[&](const Pakje& h) { return h.id==p.id; })) disk_.Drop(at);
    }
}
bool Post::Dank(int aan,int van) { return aan!=van && aan>=0 && van>=0 && disk_.There(book_.Folder(aan)) && Put(aan,"dank-"+std::to_string(van)+".txt","dank\n"); }
int Post::Bedankt(int id)
{
    for(int van=0;van<=Most;van++) { const std::string at=Box(id)+"/dank-"+std::to_string(van)+".txt"; if(van!=id && disk_.There(at) && disk_.Drop(at)) return van; }
    return Nobody;
}
}
