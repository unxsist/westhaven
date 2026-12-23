// What dresses the bare side walls of both cities (IslandFlank): nothing in a neighbour, no window through another, no painting twice within sight, and hardly
// any bare wall left that somebody can see. Before that: which house stands where after the choice of IslandGevelSwap.inl; no double beside its double, nothing
// on the asphalt, nothing in its neighbour. Exit code 1 when not. With a file name: every piece in it, one a line.
#include "IslandFlank.h"
#include "IslandCityPlan.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <map>
#include <string>
#define TCHAR char
#define TEXT(x) x
#include "IslandGevelVorm.inl"
#include "IslandGevelBlind.inl"
#include "IslandGevelSwap.inl"
using namespace island;
namespace
{
constexpr double Pi=3.14159265358979323846,WalkTop=.15;
struct Slab { double x,y,c,s,u,v,low,top; };                     // a box: its middle, its direction, half its length and width
struct Town
{
    std::vector<Slab> all; std::map<std::pair<int,int>,std::vector<int>> grid;
    void Add(const Slab& b) { const double r=std::hypot(b.u,b.v); for(int x=int(std::floor((b.x-r)/8.));x<=int(std::floor((b.x+r)/8.));x++) for(int y=int(std::floor((b.y-r)/8.));y<=int(std::floor((b.y+r)/8.));y++) grid[{x,y}].push_back(int(all.size())); all.push_back(b); }
    bool Solid(double x,double y,double z) const {
        const auto it=grid.find({int(std::floor(x/8.)),int(std::floor(y/8.))}); if(it==grid.end()) return false;
        for(int k:it->second) { const Slab& b=all[size_t(k)]; const double dx=x-b.x,dy=y-b.y; if(z>b.low && z<b.top && std::abs(dx*b.c+dy*b.s)<b.u && std::abs(dy*b.c-dx*b.s)<b.v) return true; }
        return false; }
};
}
int main(int argc,char** argv)
{
    int bad=0; const auto need=[&](bool ok,const char* what) { if(!ok) { if(bad<12) std::printf("  FAIL %s\n",what); bad++; } };
    FILE* out=argc>1 && std::strcmp(argv[1],"foto")?std::fopen(argv[1],"w"):nullptr;
    for(int which=0;which<2;which++) {
        Town town; std::vector<flank::Wall> walls; const bool old=which==wijk::OldTown; const auto& lots=wijk::Lots(which);
        const auto housed=[&](double x,double y) { for(const auto& l:lots) { if(l.kind==wijk::Build::Gate || std::hypot(l.x-x,l.y-y)>60.) continue; const double c=std::cos(l.yaw),s=std::sin(l.yaw),dx=x-(l.x-c*l.depth*.5),dy=y-(l.y-s*l.depth*.5); if(std::abs(dx*c+dy*s)<l.depth*.5 && std::abs(dy*c-dx*s)<l.front*.5) return true; } return false; };
        // What stands on every lot, in the order of the game.
        std::vector<gevel::FTaken> taken; std::vector<const gevel::FShape*> stands; std::map<std::string,int> kinds;
        for(const auto& l:lots) {
            const gevel::FShape* shape=nullptr;
            if(l.kind!=wijk::Build::Gate && l.kind!=wijk::Build::Mark) { const double mx=l.x-std::cos(l.yaw)*l.depth*.5,my=l.y-std::sin(l.yaw)*l.depth*.5; 
                double yard=0.; for(bool room=true;room && yard<3.7;) {
                    for(double e:{-.45,0.,.45}) {
                        const double c=std::cos(l.yaw),s=std::sin(l.yaw),x=l.x-c*(l.depth+yard+.5)-s*e*l.front,y=l.y-s*(l.depth+yard+.5)+c*e*l.front;
                        room=room && !housed(x,y);
                        for(const auto& w:wijk::Of(which).streets) if(x>w.x0-9. && x<w.x1+9. && y>w.y0-9. && y<w.y1+9.) for(const auto& p:w.line) room=room && std::hypot(p.x-x,p.y-y)>w.half+w.walk;
                    }
                    if(room) yard+=.5; }
                shape=gevel::Pick(l.name,l.front,l.depth,mx,my,taken,yard); if(shape) taken.push_back({shape,mx,my}); }
            if(!shape && !std::strncmp(l.name,"gevel/",6)) for(const auto& s:gevel::Shapes) if(!std::strcmp(s.Id,l.name+6)) shape=&s;
            stands.push_back(shape); if(shape) kinds[shape->Id]++;
        }
        if(argc>1 && !std::strcmp(argv[1],"foto")) { std::map<std::string,int> had;       // from the street in front: of every kind of ours one
            for(size_t i=0;i<lots.size();i++) if(stands[i] && had[stands[i]->Id]++==2) { const auto& l=lots[i]; const double c=std::cos(l.yaw),s=std::sin(l.yaw),far=8.+l.front*.75; std::printf("h-%s,13,0,%.1f,%.1f,2.4,%.1f,%.1f,%.1f,,3\n",stands[i]->Id,l.x+c*far-s*5.,l.y+s*far+c*5.,l.x,l.y,l.front>14.?7.:4.5); }
            continue; }
        int asphalt=0,through=0,doubles=0,houses=0; double worst=0.;
        for(size_t i=0;i<lots.size();i++) {
            const auto& l=lots[i]; const auto* s=stands[i]; if(!s) continue;
            const double ox=std::cos(l.yaw),oy=std::sin(l.yaw),sx=oy,sy=-ox; houses++;
            double least=1e9; for(size_t j=0;j<lots.size();j++) if(j!=i && stands[j]==s) least=std::min(least,std::hypot(lots[j].x-l.x,lots[j].y-l.y)); if(least<s->Front+2.5) doubles++;
            for(double u:{-.5,-.25,0.,.25,.5}) for(double v:{1.2,-.5*double(s->Deep),-double(s->Deep)}) {
                const double x=l.x+sx*u*s->Front+ox*v,y=l.y+sy*u*s->Front+oy*v;
                for(const auto& w:wijk::Of(which).streets) {
                    if(x<w.x0-9. || x>w.x1+9. || y<w.y0-9. || y>w.y1+9.) continue;
                    for(size_t k=1;k<w.line.size();k++) {
                        const auto &a=w.line[k-1],&b=w.line[k]; const double dx=b.x-a.x,dy=b.y-a.y,t=std::clamp(((x-a.x)*dx+(y-a.y)*dy)/std::max(1e-6,dx*dx+dy*dy),0.,1.),d=std::hypot(x-a.x-dx*t,y-a.y-dy*t);
                        if(d<w.half-(w.way==wijk::Way::Walk?.6:.05) && std::abs(a.z-l.z)<4.) { asphalt++; if(asphalt<9) std::printf("  on the asphalt: %s for %s at %.0f %.0f, %.1f m of %.1f\n",s->Id,l.name,l.x,l.y,d,w.half); goto next; }
                    }
                }
            }
            next:;
            for(size_t j=0;j<i;j++) {
                const auto& m=lots[j]; const auto* q=stands[j]; const double f=q?q->Front:m.front,d=q?q->Deep:m.depth; if(m.kind==wijk::Build::Gate || std::hypot(m.x-l.x,m.y-l.y)>60.) continue;
                double lap=1e9; const double ax=l.x-ox*s->Deep*.5,ay=l.y-oy*s->Deep*.5,mc=std::cos(m.yaw),ms=std::sin(m.yaw),bx=m.x-mc*d*.5,by=m.y-ms*d*.5;
                for(const auto& [nx,ny]:{std::pair{ox,oy},{sx,sy},{mc,ms},{ms,-mc}}) lap=std::min(lap,.5*(s->Deep*std::abs(nx*ox+ny*oy)+s->Front*std::abs(nx*sx+ny*sy)+d*std::abs(nx*mc+ny*ms)+f*std::abs(nx*ms-ny*mc))-std::abs((ax-bx)*nx+(ay-by)*ny));
                if(lap>.9) { through++; worst=std::max(worst,lap); if(through<9) std::printf("  %s for %s at %.0f %.0f lies %.1f m in %s\n",s->Id,l.name,l.x,l.y,lap,q?q->Id:m.name); }
            }
        }
        std::printf("%s: %d buildings of ours, %zu kinds, %d beside their double, %d on the asphalt, %d in a neighbour (worst %.1f m)\n  ",old?"old city":"new city",houses,kinds.size(),doubles,asphalt,through,worst); for(const auto& [n,c]:kinds) std::printf(" %s %d",n.c_str(),c);
        int boxes=0; for(size_t i=0;i<lots.size();i++) if(!stands[i] && !std::strncmp(lots[i].name,"building/",9)) { boxes++; if(argc>2 || boxes<6) std::printf("\n  still an old box: %s at %.0f %.0f (%.1f x %.1f)",lots[i].name,lots[i].x,lots[i].y,lots[i].front,lots[i].depth); }
        std::printf("\n  old boxes left: %d\n",boxes); need(boxes<9,"old boxes of the library stand in the city"); need(!asphalt,"a building stands on the asphalt"); need(worst<1.7,"buildings stand in one another");
        size_t nth=0;
        for(const auto& l:lots) {
            const gevel::FShape* shape=stands[nth++];
            const double ox=std::cos(l.yaw),oy=std::sin(l.yaw),sx=oy,sy=-ox,z=l.z+WalkTop;
            if(l.kind==wijk::Build::Row && !shape) {                                 // a house of the kit: wijk dresses its side walls himself (IslandCityWalls.cpp)
                const double tall=4.7+3.3*l.storeys; town.Add({l.x-ox*l.depth*.5,l.y-oy*l.depth*.5,ox,oy,l.depth*.5,l.front*.5,-99.,z+tall+1.5});
                continue;
            }
            if(!shape) { if(l.kind!=wijk::Build::Gate) town.Add({l.x-ox*l.depth*.5,l.y-oy*l.depth*.5,ox,oy,l.depth*.5,l.front*.5,-99.,z+(l.kind==wijk::Build::Tower?40.:9.)}); continue; }
            for(int k=0;k<shape->NumBoxes;k++) { const auto& b=shape->Boxes[k]; const double x=(b.X0+b.X1)*.5,y=(b.Y0+b.Y1)*.5; town.Add({l.x+sx*x+ox*y,l.y+sy*x+oy*y,ox,oy,(b.Y1-b.Y0)*.5,(b.X1-b.X0)*.5,b.Low>0.f || (b.bDeck && b.Low<0.f)?z+b.Low:-99.,z+b.Top}); }
            for(const auto& of:gevel::Blinds) if(!std::strcmp(of.Id,shape->Id)) for(int k=0;k<of.Many;k++) {
                const auto& b=of.At[k]; const double m=(b.U0+b.U1)*.5,x=b.Side==0?m:b.Side==1?b.Out:b.Side==2?-m:-b.Out,y=b.Side==0?b.Out:b.Side==1?-m:b.Side==2?-b.Out:m;
                walls.push_back({l.x+sx*x+ox*y,l.y+sy*x+oy*y,l.yaw+(b.Side==1?-Pi/2:b.Side==2?Pi:b.Side==3?Pi/2:0.),(b.U1-b.U0)*.5,z+b.Z0,z+b.Z1,z,old});
            }
        }
        flank::Sum sum; const auto all=flank::Dress(walls,[&](double x,double y,double z) { return town.Solid(x,y,z); },[&](double x,double y) { return wijk::Level(x,y)+WalkTop; },&sum);
        int count[flank::Many]{}; for(const auto& p:all) count[p.what]++;
        std::printf("%s: %zu walls told, %d seen, %.0f m2 bare, %.0f m2 dressed (%.0f%%): %zu pieces, %d paintings, %d windows\n  ",old?"old city":"new city",walls.size(),sum.walls,sum.bare,sum.dressed,100.*sum.dressed/std::max(1.,sum.bare),all.size(),sum.paintings,sum.windows);
        for(int k=0;k<flank::Many;k++) std::printf(" %s %d",flank::Names[k],count[k]);
        std::puts("");
        const auto width=[](int w) { switch(w) { case flank::Balkon1: case flank::Balkon2: return 2.3; case flank::Raam2: case flank::Raam3: return 2.3; case flank::Raam6: return 2.2; case flank::Raam8: return 1.8; case flank::Pijp: case flank::PijpTon: return .3; case flank::Lampje: return .2; default: return 1.4; } };
        for(size_t i=0;i<all.size();i++) {
            const auto& p=all[i]; const double ox=std::cos(p.yaw),oy=std::sin(p.yaw);
            for(double up:{.3,1.2}) need(!town.Solid(p.x+ox*.45,p.y+oy*.45,p.z+up),"a piece sticks into a building");
            if(p.what==flank::Balkon1 || p.what==flank::Balkon2) need(p.z>wijk::Level(p.x+ox,p.y+oy)+2.6,"a balcony hangs where he bumps his head");
            for(size_t j=i;j-->0 && j+60>i;) {
                const auto& q=all[j]; if(std::abs(q.x-p.x)+std::abs(q.y-p.y)>12. || std::cos(q.yaw-p.yaw)<.99) continue;
                const double u=(q.x-p.x)*oy-(q.y-p.y)*ox,far=std::abs((q.x-p.x)*ox+(q.y-p.y)*oy);
                if(p.what<=flank::Balkon2 && q.what<=flank::Balkon2 && far<.3 && std::abs(q.z-p.z)<1.5) need(std::abs(u)>(width(p.what)+width(q.what))*.5-.05,"two windows through each other");
            }
            if(p.what>=flank::Walvis) for(size_t j=0;j<i;j++) if(all[j].what==p.what) need(std::hypot(all[j].x-p.x,all[j].y-p.y)>80.,"the same painting twice within sight");
            if(out) std::fprintf(out,"%d %s %.2f %.2f %.2f %.3f %.2f\n",which,flank::Names[p.what],p.x,p.y,p.z,p.yaw,p.scale);
        }
        need(sum.dressed>.55*sum.bare,"most of the bare wall is still bare"); need(all.size()>60,"hardly anything is dressed");
    }
    if(out) std::fclose(out);
    std::printf(bad?"NOT YET: %d\n":"FLANK OK\n",bad); return bad?1:0;
}
