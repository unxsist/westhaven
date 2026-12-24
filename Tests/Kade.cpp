// The barges along the quays: every one is walked on from the street, everything on it can be reached and left again, the steps go down to the water,
// the sightseeing boats and the bridges have room. g++ as in Tools/gevel/toets.mk.
#include "IslandCityFloor.h"
#include "IslandCityPlan.h"
#include "IslandHamletSpel.h"
#include "IslandKade.h"
#include "WijkMuren.h"
#include "IslandSim.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <map>
#include <string>
#include <unordered_map>
#include <vector>
#define TCHAR char
#define TEXT(x) x
#include "IslandGevelVorm.inl"
using namespace island;
struct Node { float x,y,z; std::vector<int> from; bool out=false; };
int main(int argc,char** argv)
{
    std::setvbuf(stdout,nullptr,_IONBF,0); constexpr double S=.30; int bad=0; size_t all=0; std::map<std::string,int> kinds; int toys=0;
    const auto berths=kade::Berths();
    // Kade lijst: pictures of one of each kind (from the quay by day and by night, along the deck). Kade film: he walks on board and along it.
    if(argc>1 && (!std::strcmp(argv[1],"lijst") || !std::strcmp(argv[1],"film"))) { const bool film=argv[1][0]=='f'; std::map<std::string,int> had;
        for(const kade::Berth& b:berths) { if(had[b.model]++) continue; const double ox=std::cos(b.yaw),oy=std::sin(b.yaw); const char* n=b.model+6; const char* t=b.town==wijk::NewTown?"n":"o";
            const auto shot=[&](const char* what,double hour,double u,double v,double h,double tu,double tv,double th) { std::printf("k-%s%s-%s,%.0f,0,%.1f,%.1f,%.1f,%.1f,%.1f,%.1f,,3\n",n,t,what,hour,b.x+oy*u+ox*v,b.y-ox*u+oy*v,h,b.x+oy*tu+ox*tv,b.y-ox*tu+oy*tv,th); };
            const auto wrap=[](double a) { return std::remainder(a,6.283185307179586); };
            if(!film) { shot("kade",12.,-6.5,5.5,2.2,.5,-3.,1.4); shot("nacht",22.,6.,5.,2.2,-.5,-3.,1.4); shot("langs",15.,b.length*.5+3.,1.6,2.,0.,-3.,1.3); }
            else std::printf("k-%s%s,%.0f,0,,,,,,,,,atx=%.2f,aty=%.2f,yaw=%.3f,alone=1,act=0 go .5;3.0 heading %.2f;5.2 heading %.2f,from=0.4,n=18,every=18\n",n,t,13.,b.x+ox*3.4,b.y+oy*3.4,wrap(b.yaw+3.14159265),wrap(b.yaw+1.5708),wrap(b.yaw-1.5708)); }
        return 0; }
    for(const kade::Berth& b:berths) {
        kinds[b.model]++; if(argc>1 && std::strcmp(argv[1],b.model+6)) continue;
        if(argc<2 && kinds[b.model]>2) continue;                                                   // the same boat on the same quay: two of each will do
        const gevel::FShape* s=nullptr; for(const auto& e:gevel::Shapes) if(!std::strcmp(e.Id,b.model+6)) s=&e;
        if(!s) { std::printf("FAIL no such model: %s\n",b.model); bad++; continue; }
        Game g; const double ox=std::cos(b.yaw),oy=std::sin(b.yaw); const auto at=[&](double u,double v,double& x,double& y) { x=b.x+oy*u+ox*v; y=b.y-ox*u+oy*v; };
        const auto bar=[&](double x0,double x1,double y0,double y1,double top,double low,bool deck) { double x,y; at((x0+x1)*.5,(y0+y1)*.5,x,y); Block q{x,y,(y1-y0)*.5,(x1-x0)*.5,top,low}; q.turn=b.yaw; q.deck=deck; g.walls.push_back(q); };
        for(int k=0;k<s->NumBoxes;k++) { const auto& B=s->Boxes[k]; bar(B.X0,B.X1,B.Y0,B.Y1,b.z+B.Top,B.Low>0.f || (B.bDeck && B.Low<0.f)?b.z+B.Low:-1.e9,B.bDeck); }
        for(double e:{-1.,1.}) { const double a=b.town==wijk::NewTown?2.6:2.9; bar(e>0.?a:-24.,e>0.?24.:-a,.22,.34,b.z+1.05,-1.e9,false); }      // the railing of the quay
        wijkmuren::Lay(g,b.x-26.,b.y-26.,b.x+26.,b.y+26.,{{std::string("SM_Gevel")+(b.model+6),b.x,b.y,b.yaw*57.29577951308232}});
        std::vector<hamlet::Play> mine; kade::Toys(mine,0); std::erase_if(mine,[&](const hamlet::Play& p) { return std::hypot(p.x-b.x,p.y-b.y)>b.length*.5+4. || !kade::Moored(p.x,p.y); });
        { std::vector<Block> put; hamlet::Solid(put); for(const Block& q:put) if(std::hypot(q.x-b.x,q.y-b.y)<b.length*.5+6.) g.walls.push_back(q); }
        std::string text; char line[300]; int wrong=0; const auto say=[&](bool fail,const char* f,auto... a) { std::snprintf(line,sizeof line,f,a...); text+=std::string(fail?"  FAIL ":"  note ")+line+"\n"; wrong+=fail; };
        std::vector<Node> nodes; std::unordered_map<int64_t,int> seen; std::deque<int> todo;
        const auto key=[&](double x,double y,double z) { return (int64_t(std::lround((x-b.x)/S)+2000)<<32) ^ (int64_t(std::lround((y-b.y)/S)+2000)<<16) ^ int64_t(std::lround((z-b.z)/.3)+2000); };
        const auto add=[&](double x,double y,double z,int from) { if(std::hypot(x-b.x,y-b.y)>17.) return; const auto [it,fresh]=seen.try_emplace(key(x,y,z),int(nodes.size())); if(fresh) { nodes.push_back({float(x),float(y),float(z),{}}); todo.push_back(it->second); } if(from>=0) nodes[size_t(it->second)].from.push_back(from); };
        double hx,hy; at(0.,2.2,hx,hy); add(hx,hy,g.Floor(hx,hy,b.z+.5),-1); if(std::abs(nodes[0].z-b.z)>.35) say(true,"the street before the gangway lies at %.2f, the gangway at %.2f",double(nodes[0].z),b.z);
        while(!todo.empty() && nodes.size()<200000) {
            const int i=todo.front(); todo.pop_front(); const double px=nodes[size_t(i)].x,py=nodes[size_t(i)].y,pz=nodes[size_t(i)].z;
            for(int k=0;k<8;k++) { const double a=k*.785398,len=k%2?S*1.41421356:S; Pose q; q.x=px; q.y=py; q.z=pz; bool shut=false;
                for(double d=.075;d<=len+1e-6 && !shut;d+=.075) { Pose m=q; m.x=px+d*std::cos(a); m.y=py+d*std::sin(a); const double f=g.Floor(m.x,m.y,q.z);
                    if(f>q.z+.55 || f<-.9) { shut=true; break; }                                   // into the water: he swims to the steps
                    if(q.z-f>.38) { if(g.Hits(q,m.x,m.y,q.z,.28)) { shut=true; break; } add(m.x,m.y,f,i); shut=true; break; }
                    m.z=f; if(g.Hits(q,m.x,m.y,m.z,.28)) { shut=true; break; } q=m; }
                if(!shut) add(q.x,q.y,q.z,i); }
        }
        const auto reached=[&](double x,double y,double z,double r,double dz) { for(const Node& n:nodes) if(std::hypot(n.x-x,n.y-y)<r && std::abs(n.z-z)<dz) return true; return false; };
        double x,y; int deck=0; for(const Node& n:nodes) deck+=kade::Moored(n.x,n.y,-.2); if(deck<80) say(true,"only %d places on board",deck);
        for(const hamlet::Play& t:mine) { toys++; bool any=false; for(int e=0;e<16 && !any;e++) { const double r=1.2*std::max(1.,t.size); any=reached(t.x+r*std::cos(e*.3927),t.y+r*std::sin(e*.3927),t.z,.45,.8); } if(!any) { const double dx=t.x-b.x,dy=t.y-b.y; say(true,"toy %d at (%.1f %.1f) cannot be reached",int(t.kind),dx*oy-dy*ox,dx*ox+dy*oy); } }
        if(s->Roof[3]>0.f) { at(s->Roof[0],s->Roof[1],x,y); if(!reached(x,y,b.z+s->Roof[2],1.2,.6)) say(true,"the roof is not reached (%.1f %.1f %.1f)",double(s->Roof[0]),double(s->Roof[1]),double(s->Roof[2])); }
        // The step at the height of the water: he swims there and climbs out, up to the street.
        bool wet=false; for(const Node& n:nodes) wet|=n.z>-.75 && n.z<.45 && kade::Moored(n.x,n.y,.4); if(!wet) say(true,"no step at the height of the water (%d places)",int(nodes.size()));
        std::vector<char> home(nodes.size(),0); std::deque<int> back; const auto mark=[&](int i) { if(!home[size_t(i)]) { home[size_t(i)]=1; back.push_back(i); } }; mark(0);
        const auto spread=[&] { while(!back.empty()) { const int i=back.front(); back.pop_front(); for(int f:nodes[size_t(i)].from) mark(f); } }; spread(); int jumps=0;
        for(bool more=true;more;) { more=false; for(size_t i=0;i<nodes.size();i++) if(!home[i]) { const Node& n=nodes[i]; Pose q; q.x=n.x; q.y=n.y; q.z=n.z+1.2; bool away=false;
            for(int k=0;k<16 && !away;k++) for(double d:{.35,.7,1.05,1.4}) { const double jx=n.x+d*std::cos(k*.3927),jy=n.y+d*std::sin(k*.3927),f=g.Floor(jx,jy,n.z+.65); if(g.Hits(q,jx,jy,q.z,.28)) break; if(f>n.z+1.2 || f<n.z-2.) continue; if(const auto it=seen.find(key(jx,jy,f));it!=seen.end() && home[size_t(it->second)]) { away=true; break; } }
            if(away) { mark(int(i)); jumps++; more=true; } } spread(); }
        size_t stuck=0; const Node* there=nullptr; for(size_t i=0;i<nodes.size();i++) if(!home[i]) { stuck++; there=&nodes[i]; }
        if(there) { const double dx=there->x-b.x,dy=there->y-b.y; say(stuck>2,"%zu places he does not get away from, also not with a jump, one at (%.1f %.1f %.1f)",stuck,dx*oy-dy*ox,dx*ox+dy*oy,there->z-b.z); }
        if(argc>1 && kinds[b.model]==1) for(double v=1.;v>=-6.4;v-=.3) {
            for(double u=-9.6;u<=11.4;u+=.3) { double q=-99.; at(u,v,x,y); for(const Node& n:nodes) if(std::abs(n.x-x)<.16 && std::abs(n.y-y)<.16) q=std::max(q,double(n.z)-b.z); if(q>-90.) std::printf("%3d",int(std::lround(q*10.))); else std::printf("  ."); } std::printf("\n"); }
        all+=nodes.size(); bad+=wrong; std::printf("%-10s (%.0f %.0f) %6zu places, %d on board, %d with a jump%s\n%s",b.model+6,b.x,b.y,nodes.size(),deck,jumps,wrong?"":", ok",text.c_str());
    }
    // Room for the sightseeing boats, the bridges and each other.
    const wijk::Canal& c=wijk::Of(wijk::NewTown).canals.front(); const double off=c.half-8.2,whole=wijk::Circuit(c,off); int hit=0;
    for(double q=0.;q<whole;q+=1.) { const Waypoint p=wijk::Round(c,off,q); if(kade::Moored(p.x,p.y,1.9)) { if(!hit++) std::printf("FAIL the sightseeing boats meet a barge at (%.0f %.0f)\n",p.x,p.y); } } bad+=hit>0;
    for(int town:{int(wijk::NewTown),int(wijk::OldTown)}) for(const wijk::Bridge& b:wijk::Of(town).bridges) for(double u=-b.reach;u<=b.reach;u+=1.) for(double v=-b.half;v<=b.half;v+=1.) if(kade::Moored(b.x+std::cos(b.yaw)*u-std::sin(b.yaw)*v,b.y+std::sin(b.yaw)*u+std::cos(b.yaw)*v,1.)) { std::printf("FAIL a barge under the bridge at (%.0f %.0f)\n",b.x,b.y); bad++; u=1e9; break; }
    for(const kade::Berth& a:berths) for(const kade::Berth& b:berths) if(&a<&b && std::hypot(a.x-b.x,a.y-b.y)<30.) for(double u=-a.length*.5;u<=a.length*.5+2.9;u+=.5) for(double v:{-.6,-3.,-5.7}) { const double x=a.x+std::sin(a.yaw)*u+std::cos(a.yaw)*v,y=a.y-std::cos(a.yaw)*u+std::sin(a.yaw)*v; if(kade::Moored(x,y,.3) && std::hypot(x-b.x,y-b.y)<b.length*.5+3.2) { const double dx=x-b.x,dy=y-b.y,q=dx*std::sin(b.yaw)-dy*std::cos(b.yaw),w=dx*std::cos(b.yaw)+dy*std::sin(b.yaw); if(q>-b.length*.5-.3 && q<b.length*.5+3.2 && w<.3 && w>-6.1) { std::printf("FAIL two barges in one place (%.0f %.0f)\n",a.x,a.y); bad++; u=1e9; break; } } }
    for(auto& [n,k]:kinds) std::printf("%s x%d  ",n.c_str()+6,k);
    std::printf("\n%zu barges, %d toys looked at, %zu places\n%s\n",berths.size(),toys,all,bad?"NOT YET":"KADE OK");
    return bad?1:0;
}
