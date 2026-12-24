// The play gardens of both cities: they lie clear of streets, houses, water and railway, no two alike in sight of each other, and in every kind he can get to
// everything there is to play with, to the top and the slide, and out again. g++ as in Tools/gevel/toets.mk. `Hof <Name>` walks one of them only.
#include "IslandCityFloor.h"
#include "IslandCityPlan.h"
#include "IslandHamletSpel.h"
#include "IslandHof.h"
#include "IslandSim.h"
#include <array>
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
    std::setvbuf(stdout,nullptr,_IOLBF,0); constexpr double S=.30,Tau=6.283185307179586; int bad=0,toys=0,guests=0; size_t all=0; std::map<std::string,int> kinds; int town[2]={}; double steep=0.,nearest=1.e9;
    const auto gardens=hof::Gardens();
    std::vector<Block> put; hamlet::Solid(put); const auto plays=hamlet::Plays();
    for(size_t i=0;i<gardens.size();i++) {
        const hof::Garden& g=gardens[i]; kinds[g.model]++; town[g.town==wijk::OldTown]++; const wijk::Plan& plan=wijk::Of(g.town);
        if(argc>1 && !std::strcmp(argv[1],"lijst")) std::printf("%-16s town %d heart (%.1f, %.1f, %.2f) yaw %.3f r %.1f\n",g.model+6,g.town,g.mx,g.my,g.z,g.yaw,g.r);
        const auto fail=[&](const char* what,double by) { std::printf("FAIL %s at (%.1f, %.1f): %s %.2f\n",g.model+6,g.mx,g.my,what,by); bad++; };
        double low=1.e9; for(int k=0;k<48;k++) for(double f:{.5,1.}) { const double x=g.mx+std::cos(k*Tau/48)*g.r*f,y=g.my+std::sin(k*Tau/48)*g.r*f,z=Ground+wijk::Level(x,y);
            low=std::min(low,z); if(z>g.z+.02) fail("the ground sticks out of its lawn",z-g.z); if(wijk::Clear(plan,x,y,60.)<.5) fail("over a street",wijk::Clear(plan,x,y,60.));
            if(wijk::Canalside(plan,x,y,40.)<1.) fail("over the water",wijk::Canalside(plan,x,y,40.)); if(z<1.) fail("on the beach",z); }
        double house=1.e9; for(const wijk::Lot& l:wijk::Lots(g.town)) { const double c=std::cos(l.yaw),s=std::sin(l.yaw),dx=g.mx-l.x,dy=g.my-l.y,v=-(dx*c+dy*s),u=-dx*s+dy*c;          // from its heart to the walls of a house
            house=std::min(house,std::hypot(std::max(0.,std::abs(u)-l.front*.5),std::max({0.,-v,v-l.depth}))); }
        if(house<g.r+.6) fail("against a house",house-g.r); if(house-g.r<nearest) nearest=house-g.r;
        steep=std::max(steep,g.z-low); if(g.z-low>1.85) fail("its steps do not reach the ground",g.z-low);
        for(size_t j=0;j<i;j++) { const double d=std::hypot(gardens[j].mx-g.mx,gardens[j].my-g.my); if(d<g.r+gardens[j].r+20.) fail("two of them together",d); if(!std::strcmp(gardens[j].model,g.model) && d<170.) fail("its double is close by",d); }
    }
    for(const hof::Garden& b:gardens) {
        static std::map<std::string,int> done; if(argc>1 && std::strcmp(argv[1],b.model+6)) continue; if(done[b.model]++) continue;       // the rest are the same
        const gevel::FShape* s=nullptr; for(const auto& e:gevel::Shapes) if(!std::strcmp(e.Id,b.model+6)) s=&e;
        if(!s) { std::printf("FAIL no such model: %s\n",b.model); bad++; continue; }
        // Its boxes and toys on the ground of the game, without the city round it.
        Game g; const double ox=std::cos(b.yaw),oy=std::sin(b.yaw); const auto at=[&](double u,double v,double& x,double& y) { x=b.x+oy*u+ox*v; y=b.y-ox*u+oy*v; };
        for(int k=0;k<s->NumBoxes;k++) { const auto& B=s->Boxes[k]; double x,y; at((B.X0+B.X1)*.5,(B.Y0+B.Y1)*.5,x,y); Block q{x,y,(B.Y1-B.Y0)*.5,(B.X1-B.X0)*.5,b.z+B.Top,B.Low>0.f || (B.bDeck && B.Low<0.f)?b.z+B.Low:-1.e9}; q.turn=b.yaw; q.deck=B.bDeck; g.walls.push_back(q); }
        const auto here=[&](double x,double y) { return std::hypot(x-b.mx,y-b.my)<b.r*1.05; };
        for(const Block& q:put) if(here(q.x,q.y)) g.walls.push_back(q);
        for(int d=0;d<s->NumDoors;d++) { const auto& D=s->Doors[d]; const double a=b.yaw+double(D.Yaw); double x,y; at(D.X,D.Y,x,y);                          // the steps, as FIslandBuilder::Gevel lays them
            for(int n=0;n<11;n++) { const double top=b.z-.165*(n+1),far=.15+.30*n,cx=x+std::cos(a)*far,cy=y+std::sin(a)*far; if(top<Ground+wijk::Level(cx,cy)+.05) break; Block q{cx,cy,n?.155:.305,double(D.Wide)*.5+.2,top,top-.5}; q.turn=a; q.deck=true; g.walls.push_back(q); } }
        std::string text; char line[300]; int wrong=0; const auto say=[&](bool fail,const char* f,auto... a) { std::snprintf(line,sizeof line,f,a...); text+=std::string(fail?"  FAIL ":"  note ")+line+"\n"; if(fail) wrong++; };
        std::vector<Node> nodes; std::unordered_map<int64_t,int> seen; std::deque<int> todo;
        const auto key=[&](double x,double y,double z) { return (int64_t(std::lround((x-b.mx)/S)+2000)<<32) ^ (int64_t(std::lround((y-b.my)/S)+2000)<<16) ^ int64_t(std::lround((z-b.z)/.3)+2000); };
        const auto add=[&](double x,double y,double z,int from) { if(std::hypot(x-b.mx,y-b.my)>b.r+5.) return; const auto [it,fresh]=seen.try_emplace(key(x,y,z),int(nodes.size()));
            if(fresh) { nodes.push_back({float(x),float(y),float(z),{},false}); todo.push_back(it->second); } if(from>=0 && from!=it->second) nodes[size_t(it->second)].from.push_back(from); };
        const double sx=b.mx+ox*(b.r+4.),sy=b.my+oy*(b.r+4.); add(sx,sy,g.Floor(sx,sy,b.z+1.),-1);
        std::vector<gevel::FSpot> slide; for(int k=0;k<s->NumSpots;k++) if(!std::strncmp(s->Spots[k].Id,"Glij",4)) slide.push_back(s->Spots[k]);
        while(!todo.empty() && nodes.size()<300000) {
            const int i=todo.front(); todo.pop_front(); const double px=nodes[size_t(i)].x,py=nodes[size_t(i)].y,pz=nodes[size_t(i)].z;
            if(slide.size()>2) { double x,y; at(slide[0].X,slide[0].Y,x,y); if(std::hypot(px-x,py-y)<1.2 && std::abs(pz-b.z-slide[0].Z)<1.) nodes[size_t(i)].out=true; }
            for(int k=0;k<8;k++) { const double a=k*.785398,len=k%2?S*1.41421356:S; Pose q; q.x=px; q.y=py; q.z=pz; bool shut=false;
                for(double d=.075;d<=len+1e-6 && !shut;d+=.075) { Pose m=q; m.x=px+d*std::cos(a); m.y=py+d*std::sin(a); const double f=g.Floor(m.x,m.y,q.z);
                    if(f>q.z+.55) { shut=true; break; }
                    if(q.z-f>.38) { if(g.Hits(q,m.x,m.y,q.z,.28)) { shut=true; break; } add(m.x,m.y,f,i); shut=true; break; }
                    m.z=f; if(g.Hits(q,m.x,m.y,m.z,.28)) { shut=true; break; } q=m; }
                if(!shut) add(q.x,q.y,q.z,i); }
        }
        const auto reached=[&](double x,double y,double z,double r,double dz) { for(const Node& n:nodes) if(std::hypot(n.x-x,n.y-y)<r && std::abs(n.z-z)<dz) return true; return false; };
        int inside=0; for(const Node& n:nodes) inside+=here(n.x,n.y); if(inside<600) say(true,"only %d places in it",inside);
        if(slide.size()>2) { bool out=false; for(const Node& n:nodes) out|=n.out; if(!out) say(true,"the slide is not reached at (%.1f %.1f %.1f)",double(slide[0].X),double(slide[0].Y),double(slide[0].Z));
            double x,y; at(slide.back().X,slide.back().Y,x,y); if(!reached(x,y,b.z+.3,1.6,.8)) say(true,"nobody can stand at the end of the slide (%.1f %.1f)",double(slide.back().X),double(slide.back().Y)); }
        for(const hamlet::Play& t:plays) if(here(t.x,t.y) && std::abs(t.z-b.z)<9.) { toys++; bool any=false; for(int e=0;e<16 && !any;e++) { const double r=1.25*std::max(1.,t.size); any=reached(t.x+r*std::cos(e*.3927),t.y+r*std::sin(e*.3927),t.z,.5,.7); }
            const double dx=t.x-b.x,dy=t.y-b.y; if(!any) say(true,"toy %d at (%.1f %.1f) is not reached",int(t.kind),dx*oy-dy*ox,dx*ox+dy*oy); }
        for(const hof::Visitor& v:hof::Visitors()) if(here(v.x,v.y)) { Pose q; q.x=v.x; q.y=v.y; q.z=v.z; const double f=g.Floor(v.x,v.y,v.z+.3);          // whoever is always there stands on the ground, not in a wall
            if(std::abs(f-v.z)>.12) say(true,"somebody floats %.2f",v.z-f); if(g.Hits(q,v.x,v.y,v.z,.22)) say(true,"somebody stands in a wall"); else if(!reached(v.x,v.y,v.z,1.,.4)) say(true,"nobody gets to who stands there"); guests++; }
        if(s->Roof[3]>0.f) { double x,y; at(s->Roof[0],s->Roof[1],x,y); if(!reached(x,y,b.z+s->Roof[2],1.2,.6)) say(true,"the highest place is not reached (%.1f %.1f %.1f)",double(s->Roof[0]),double(s->Roof[1]),double(s->Roof[2])); }
        // From everywhere back to the street, by jumping where he has to.
        std::vector<char> home(nodes.size(),0); std::deque<int> back; const auto mark=[&](int i) { if(!home[size_t(i)]) { home[size_t(i)]=1; back.push_back(i); } }; mark(0); for(size_t i=0;i<nodes.size();i++) if(nodes[i].out) mark(int(i));
        const auto spread=[&] { while(!back.empty()) { const int i=back.front(); back.pop_front(); for(int f:nodes[size_t(i)].from) mark(f); } }; spread(); int jumps=0;
        for(bool more=true;more;) { more=false; for(size_t i=0;i<nodes.size();i++) if(!home[i]) { const Node& n=nodes[i]; Pose q; q.x=n.x; q.y=n.y; q.z=n.z+1.2; bool away=false;
            for(int k=0;k<16 && !away;k++) for(double d:{.35,.7,1.05,1.4}) { const double jx=n.x+d*std::cos(k*.3927),jy=n.y+d*std::sin(k*.3927),f=g.Floor(jx,jy,n.z+.65); if(g.Hits(q,jx,jy,q.z,.28)) break;
                const auto it=seen.find(key(jx,jy,f)); if(f<=n.z+1.2 && it!=seen.end() && home[size_t(it->second)]) { away=true; break; } }
            if(away) { mark(int(i)); more=true; jumps++; } } spread(); }
        int stuck=0; const Node* there=nullptr; for(size_t i=0;i<nodes.size();i++) if(!home[i]) { stuck++; there=&nodes[i]; }
        if(there) { const double dx=there->x-b.x,dy=there->y-b.y; say(true,"he does not get away from %d places, one at (%.1f %.1f %.1f)",stuck,dx*oy-dy*ox,dx*ox+dy*oy,there->z-b.z); }
        double top=0.; for(const Node& n:nodes) top=std::max(top,n.z-b.z); all+=nodes.size(); bad+=wrong; std::printf("%-12s %6zu places, highest %.1f, %d jumps\n%s",b.model+6,nodes.size(),top,jumps,text.c_str());
    }
    // Hof film: one film of every kind, from the top of its slide down and a little further, to see and hear it answer.
    if(argc>1 && !std::strcmp(argv[1],"film")) { std::map<std::string,int> had; for(size_t i=0;i<gardens.size();i++) { const hof::Garden& g=gardens[i]; if(had[g.model]++) continue; const hof::Slide& s=hof::Slides()[i]; if(s.tz<-1.e8) continue;
            for(const auto& e:gevel::Shapes) if(!std::strcmp(e.Id,g.model+6)) for(int k=0;k<e.NumSpots;k++) if(!std::strcmp(e.Spots[k].Id,"Glij02")) { const double c=std::cos(g.yaw),n=std::sin(g.yaw),x=g.x+n*e.Spots[k].X+c*e.Spots[k].Y,y=g.y-c*e.Spots[k].X+n*e.Spots[k].Y,to=std::atan2(y-s.ty,x-s.tx);
                    std::printf("hof-%s,13,0,,,,,,,,,atx=%.2f,aty=%.2f,atz=%.2f,yaw=%.3f,alone=1,act=0 heading %.3f;0.8 go .5;1.9 go 0,from=0.3,n=22,every=20\n",g.model+9,s.tx-.5*std::cos(to),s.ty-.5*std::sin(to),s.tz+.05,to,to); } }
        return 0; }
    // Every garden answers whoever comes down its slide: once at the top, once below, more the third time and with two, and now and then by itself; never when nobody is near.
    if(argc<2) {
        std::vector<int> mouths(gardens.size(),0); for(const hof::Mouth& m:hof::Mouths()) { mouths[size_t(m.garden)]++; if(std::abs(m.dx*m.dx+m.dy*m.dy+m.dz*m.dz-1.)>.02) { std::printf("FAIL a mouth that blows nowhere\n"); bad++; } if(std::hypot(m.x-gardens[size_t(m.garden)].mx,m.y-gardens[size_t(m.garden)].my)>gardens[size_t(m.garden)].r) { std::printf("FAIL a mouth outside %s\n",gardens[size_t(m.garden)].model+6); bad++; } }
        int self=0,answers=0; for(size_t i=0;i<gardens.size();i++) {
            const hof::Garden& g=gardens[i]; const hof::Slide& s=hof::Slides()[i]; if(!mouths[i] || s.tz<-1.e8) { std::printf("FAIL %s does not answer\n",g.model+6); bad++; continue; }
            hof::Wonders w; std::vector<hof::Reply> said; const auto stand=[&](double seconds,std::initializer_list<std::array<double,4>> who) { std::vector<hamlet::Hand> hands; for(const auto& p:who) { hamlet::Hand h; h.x=p[0]; h.y=p[1]; h.z=p[2]; h.who=int(p[3]); hands.push_back(h); } for(double t=0.;t<seconds;t+=1./60.) w.Step(1./60.,hands,said); };
            const auto count=[&](hof::Why why) { int n=0; for(const hof::Reply& r:said) n+=r.why==why && r.garden==int(i); return n; };
            stand(1.,{{s.tx,s.ty,s.tz,0}}); if(count(hof::Why::Top)!=1) { std::printf("FAIL %s does not greet him at the top (%d)\n",g.model+6,count(hof::Why::Top)); bad++; }
            stand(4.,{}); stand(.3,{{s.ex,s.ey,s.ez,0}}); stand(3.,{{s.ex,s.ey,s.ez,0}}); if(count(hof::Why::Down)!=1) { std::printf("FAIL %s answers %d times to one slide\n",g.model+6,count(hof::Why::Down)); bad++; }
            if(w.Blows(int(i))<.9 && w.Times(int(i))!=1) { std::printf("FAIL %s does not blow\n",g.model+6); bad++; }
            stand(20.,{}); stand(.5,{{s.tx,s.ty,s.tz,0}}); stand(4.,{}); stand(.3,{{s.ex,s.ey,s.ez,0}}); stand(20.,{}); stand(.5,{{s.tx,s.ty,s.tz,0}}); stand(4.,{}); stand(.3,{{s.ex,s.ey,s.ez,0}}); if(count(hof::Why::Third)!=1) { std::printf("FAIL %s: nothing special the third time\n",g.model+6); bad++; }
            stand(20.,{}); stand(.5,{{s.tx,s.ty,s.tz,0},{s.tx,s.ty,s.tz,1}}); stand(3.,{}); stand(.3,{{s.ex,s.ey,s.ez,1}}); stand(1.5,{}); stand(.3,{{s.ex,s.ey,s.ez,0}}); if(count(hof::Why::Both)!=1) { std::printf("FAIL %s: nothing for the two of them\n",g.model+6); bad++; }
            answers+=int(said.size()); said.clear(); stand(300.,{{g.mx+g.r+20.,g.my,g.z,0}}); const int n=count(hof::Why::Self); self+=n; if(n<5 || n>14) { std::printf("FAIL %s lives %d times in five minutes\n",g.model+6,n); bad++; }
            said.clear(); stand(120.,{{g.mx+400.,g.my,g.z,0}}); for(const hof::Reply& r:said) if(r.garden==int(i)) { std::printf("FAIL %s goes off with nobody near\n",g.model+6); bad++; break; }
        }
        std::printf("%zu mouths, %d answers, by itself %.1f times in five minutes\n",hof::Mouths().size(),answers,double(self)/double(std::max<size_t>(1,gardens.size())));
    }
    for(const auto& [name,n]:kinds) std::printf("%s x%d  ",name.c_str()+6,n);
    std::printf("\n%zu gardens (new city %d, old city %d), %d toys walked to, %d people, steepest %.2f m, nearest house %.2f m, %zu places\n%s\n",gardens.size(),town[0],town[1],toys,guests,steep,nearest,all,bad?"NOT YET":"HOF OK");
    return bad?1:0;
}
