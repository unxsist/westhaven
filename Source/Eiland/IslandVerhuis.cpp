#include "IslandVerhuis.h"
#include "IslandSim.h"
#include "IslandSites.h"
#include "IslandBuild.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

namespace island
{
using build::Part; using build::Parts; using build::Builder;
double Former(double x,double y);                      // the ground of the first island (IslandFormer.cpp); in the middle it lay the same on land 2
namespace verhuis
{
namespace
{
// The places that moved on 27 December are the first rows of the table, up to the farm; the others had moved already when land 2 was written down.
bool Recent(const Site& s) { for(const Site& one:Sites()) { if(!std::strcmp(one.name,"boerderij")) return false; if(&one==&s) return true; } return false; }
const Site* On(double x,double y)
{
    for(const Site& s:Sites()) {
        if(!Recent(s)) break;
        const double a=std::max(0.,std::abs(x-s.x)-s.hx+s.round),b=std::max(0.,std::abs(y-s.y)-s.hy+s.round);
        if(std::hypot(a,b)-s.round<=0.) return &s;
    }
    return nullptr;
}
std::vector<std::string> Cut(const std::string& t,char at)
{
    std::vector<std::string> out(1); for(char c:t) { if(c==at) out.emplace_back(); else out.back().push_back(c); } return out;
}
// Whole numbers with a comma between them; false when anything else stands there.
bool Numbers(const std::string& t,std::vector<long>& out)
{
    out.clear(); const char* p=t.c_str(); if(!*p) return false;
    while(true) { char* e=nullptr; const long v=std::strtol(p,&e,10); if(e==p) return false; out.push_back(v); if(!*e) return true; if(*e!=',') return false; p=e+1; }
}
struct Piece1 { std::vector<long> n; double x=0.,y=0.,z=0.,reach=0.; bool good=false; std::string text; };

std::string Built(const std::string& value)
{
    std::vector<Piece1> all;
    for(const std::string& one:Cut(value,';')) {
        if(one.empty()) continue;
        Piece1 p; p.text=one; p.good=Numbers(one,p.n) && p.n.size()==7 && p.n[0]>=0 && p.n[0]<Parts;
        if(p.good) { p.x=double(p.n[2])*.001; p.y=double(p.n[3])*.001; p.z=double(p.n[4])*.001; p.reach=Builder::Reach(Part(int(p.n[0]))); }
        all.push_back(std::move(p));
    }
    // What touches moves as one.
    std::vector<int> group(all.size()); for(size_t i=0;i<all.size();i++) group[i]=int(i);
    const auto root=[&](int i) { while(group[size_t(i)]!=i) i=group[size_t(i)]; return i; };
    for(size_t i=0;i<all.size();i++) for(size_t j=0;j<i;j++) if(all[i].good && all[j].good && std::hypot(all[i].x-all[j].x,all[i].y-all[j].y)<all[i].reach+all[j].reach+.6) group[size_t(root(int(i)))]=root(int(j));
    for(size_t k=0;k<all.size();k++) if(all[k].good && root(int(k))==int(k)) {
        std::vector<Piece1*> mine; for(size_t i=0;i<all.size();i++) if(root(int(i))==int(k)) mine.push_back(&all[i]);
        // On a place that moved: with all of it, exactly as far. The place most of it stands on decides.
        const Site* best=nullptr; int most=0,none=0;
        for(const Piece1* a:mine) { const Site* s=On(a->x,a->y); if(!s) { ++none; continue; } int n=0; for(const Piece1* b:mine) n+=On(b->x,b->y)==s; if(n>most) { most=n; best=s; } }
        double dx=0.,dy=0.,dz=0.;
        if(best && most>=none) { dx=best->nx-best->x; dy=best->ny-best->y; dz=best->lift; }
        else {
            // Beside those places, where the old middle lay flat: it stood on the ground, and that ground lies a little higher or lower now, or a bay came there.
            double low=1.e9; bool middle=true;
            for(const Piece1* a:mine) { middle&=a->x>-1446. && a->x<905. && std::abs(a->y)<240.; low=std::min(low,a->z-Former(a->x,a->y)); }
            if(!middle || std::abs(low)>.8) continue;
            double rise=0.; bool found=false;
            for(int ring=0;ring<=60 && !found;ring++) for(int a=0;a<(ring?12:1) && !found;a++) {
                const double r=ring*8.,u=r*std::cos(a*.5236+ring*.3),v=r*std::sin(a*.5236+ring*.3); double least=1.e9,up=-1.e9,down=1.e9; bool road=false;
                for(const Piece1* b:mine) {
                    const double now=Terrain(b->x+u,b->y+v),by=now-Former(b->x,b->y); least=std::min(least,now); up=std::max(up,by); down=std::min(down,by);
                    double away=0.,z=0.,along=0.; int which=0; road|=RoadNear(b->x+u,b->y+v,24.,away,z,which,along) && away<CountryRoads()[size_t(which)].half+b->reach+1.;
                }
                if(least<.4 || road || up-down>1.2 || SiteAt(mine[0]->x+u,mine[0]->y+v)) continue;
                dx=u; dy=v; rise=up; found=true;
            }
            dz=rise;
        }
        if(dx==0. && dy==0. && dz==0.) continue;
        for(Piece1* a:mine) {
            a->n[2]+=std::lround(dx*1000.); a->n[3]+=std::lround(dy*1000.); a->n[4]+=std::lround(dz*1000.);
            a->text.clear(); for(size_t q=0;q<a->n.size();q++) { if(q) a->text+=','; a->text+=std::to_string(a->n[q]); }
        }
    }
    std::string out; for(const Piece1& p:all) { out+=p.text; out+=';'; }
    return out;
}

// A line of the magic pencil: three numbers, then its points in tenths of a metre, each one seen from the last; how high is told from the ground there, and so it follows by itself.
std::string Drawn(const std::string& value)
{
    std::string out; bool begun=false;
    for(const std::string& line:Cut(value,'|')) {
        if(begun) out+='|';
        begun=true;
        std::vector<std::string> part=Cut(line,';'); std::vector<long> n; long x=0,y=0; const Site* best=nullptr; int here=0,total=0; bool good=part.size()>1;
        std::vector<const Site*> on;
        for(size_t k=1;k<part.size() && good;k++) { good=Numbers(part[k],n) && n.size()>=3; if(!good) break; x+=n[0]; y+=n[1]; on.push_back(On(double(x)*.1,double(y)*.1)); ++total; }
        if(good) for(const Site* s:on) if(s) { const int many=int(std::count(on.begin(),on.end(),s)); if(many>here) { here=many; best=s; } }
        if(!best || here*2<total) { out+=line; continue; }
        Numbers(part[1],n); n[0]+=std::lround((best->nx-best->x)*10.); n[1]+=std::lround((best->ny-best->y)*10.);
        part[1].clear(); for(size_t q=0;q<n.size();q++) { if(q) part[1]+=','; part[1]+=std::to_string(n[q]); }
        for(size_t k=0;k<part.size();k++) { if(k) out+=';'; out+=part[k]; }
    }
    return out;
}

// The flags he planted stand in the last field of what the director keeps: "deeds.walls.statues.tree.x_y_z,..." after the seventh semicolon (IslandWeet.cpp).
std::string Kept(const std::string& value)
{
    std::vector<std::string> part=Cut(value,';'); if(part.size()<8) return value;
    std::vector<std::string> words=Cut(part[7],'.'); if(words.size()!=5 || words[4].empty()) return value;
    std::string flags;
    for(const std::string& one:Cut(words[4],',')) {
        int x=0,y=0,z=0; if(!flags.empty()) flags+=',';
        double dx=0.,dy=0.; if(std::sscanf(one.c_str(),"%d_%d_%d",&x,&y,&z)!=3 || !Shift(x,y,dx,dy)) { flags+=one; continue; }
        flags+=std::to_string(x+int(std::lround(dx)))+"_"+std::to_string(y+int(std::lround(dy)))+"_"+std::to_string(z);
    }
    words[4]=flags; part[7].clear(); for(size_t k=0;k<words.size();k++) { if(k) part[7]+='.'; part[7]+=words[k]; }
    std::string out; for(size_t k=0;k<part.size();k++) { if(k) out+=';'; out+=part[k]; }
    return out;
}
}
bool Shift(double x,double y,double& dx,double& dy)
{
    const Site* s=On(x,y); dx=s?s->nx-s->x:0.; dy=s?s->ny-s->y:0.; return s && (dx!=0. || dy!=0.);
}
std::string Along(const std::string& save)
{
    std::vector<std::string> lines=Cut(save,'\n'); bool second=false;
    for(const std::string& l:lines) if(l.rfind("land=",0)==0) second=std::atoi(l.c_str()+5)==2;
    if(!second) return save;
    std::string out;
    for(size_t k=0;k<lines.size();k++) {
        std::string l=lines[k]; const bool back=!l.empty() && l.back()=='\r'; if(back) l.pop_back();
        if(l.rfind("land=",0)==0) l="land="+std::to_string(Land);
        else if(l.rfind("bouw=",0)==0) l="bouw="+Built(l.substr(5));
        else if(l.rfind("lijn=",0)==0) l="lijn="+Drawn(l.substr(5));
        else if(l.rfind("regie=",0)==0) l="regie="+Kept(l.substr(6));
        if(k) out+='\n';
        out+=l; if(back) out+='\r';
    }
    return out;
}
}
}
