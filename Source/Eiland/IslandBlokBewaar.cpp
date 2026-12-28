// See IslandBlokBewaar.h.
#include "IslandBlokBewaar.h"
#include <algorithm>

namespace island::blok
{
namespace
{
std::vector<std::string> Ouder(spelers::Disk& d,const std::string& bij)
{
    std::vector<std::string> uit; for(const auto& e:d.List(bij)) if(!e.folder && e.name.size()>5 && e.name[0]>='0' && e.name[0]<='9' && e.name.compare(e.name.size()-5,5,".blok")==0) uit.push_back(e.name);
    std::sort(uit.begin(),uit.end()); return uit;
}
}
bool Kluis::Lees(spelers::Disk& d,const std::string& stempel,const std::function<bool(const std::string&)>& goed,std::string& verteld)
{
    const std::string nu=map+"/"+naam+".blok"; std::string b; verteld.clear();
    const bool is=d.Read(nu,b) && !b.empty(); if(is && goed(b)) return true;
    if(is) { d.Make(map+"/"+naam); d.Write(map+"/"+naam+"/kapot-"+stempel+".blok",b); verteld="his island of blocks does not read, it was put aside"; kopie=true; }      // that one never pushes a good copy out
    std::string c; if(d.Read(nu+".new",c) && !c.empty() && goed(c)) { d.Move(nu+".new",nu); verteld+="; he goes on with the one that was just being written"; return true; }
    const auto ouder=Ouder(d,map+"/"+naam); for(size_t n=ouder.size();n-->0;) if(d.Read(map+"/"+naam+"/"+ouder[n],c) && goed(c)) { verteld+="; he goes on with the copy "+ouder[n]; return true; }
    return false;
}
bool Kluis::Schrijf(spelers::Disk& d,const std::string& stempel,const std::string& bytes)
{
    if(bytes.empty() || map.empty()) return false;
    const std::string nu=map+"/"+naam+".blok"; std::string b;
    if(!kopie) {
        // Before the first one of today: what was there.
        if(d.Read(nu,b) && !b.empty()) { d.Make(map+"/"+naam); if(d.Write(map+"/"+naam+"/"+stempel+".blok",b)) { kopie=true; auto ouder=Ouder(d,map+"/"+naam); for(size_t n=0;n+5<ouder.size();n++) d.Drop(map+"/"+naam+"/"+ouder[n]); } }
        else kopie=true;
    }
    if(!d.Write(nu+".new",bytes) || !d.Read(nu+".new",b) || b!=bytes) return false;
    return d.Move(nu+".new",nu);
}
}
