// What he built or drew before 27 December 2026 (land=2) moves along with the place it stands on, and nothing else changes: IslandVerhuis.h.
// With a file as argument it takes that save, and tells numbers only, never what stands in it.
#include "IslandVerhuis.h"
#include "IslandSim.h"
#include "IslandSites.h"
#include "IslandBuild.h"
#include "IslandStrook.h"
#include <cmath>
#include <cstdio>
#include <fstream>
#include <memory>
#include <sstream>
#include <vector>
using namespace island; using build::Part;
namespace island { double Former(double x,double y); }
namespace
{
int bad=0;
void Say(bool good,const char* what) { if(!good) { ++bad; std::printf("  WRONG: %s\n",what); } }
std::string Flag(int part,double x,double y,double z) { char b[120]; std::snprintf(b,sizeof b,"%d,0,%ld,%ld,%ld,0,0;",part,std::lround(x*1000.),std::lround(y*1000.),std::lround(z*1000.)); return b; }
std::vector<std::string> Lines(const std::string& t) { std::vector<std::string> out; std::istringstream in(t); for(std::string l;std::getline(in,l);) out.push_back(l); return out; }
std::string Value(const std::string& t,const char* key) { for(const auto& l:Lines(t)) if(l.rfind(std::string(key)+"=",0)==0) return l.substr(std::string(key).size()+1); return ""; }
std::vector<Waypoint> Places(const std::string& bouw) { std::vector<Waypoint> out; std::istringstream in(bouw); for(std::string one;std::getline(in,one,';');) { long a=0,b=0,x=0,y=0,z=0; if(std::sscanf(one.c_str(),"%ld,%ld,%ld,%ld,%ld",&a,&b,&x,&y,&z)==5) out.push_back({double(x)*.001,double(y)*.001,double(z)*.001}); } return out; }
int Count(const std::string& t,char c) { int n=0; for(char one:t) n+=one==c; return n; }
}
int main(int argc,char** argv)
{
    // One crate on each place that moved, and one beside his house that has to stay.
    struct { const char* name; double x,y; } const Spots[]={{"stadion",770.,0.},{"stuntpark",-1300.,60.},{"kermis",-590.,120.},{"vliegveld",140.,5.},{"zandbak",-640.,30.}};
    const int crate=int(Part::Crate);
    for(const auto& s:Spots) {
        const std::string now=verhuis::Along("land=2\nstars=101\nbouw="+Flag(crate,s.x,s.y,3.)+Flag(crate,s.x+.9,s.y,3.)+"\n"); const auto p=Places(Value(now,"bouw")); double dx=0.,dy=0.;
        Say(p.size()==2 && verhuis::Shift(s.x,s.y,dx,dy) && std::abs(p[0].x-s.x-dx)<.002 && std::abs(p[0].y-s.y-dy)<.002 && std::abs(p[0].z-3.)<.002,s.name);
        Say(p.size()==2 && std::abs(p[1].x-p[0].x-.9)<.002 && std::abs(Terrain(p[0].x,p[0].y)-3.)<.06,"two that touch stay together, on the ground");
        Say(Value(now,"land")=="3" && Value(now,"stars")=="101","the rest of the save");
        Say(verhuis::Along(now)==now,"moving twice does nothing");
        // A line that begins there: only its first point changes.
        char l[120]; std::snprintf(l,sizeof l,"lijn=1,2,0;%ld,%ld,3;40,0,5;0,40,9\n",std::lround(s.x*10.),std::lround(s.y*10.)); const std::string drawn=Value(verhuis::Along(std::string("land=2\n")+l),"lijn"); long x=0,y=0;
        Say(std::sscanf(drawn.c_str(),"1,2,0;%ld,%ld,3;40,0,5;0,40,9",&x,&y)==2 && std::abs(double(x)*.1-s.x-dx)<.06 && std::abs(double(y)*.1-s.y-dy)<.06,"a line goes along");
    }
    const std::string home="land=2\nlijn=1,2,0;-25340,-920,3;40,0,5\nbouw="+Flag(crate,-752.,500.,4.9)+Flag(crate,-2510.,-124.,60.)+"\nregie=1;0;0;0;;;;\n"; std::string same=home; same[5]='3';
    Say(verhuis::Along(home)==same,"what stands where nothing moved stays to the letter");
    // Between the places, where the old flat middle was: on dry ground, not under it.
    for(double x=-1400.;x<900.;x+=70.) for(double y:{-70.,-170.,150.,200.}) {
        if(double dx=0.,dy=0.;verhuis::Shift(x,y,dx,dy)) continue;
        const double z=Former(x,y); if(z<.5) continue;
        const auto p=Places(Value(verhuis::Along("land=2\nbouw="+Flag(crate,x,y,z)+"\n"),"bouw")); const double now=Terrain(p[0].x,p[0].y);
        if(now<.3 || std::abs(p[0].z-now)>.7) { ++bad; std::printf("  WRONG: from %.0f, %.0f it came to %.0f, %.0f at %.2f where the ground lies at %.2f\n",x,y,p[0].x,p[0].y,p[0].z,now); }
    }
    Say(verhuis::Along("land=1\nbouw="+Flag(crate,770.,0.,3.)+"\n")=="land=1\nbouw="+Flag(crate,770.,0.,3.)+"\n","a save of the first island goes its own way");
    // Every landing strip: flat, nothing solid on it, and nothing high under the last piece of the way in.
    for(const auto& s:strook::Strips) {
        const double long_=std::hypot(s.x1-s.x0,s.y1-s.y0),ux=(s.x1-s.x0)/long_,uy=(s.y1-s.y0)/long_; double low=99.,high=-99.,over=-99.; int solid=0;
        for(double d=0.;d<=long_;d+=5.) for(double o:{-s.half,0.,s.half}) { const double z=Terrain(s.x0+ux*d-uy*o,s.y0+uy*d+ux*o); low=std::min(low,z); high=std::max(high,z); }
        for(double d=60.;d<=std::min(700.,long_*1.2);d+=10.) for(double o:{-15.,0.,15.}) { if(s.ends&1) over=std::max(over,Terrain(s.x0-ux*d-uy*o,s.y0-uy*d+ux*o)-s.z-d*.08); if(s.ends&2) over=std::max(over,Terrain(s.x1+ux*d-uy*o,s.y1+uy*d+ux*o)-s.z-d*.08); }
        std::ifstream in("Tests/World.txt"); for(std::string l;std::getline(in,l);) if(l[0]=='W') { std::istringstream w(l.substr(1)); double x,y,hx,hy,top,under; w>>x>>y>>hx>>hy>>top>>under;
            const double mx=x-s.x0,my=y-s.y0,on=mx*ux+my*uy,off=-mx*uy+my*ux,rx=std::abs(hx*ux)+std::abs(hy*uy),ry=std::abs(hx*uy)+std::abs(hy*ux); if(on+rx>0. && on-rx<long_ && std::abs(off)-ry<s.half-.5 && top>s.z+.35 && under<s.z+5.) { if(!solid++) std::printf("  on it: %.1f %.1f, %.2f to %.2f\n",x,y,under,top); } }
        std::printf("  strip %s: %.0f m, ground %.2f to %.2f under a floor at %.2f, the way in %.1f m free, %d solid things on it\n",s.name,long_,low,high,s.z,-over,solid);
        Say(low>s.z-.4 && high<s.z+.1 && over<0. && solid==0,"a plane can land there");
    }
    if(argc>1) {
        std::ifstream in(argv[1],std::ios::binary); std::stringstream all; all<<in.rdbuf(); const std::string was=all.str(),now=verhuis::Along(was); const auto a=Lines(was),b=Lines(now); int differ=0; Say(!was.empty() && a.size()==b.size(),"as many lines");
        for(size_t k=0;k<a.size() && k<b.size();k++) if(a[k]!=b[k]) { ++differ; std::printf("  the line %s changed\n",a[k].substr(0,a[k].find('=')).c_str()); }
        const auto p=Places(Value(was,"bouw")),q=Places(Value(now,"bouw")); Say(p.size()==q.size(),"as many things built"); int moved=0; for(size_t k=0;k<p.size() && k<q.size();k++) moved+=std::hypot(p[k].x-q[k].x,p[k].y-q[k].y)>.01 || std::abs(p[k].z-q[k].z)>.01;
        std::printf("  %zu things built, %d of them moved; %d lines drawn before, %d after; %d of the lines of the save changed\n",p.size(),moved,1+Count(Value(was,"lijn"),'|'),1+Count(Value(now,"lijn"),'|'),differ);
        auto g=std::make_unique<Game>(); g->toybox.Read(*g,Value(now,"bouw")); const size_t whole=g->toybox.pieces.size(); std::printf("  %zu of them stand in the game\n",whole); Say(whole>=p.size(),"everything he built stands there");
    }
    std::printf("%s\n",bad?"NOT GOOD":"what he made moves along"); return bad?1:0;
}
