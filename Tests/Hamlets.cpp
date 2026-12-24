// Walks through every hamlet of the islands (IslandHamlets.h) on the real land, with the game's own rules, engine-free: from the middle to each front door, into each hall,
// to the top of each slide, to the harbour. Is the ground nowhere above a floor, does no house stand on a road or in another one? Exit code 1 when not. `Hamlets <name>`: one of them.
#include "IslandCityPlan.h"
#include "IslandSim.h"
#include "IslandShape.h"
#include "IslandRail.h"
#include "IslandHamlets.h"
#include "IslandHamletSpel.h"
#include "IslandHavens.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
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
    std::setvbuf(stdout,nullptr,_IONBF,0); Game g; constexpr double S=.35; int bad=0,doors=0,halls=0,slides=0,toys=0; size_t all=0;
    // Who lives there: enough of them, each hamlet its own. `Hamlets volk`: only that, with a place to photograph them from.
    { const bool only=argc==2 && !std::strcmp(argv[1],"volk"); int most=0; for(const hamlet::Place& P:hamlet::Places()) { int n=0,children=0; double mx=0.,my=0.; for(const hamlet::Guest& G:hamlet::Guests()) if(std::hypot(G.x-P.x,G.y-P.y)<60.) { n++; children+=G.child; mx+=G.x; my+=G.y; if(only) std::printf("    %-6s %s (%.1f %.1f %.2f)\n",G.does,G.child?"child":"     ",G.x-P.x,G.y-P.y,G.z); }
        most=std::max(most,n); if(only) std::printf("%s: %d people, %d children\n",P.name,n,children); if(n<4) { std::printf("  FAIL %s: only %d people\n",P.name,n); bad++; }
        if(only && n) { mx/=n; my/=n; double best=-1.,cx=0.,cy=0.; for(int k=0;k<48;k++) for(double r:{9.,11.,13.}) { const double x=mx+r*std::cos(k*.1309),y=my+r*std::sin(k*.1309); if(Terrain(x,y)<.4 || hamlet::Taken(x,y,1.2)) continue; double seen=0.; for(const hamlet::Guest& G:hamlet::Guests()) { const double d=std::hypot(G.x-x,G.y-y),off=std::abs(std::remainder(std::atan2(G.y-y,G.x-x)-std::atan2(my-y,mx-x),6.283185)); if(d<30. && d>4. && off<.6) seen+=1.; } if(seen>best) { best=seen; cx=x; cy=y; } } std::printf("v-%s,11,0,%.1f,%.1f,2.4,%.1f,%.1f,1.6,,3\n",P.name,cx,cy,mx,my); } }
      std::printf("%zu people in %zu hamlets, at most %d\n",hamlet::Guests().size(),hamlet::Places().size(),most); if(only) return bad?1:0; }
    struct Set { const gevel::FShape* s; const hamlet::House* h; }; std::vector<Set> sets;
    const auto at=[](const hamlet::House& h,double u,double v,double& x,double& y) { const double ox=std::cos(h.yaw),oy=std::sin(h.yaw); x=h.x+oy*u+ox*v; y=h.y-ox*u+oy*v; };
    for(const hamlet::House& h:hamlet::Houses()) {
        const gevel::FShape* s=nullptr; for(const auto& e:gevel::Shapes) if(!std::strcmp(e.Id,h.model+6)) s=&e;
        if(!s) { std::printf("FAIL no such model: %s\n",h.model); return 1; }
        sets.push_back({s,&h});
        const auto bar=[&](double x0,double x1,double y0,double y1,double top,double low,bool deck,double more=0.) { double x,y; at(h,(x0+x1)*.5,(y0+y1)*.5,x,y); Block b{x,y,(y1-y0)*.5,(x1-x0)*.5,top,low}; b.turn=h.yaw+more; b.deck=deck; g.walls.push_back(b); };
        for(int k=0;k<s->NumBoxes;k++) { const auto& B=s->Boxes[k]; bar(B.X0,B.X1,B.Y0,B.Y1,h.z+B.Top,B.Low>0.f || (B.bDeck && B.Low<0.f)?h.z+B.Low:-1.e9,B.bDeck); }
        { double most=0.; int through=0; for(int k=0;k<s->NumBoxes;k++) { const auto& B=s->Boxes[k]; if(!B.bDeck || B.Top>.35f || B.Low>0.f) continue;
            const double may=!std::strcmp(s->Id,"Heuvel1") && B.Low==0.f && B.Top>.15f && B.Top<.25f?.12:.02;     // the lowest grass rim of the hill house lies on the grass outside: there the land may come a little over it
            for(double u=B.X0+.1;u<B.X1;u+=.35) for(double v=B.Y0+.1;v<B.Y1;v+=.35) { double x,y; at(h,u,v,x,y); const double e=Terrain(x,y)-h.z-double(B.Top); if(e>may) { through++; most=std::max(most,e); } } }
          if(through) { std::printf("  FAIL %s at (%.0f %.0f): ground through its floor at %d places, up to %.2f\n",h.model,h.x,h.y,through,most); bad++; } }
        for(int k=0;k<s->NumSpots;k++) if(!std::strcmp(s->Spots[k].Id,"LiftBoven")) {     // the landing of a lift, as in GevelMoves
            const double X=s->Spots[k].X,Y=s->Spots[k].Y,T=s->Spots[k].Z;
            bar(X-1.45,X+1.45,Y-1.6,Y+1.4,h.z+T,h.z+T-.3,true); bar(X-1.5,X+1.5,Y+1.36,Y+1.5,h.z+T+1.15,h.z+T-.2,false);
            for(double E:{-1.,1.}) bar(X+E*1.52-.07,X+E*1.52+.07,Y-1.5,Y+1.5,h.z+T+1.15,h.z+T-.2,false);
        }
        // The same as FIslandBuilder::Gevel and Hamlets: steps down from every door.
        for(int d=0;d<s->NumDoors;d++) { const auto& D=s->Doors[d]; double fx,fy; at(h,D.X,D.Y,fx,fy); const double a=h.yaw+D.Yaw,ox=std::cos(a),oy=std::sin(a),half=std::min(double(D.Wide)*.5+.2,s->Front*.5-.1);
            if(h.z-Terrain(fx+ox*.6,fy+oy*.6)<.10) continue;
            for(int n=0;n<11;n++) { const double top=h.z-.165*(n+1),far=.15+.30*n,low=Terrain(fx+ox*(far+.15),fy+oy*(far+.15)),in=n?0.:.15; if(top<low+.05) break; Block b{fx+ox*(far-in),fy+oy*(far-in),.155+in,half,top,top-std::max(.3,top-low+.35)}; b.turn=a; b.deck=true; g.walls.push_back(b); } }
    }
    // Grass he walks on (the hill houses, the ridge roofs): what carries him is a stair under it, `Rug` lifts his shoes onto the grass itself. Nowhere may the stair stick out, nowhere lie so deep that the lift lets go.
    { double deep=0.,out=0.; int spots=0,loose=0,proud=0;
      for(const Set& e:sets) { const char* n=e.h->model+6; const bool hill=!std::strcmp(n,"Heuvel1"); if(!hill && std::strcmp(n,"Turf1")) continue;
        for(double u=e.h->x0+.05;u<e.h->x1;u+=.15) for(double v=e.h->y0+.05;v<-1.;v+=.15) {
            double x,y; at(*e.h,u,v,x,y); double grass=-9.; for(double z=e.h->z+4.8;z>e.h->z-1.;z-=.35) if(const double r=hamlet::Rug(x,y,z);r>0.) { grass=z+r; break; }
            double under=Terrain(x,y); for(int k=0;k<e.s->NumBoxes;k++) { const auto& B=e.s->Boxes[k]; if(u>=B.X0 && u<=B.X1 && v>=B.Y0 && v<=B.Y1 && (B.bDeck || !hill)) under=std::max(under,e.h->z+double(B.Top)); }
            if(grass<Terrain(x,y)+.05) continue;
            spots++; const double gap=grass-under; deep=std::max(deep,gap); out=std::max(out,-gap); if(gap>1.5) loose++; if(gap<-.40) proud++;
            if(gap>.02 && std::abs(under+hamlet::Rug(x,y,under)-grass)>.02) loose++;
        } }
      std::printf("grass he walks on: %d spots, the stair at most %.2f under it and %.2f above it (stones, chimneys)\n",spots,deep,out); if(spots<8000 || loose>spots/200 || proud>spots/25) { std::printf("  FAIL %d spots where he sinks into the grass, %d where he hangs above it\n",loose,proud); bad++; } }
    hamlet::Solid(g.walls);
    // The cities grow: nothing of a hamlet stands on a street, and no toy at all.
    const auto street=[&](const char* what,double x,double y,double r) { double c=1.e9; for(int t=0;t<2;t++) c=std::min(c,wijk::Clear(wijk::Of(t),x,y,r+30.)); if(c<r) { std::printf("  FAIL %s at (%.1f %.1f) stands on a street (%.1f)\n",what,x,y,c); bad++; } };
    for(const Set& e:sets) for(double u:{double(e.h->x0),double(e.h->x1)}) for(double v:{double(e.h->y0),double(e.h->y1)}) { double x,y; at(*e.h,u,v,x,y); street(e.h->model,x,y,2.); }
    for(const hamlet::Play& t:hamlet::Plays()) street("a toy",t.x,t.y,t.size+.2);
    for(const hamlet::Place& P:hamlet::Places()) {
        if(argc>1 && std::strcmp(argv[1],"-") && std::strcmp(argv[1],P.name)) continue;
        std::string text; char line[300]; int wrong=0; const auto say=[&](bool fail,const char* f,auto... a) { std::snprintf(line,sizeof line,f,a...); text+=std::string(fail?"  FAIL ":"  note ")+line+"\n"; wrong+=fail; };
        std::vector<Node> nodes; std::unordered_map<int64_t,int> seen; std::deque<int> todo;
        const auto key=[&](double x,double y,double z) { return (int64_t(std::lround((x-P.x)/S)+2000)<<32) ^ (int64_t(std::lround((y-P.y)/S)+2000)<<16) ^ int64_t(std::lround((z-P.z)/.3)+2000); };
        double reach=60.; for(int k=P.house;k<P.house+P.houses;k++) reach=std::max(reach,std::hypot(sets[size_t(k)].h->x-P.x,sets[size_t(k)].h->y-P.y)+18.);
        const auto add=[&](double x,double y,double z,int from) { if(std::hypot(x-P.x,y-P.y)>reach) return; const auto [it,fresh]=seen.try_emplace(key(x,y,z),int(nodes.size())); if(fresh) { nodes.push_back({float(x),float(y),float(z),{}}); todo.push_back(it->second); } if(from>=0 && from!=it->second) nodes[size_t(it->second)].from.push_back(from); };
        struct Pair { double x0,y0,z0,x1,y1,z1; }; std::vector<Pair> lifts; std::vector<Waypoint> tops;
        const auto spot=[&](const Set& e,const char* id,double& x,double& y,double& z) { for(int k=0;k<e.s->NumSpots;k++) if(!std::strcmp(e.s->Spots[k].Id,id)) { at(*e.h,e.s->Spots[k].X,e.s->Spots[k].Y,x,y); z=e.h->z+e.s->Spots[k].Z; return true; } return false; };
        for(int k=P.house;k<P.house+P.houses;k++) { Pair q; if(spot(sets[size_t(k)],"Lift",q.x0,q.y0,q.z0) && spot(sets[size_t(k)],"LiftBoven",q.x1,q.y1,q.z1)) lifts.push_back(q); Waypoint t; if(spot(sets[size_t(k)],"Glij00",t.x,t.y,t.z)) tops.push_back(t); }
        std::vector<char> slid(tops.size(),0);
        add(P.x,P.y,g.Floor(P.x,P.y,P.z+.3),-1);
        while(!todo.empty() && nodes.size()<900000) {
            const int i=todo.front(); todo.pop_front(); const double px=nodes[size_t(i)].x,py=nodes[size_t(i)].y,pz=nodes[size_t(i)].z;
            for(const Pair& q:lifts) for(int e=0;e<2;e++) { const double ax=e?q.x1:q.x0,ay=e?q.y1:q.y0,az=e?q.z1:q.z0; if(std::hypot(px-ax,py-ay)<1.2 && std::abs(pz-az)<1.4) add(e?q.x0:q.x1,e?q.y0:q.y1,e?q.z0:q.z1,i); }
            for(size_t t=0;t<tops.size();t++) if(std::hypot(px-tops[t].x,py-tops[t].y)<1.2 && std::abs(pz-tops[t].z)<1.3) { slid[t]=1; nodes[size_t(i)].out=true; }
            for(int k=0;k<8;k++) { const double a=k*.785398,len=k%2?S*1.41421356:S; Pose q; q.x=px; q.y=py; q.z=pz; bool shut=false;
                for(double d=.0875;d<=len+1e-6 && !shut;d+=.0875) { Pose m=q; m.x=px+d*std::cos(a); m.y=py+d*std::sin(a); const double f=g.Floor(m.x,m.y,q.z);
                    if(f>q.z+.55 || f<-.9) { shut=true; break; }
                    if(q.z-f>.38) { if(g.Hits(q,m.x,m.y,q.z,.28)) { shut=true; break; } if(q.z-f>3.) nodes[size_t(i)].out=true; add(m.x,m.y,f,i); shut=true; break; }
                    m.z=f; if(g.Hits(q,m.x,m.y,m.z,.28)) { shut=true; break; } q=m; }
                if(!shut) add(q.x,q.y,q.z,i); }
        }
        // Hamlets <name|-> oog: a place to photograph from, at the height of his camera, with room round it and as many houses as possible in sight.
        if(argc==3) { double most=-1.,cx=0.,cy=0.,ca=0.; for(size_t i=0;i<nodes.size();i+=7) { const Node& n=nodes[i]; if(std::abs(double(n.z)-Terrain(n.x,n.y))>.4 || std::hypot(n.x-P.x,n.y-P.y)>reach-4. || g.Floor(n.x,n.y,n.z+9.)>n.z+.5) continue;      // nor under a floor or a roof
                const auto free=[&](double a,double far) { for(double d=.4;d<far;d+=.5) { const double x=n.x+d*std::cos(a),y=n.y+d*std::sin(a); if(Terrain(x,y)>n.z+2.) return d; Pose m; m.x=x; m.y=y; m.z=n.z+.8; if(g.Hits(m,x,y,m.z,.12)) return d; } return far; };
                double least=9.; for(int k=0;k<12;k++) least=std::min(least,free(k*.5236,4.)); if(least<3.) continue;
                for(int k=0;k<16;k++) { const double a=k*.3927; if(free(a,10.)<9.9) continue; double score=0.; for(int m=P.house;m<P.house+P.houses;m++) { const auto& h=*sets[size_t(m)].h; const double d=std::hypot(h.x-n.x,h.y-n.y),to=std::atan2(h.y-n.y,h.x-n.x),off=std::abs(std::remainder(to-a,6.28319)); if(off>.62 || d<9. || d>48.) continue;
                        if(free(to,d)>d-9.) score+=(1.-off*.8)*std::cos(std::remainder(std::atan2(n.y-h.y,n.x-h.x)-h.yaw,6.28319)*.5)*(d<30.?1.:.6); }
                    if(score>most) { most=score; cx=n.x; cy=n.y; ca=a; } } }
            if(most>0.) std::printf("g-%s-oog,11,0,%.1f,%.1f,2.4,%.1f,%.1f,3.2,,3\n",P.name,cx,cy,cx+20.*std::cos(ca),cy+20.*std::sin(ca));
            continue; }
        // Hamlets <name> <x> <y>: where he can stand near a spot.
        if(argc>3) for(double dy=2.8;dy>=-2.8;dy-=.35) { for(double dx=-2.8;dx<=2.8;dx+=.35) { double z=-99.; for(const Node& n:nodes) if(std::abs(n.x-std::atof(argv[2])-dx)<.176 && std::abs(n.y-std::atof(argv[3])-dy)<.176) z=std::max(z,double(n.z)); if(z>-90.) std::printf("%6.2f",z); else std::printf("     ."); } std::printf("\n"); }
        const auto reached=[&](double x,double y,double z,double r,double dz) { for(int j=-3;j<=3;j++) for(int i=-3;i<=3;i++) for(int k=-3;k<=3;k++) if(const auto it=seen.find(key(x+i*S,y+j*S,z+k*.3));it!=seen.end()) { const Node& n=nodes[size_t(it->second)]; if(std::hypot(n.x-x,n.y-y)<r && std::abs(n.z-z)<dz) return true; } return false; };
        for(int k=P.house;k<P.house+P.houses;k++) { const auto& [s,h]=sets[size_t(k)];
            for(int b=0;b<s->NumBells;b++) { const auto& B=s->Bells[b]; const double a=B.Yaw,ux=std::sin(a),uy=std::cos(a); double x,y; at(*h,B.X-ux*.55,B.Y+uy*.55,x,y); doors++; if(!reached(x,y,h->z+B.Z,.7,.9)) say(true,"%s: front door %d (%.1f %.1f %.1f) cannot be reached",s->Id,b,x,y,h->z+B.Z); }
            for(int b=0;b<s->NumHalls;b++) { const auto& R=s->Halls[b]; const double a=R.Yaw,wx=std::cos(a),wy=std::sin(a); halls++; int can=0,may=0; double over=0.;
                for(double v=-.8;v>-R.Deep+.5;v-=.7) for(double u=-R.Wide*.5+.6;u<R.Wide*.5-.5;u+=.7) { double x,y; at(*h,R.X+u*wx-v*wy,R.Y+u*wy+v*wx,x,y); may++; can+=reached(x,y,h->z+R.Z,.5,.8); over=std::max(over,Terrain(x,y)-h->z-R.Z); }
                if(can*3<may) say(true,"%s: hall %d, %d of %d places",s->Id,b,can,may);
                if(over>.03) say(true,"%s: the ground comes %.2f through the floor of hall %d",s->Id,over,b); }
            // A road, rails, or another house too near.
            for(double u=h->x0;u<=h->x1;u+=2.) for(double v=h->y0;v<=h->y1;v+=2.) { double x,y,a,z,al,q,side; int w; at(*h,u,v,x,y); if(RoadNear(x,y,9.,a,z,w,al)) { say(true,"%s stands %.1f m from the middle of road %s",s->Id,a,CountryRoads()[size_t(w)].id); u=1e9; break; } if(RailNear(x,y,14.,q,side,z)) { say(true,"%s stands on the railway",s->Id); u=1e9; break; } } }
        for(const hamlet::Play& t:hamlet::Plays()) if(std::hypot(t.x-P.x,t.y-P.y)<40. && std::hypot(t.x-P.x,t.y-P.y)<reach-3.) { bool any=false; for(int e=0;e<16 && !any;e++) { const double r=t.kind==hamlet::Toy::Horn?2.9:1.3*std::max(1.,t.size); any=reached(t.x+r*std::cos(e*.3927),t.y+r*std::sin(e*.3927),Terrain(t.x+r*std::cos(e*.3927),t.y+r*std::sin(e*.3927)),.6,.8); } toys++; if(!any) say(true,"a toy of kind %d at (%.1f %.1f) cannot be reached",int(t.kind),t.x,t.y); }
        for(size_t t=0;t<tops.size();t++) { slides++; if(!slid[t]) say(true,"the top of a slide (%.1f %.1f %.1f) cannot be reached",tops[t].x,tops[t].y,tops[t].z); }
        for(int w=P.path;w<P.path+P.paths;w++) { int off=0; const auto& L=hamlet::Paths()[size_t(w)]; for(const Waypoint& q:L) if(std::hypot(q.x-P.x,q.y-P.y)<reach-2. && !reached(q.x,q.y,Terrain(q.x,q.y),.8,.6)) off++; if(off) say(off>2,"path %d: %d of %zu points he does not get to, from (%.1f %.1f)",w-P.path,off,L.size(),L[0].x,L[0].y); }
        // Can he get away again from every place? Whoever comes to the edge of what is looked at is out; otherwise with a jump as well (he jumps 1.4 m high).
        std::vector<char> home(nodes.size(),0); std::deque<int> back; const auto mark=[&](int i) { if(!home[size_t(i)]) { home[size_t(i)]=1; back.push_back(i); } };
        for(size_t i=0;i<nodes.size();i++) if(nodes[i].out || std::hypot(nodes[i].x-P.x,nodes[i].y-P.y)>reach-1.) mark(int(i));
        const auto spread=[&] { while(!back.empty()) { const int i=back.front(); back.pop_front(); for(int f:nodes[size_t(i)].from) mark(f); } };
        spread(); int jumps=0;
        for(bool more=true;more;) { more=false; for(size_t i=0;i<nodes.size();i++) if(!home[i]) { const Node& n=nodes[i]; Pose q; q.x=n.x; q.y=n.y; q.z=n.z+1.2; bool away=false;
            for(int k=0;k<16 && !away;k++) for(double d:{.35,.7,1.05,1.4}) { const double x=n.x+d*std::cos(k*.3927),y=n.y+d*std::sin(k*.3927),f=g.Floor(x,y,n.z+.65); if(g.Hits(q,x,y,q.z,.28)) break; if(f>n.z+1.2 || f<n.z-2.) continue; if(const auto it=seen.find(key(x,y,f));it!=seen.end() && home[size_t(it->second)]) { away=true; break; } }
            if(away) { mark(int(i)); jumps++; more=true; } } spread(); }
        size_t stuck=0; const Node* there=nullptr; for(size_t i=0;i<nodes.size();i++) if(!home[i]) { stuck++; there=&nodes[i]; } if(there) say(stuck>2,"%zu places he does not get away from, also not with a jump, one at (%.1f %.1f %.1f)",stuck,double(there->x),double(there->y),double(there->z));
        all+=nodes.size(); bad+=wrong; if(jumps) { std::snprintf(line,sizeof line,"  (%d places he leaves with a jump)\n",jumps); text+=line; } std::printf("%-14s %7zu places%s\n%s",P.name,nodes.size(),wrong?"":", ok",text.c_str());
    }
    std::printf("%zu stones, %zu lanterns; %d doors, %d halls, %d slides, %d toys, %zu places\n%s\n",hamlet::Treads().size(),hamlet::Lamps().size(),doors,halls,slides,toys,all,bad?"NOT YET":"HAMLETS OK");
    return bad?1:0;
}
