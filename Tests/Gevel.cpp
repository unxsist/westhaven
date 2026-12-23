// Walks round and into every building with a face (IslandGevelVorm.inl) with the game's own rules, engine-free. Each one stands on a floor of its
// own high above the island, turned as in the city. Can he get to every front door, into every hall and to the back of it, to the
// top of every slide, to the lift, and out again from wherever he got? Exit code 1 when not. `Gevel <Name> <z>` prints one of them as a map.
// LAAG=1.0 before it: the street lies so much lower than its floor, as on a slope, with the stone steps that the game lays before its doors.
#include "IslandSim.h"
#include "IslandSolid.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <map>
#include <string>
#include <tuple>
#include <vector>
#define TCHAR char
#define TEXT(x) x
#include "IslandGevelVorm.inl"
using namespace island;
struct Cell { int x,y,z; bool operator<(const Cell& o) const { return std::tie(x,y,z)<std::tie(o.x,o.y,o.z); } };
struct Node { Pose p; std::vector<int> from; bool out=false; };
int main(int argc,char** argv)
{
    Game g;
    constexpr double S=.35,High=400.; const char* low_=std::getenv("LAAG"); const double Drop=low_?std::atof(low_):0.;
    int laid=0,bad=0,n=0,halls=0,bells=0,slides=0,roofs=0,lifts=0; size_t all=0;
    for(const gevel::FShape& H:gevel::Shapes) {
        const int nth=n++;
        if(argc>1 && std::strcmp(argv[1],H.Id)) continue;
        const double cx=-4400.+(nth%50)*170.,cy=-4400.+(nth/50)*170.,yaw=.3+nth*.37;      // never square to the axes
        const double ox=std::cos(yaw),oy=std::sin(yaw),sx=oy,sy=-ox;                      // out of the front, and to the right of who looks at it
        const auto at=[&](double x,double y,double z) { Pose p; p.x=cx+sx*x+ox*y; p.y=cy+sy*x+oy*y; p.z=High+z; return p; };
        const auto own=[&](const Pose& p,double& x,double& y) { const double dx=p.x-cx,dy=p.y-cy; x=dx*sx+dy*sy; y=dx*ox+dy*oy; };
        const auto bar=[&](double x0,double x1,double y0,double y1,double top,double low,bool deck) {
            const Pose c=at((x0+x1)*.5,(y0+y1)*.5,0.); Block b{c.x,c.y,(y1-y0)*.5,(x1-x0)*.5,High+top,low}; b.turn=yaw; b.deck=deck; g.walls.push_back(b); };
        bar(-60.,60.,-75.,45.,-Drop,High-Drop-2.,true);
        if(Drop>.1) for(int d=0;d<H.NumDoors;d++) { const auto& D=H.Doors[d]; const double a=double(D.Yaw),half=std::min(double(D.Wide)*.5+.2,H.Front*.5-.1);         // the same as FIslandBuilder::Gevel
            for(int k=0;k<11;k++) { const double top=-.165*(k+1),in=k?0.:.15,far=.15+.30*k-in; if(top<-Drop+.05) break; const Pose c=at(D.X-std::sin(a)*far,D.Y+std::cos(a)*far,0.); Block b{c.x,c.y,.155+in,half,High+top,High-Drop-1.}; b.turn=yaw+a; b.deck=true; g.walls.push_back(b); } }
        for(int k=0;k<H.NumBoxes;k++) { const auto& B=H.Boxes[k]; bar(B.X0,B.X1,B.Y0,B.Y1,B.Top,B.Low>0.f || (B.bDeck && B.Low<0.f)?High+B.Low:High-Drop-1.,B.bDeck); }
        const auto spot=[&](const char* id) -> const gevel::FSpot* { for(int k=0;k<H.NumSpots;k++) if(!std::strcmp(H.Spots[k].Id,id)) return &H.Spots[k]; return nullptr; };
        const gevel::FSpot *below=spot("Lift"),*above=spot("LiftBoven");
        std::vector<gevel::FSpot> slide; for(int k=0;k<H.NumSpots;k++) if(!std::strncmp(H.Spots[k].Id,"Glij",4)) slide.push_back(H.Spots[k]);
        if(below && above) {                                                              // the landing of the lift, as in GevelMoves
            const double X=above->X,Y=above->Y,T=above->Z; lifts++;
            bar(X-1.45,X+1.45,Y-1.6,Y+1.4,T,High+T-.3,true); bar(X-1.5,X+1.5,Y+1.36,Y+1.5,T+1.15,High+T-.2,false);
            for(double E:{-1.,1.}) bar(X+E*1.52-.07,X+E*1.52+.07,Y-1.5,Y+1.5,T+1.15,High+T-.2,false);
        }
        // And the walls that the game lays at the very end wherever something looks solid (IslandSolid.cpp): one block too many would close a hall.
        if(const auto* cuts=CutsOf(std::string("SM_Gevel")+H.Id)) {
            Firm firm(g); Firm::Drawn d; d.cuts=cuts; d.x=cx; d.y=cy; d.z=High; d.ax[0][0]=sx; d.ax[0][1]=sy; d.ax[1][0]=ox; d.ax[1][1]=oy; firm.Add(d); laid+=firm.Settle();
        }
        std::map<Cell,int> seen; std::vector<Node> nodes; std::deque<int> todo;
        const auto add=[&](const Pose& p,int from) {
            double x,y; own(p,x,y);
            if(std::abs(x)>H.Front*.5+7. || y>9. || y<-H.Deep-7.) return;                 // round the house is far enough
            const Cell c{int(std::lround(x/S)),int(std::lround(y/S)),int(std::lround((p.z-High)/.3))};
            const auto [it,fresh]=seen.try_emplace(c,int(nodes.size()));
            if(fresh) { nodes.push_back({p,{}}); todo.push_back(it->second); }
            if(from>=0 && from!=it->second) nodes[size_t(it->second)].from.push_back(from);
        };
        Pose first=at(H.Front*.5+3.,3.,-Drop); add(first,-1);
        bool slid=false,rose=false;
        while(!todo.empty() && nodes.size()<400000) {
            const int i=todo.front(); todo.pop_front(); const Pose p=nodes[size_t(i)].p; double x,y; own(p,x,y);
            if(below && above) for(int e=0;e<2;e++) { const auto &a=e?*above:*below,&b=e?*below:*above; if(std::hypot(x-a.X,y-a.Y)<1.1 && std::abs(p.z-High-a.Z)<1.3) { rose=true; add(at(b.X,b.Y,b.Z),i); } }
            if(slide.size()>2 && std::hypot(x-slide[0].X,y-slide[0].Y)<1.2 && std::abs(p.z-High-slide[0].Z)<1.3) { slid=true; nodes[size_t(i)].out=true; }
            for(int k=0;k<8;k++) {
                const double a=yaw+k*.785398,len=k%2?S*1.41421356:S; Pose q=p; bool shut=false;
                for(double d=.0875;d<=len+1e-6 && !shut;d+=.0875) {
                    Pose m=q; m.x=p.x+d*std::cos(a); m.y=p.y+d*std::sin(a);
                    const double f=g.Floor(m.x,m.y,q.z);
                    if(f>q.z+.55) { shut=true; break; }
                    if(q.z-f>.38) {
                        if(g.Hits(q,m.x,m.y,q.z,.28)) { shut=true; break; }
                        if(q.z-f>3.) { nodes[size_t(i)].out=true; shut=true; break; }      // over an edge: he can always jump down
                        m.z=f; q=m; add(m,i); shut=true; break;
                    }
                    m.z=f; if(g.Hits(q,m.x,m.y,m.z,.28)) { shut=true; break; }
                    q=m;
                }
                if(!shut) add(q,i);
            }
        }
        // Who can get back to the street? From the street backwards along every step he made.
        std::vector<char> home(nodes.size(),0); std::deque<int> back;
        for(size_t i=0;i<nodes.size();i++) { double x,y; own(nodes[i].p,x,y); if(nodes[i].out || (y>2.5 && nodes[i].p.z<High-Drop+.2)) { home[i]=1; back.push_back(int(i)); } }
        while(!back.empty()) { const int i=back.front(); back.pop_front(); for(int f:nodes[size_t(i)].from) if(!home[size_t(f)]) { home[size_t(f)]=1; back.push_back(f); } }
        const auto reached=[&](double x,double y,double z,double r,double dz=.8) { for(const Node& q:nodes) { double u,v; own(q.p,u,v); if(std::hypot(u-x,v-y)<r && std::abs(q.p.z-High-z)<dz) return true; } return false; };
        std::string text; char line[300]; int wrong=0;
        const auto say=[&](bool fail,const char* f,auto... a) { std::snprintf(line,sizeof line,f,a...); text+=std::string(fail?"  FAIL ":"  note ")+line+"\n"; if(fail) wrong++; };
        for(int k=0;k<H.NumBells;k++) { const auto& B=H.Bells[k]; bells++; const double a=double(B.Yaw),ux=std::sin(a),uy=std::cos(a);      // half a metre before the leaf
            if(!reached(B.X-ux*.55,B.Y+uy*.55,B.Z,.6)) say(true,"front door %d at (%.1f %.1f %.1f) cannot be reached",k,double(B.X),double(B.Y),double(B.Z)); }
        for(int k=0;k<H.NumHalls;k++) { const auto& R=H.Halls[k]; halls++; const double a=double(R.Yaw),wx=std::cos(a),wy=std::sin(a);           // x and y of the hall, turned with its door
            const auto in=[&](double u,double v,double& x,double& y) { x=R.X+u*wx-v*wy; y=R.Y+u*wy+v*wx; };
            int can=0,may=0;
            for(double v=-.8;v>-R.Deep+.5;v-=.7) for(double u=-R.Wide*.5+.6;u<R.Wide*.5-.5;u+=.7) { double x,y; in(u,v,x,y); may++; can+=reached(x,y,R.Z,.4); }
            double x,y; in(0.,-R.Deep*.5,x,y); const bool half=reached(x,y,R.Z,1.4);
            if(!half || can*3<may) say(true,"hall %d (kind %d, %.1f x %.1f): %d of %d places, middle %s",k,R.Kind,double(R.Wide),double(R.Deep),can,may,half?"yes":"no");
            else if(can*2<may) say(false,"hall %d (kind %d): %d of %d places",k,R.Kind,can,may); }
        if(slide.size()>2) { slides++; if(!slid) say(true,"the top of the slide (%.1f %.1f %.1f) cannot be reached",double(slide[0].X),double(slide[0].Y),double(slide[0].Z));
            for(size_t k=1;k<slide.size();k++) if(slide[k].Z>slide[k-1].Z+.02) { say(true,"the slide goes up at point %d",int(k)); break; } }
        if(below && !rose) say(true,"the lift (%.1f %.1f) cannot be reached",double(below->X),double(below->Y));
        size_t stuck=0; const Node* there=nullptr; for(size_t i=0;i<nodes.size();i++) if(!home[i]) { stuck++; there=&nodes[i]; }
        if(there) { double x,y; own(there->p,x,y); say(stuck>3 && std::strncmp(H.Id,"Hof",3),"%zu places he does not get away from without a jump, one at (%.1f %.1f %.1f)",stuck,x,y,there->p.z-High); }
        double top=0.; for(const Node& q:nodes) top=std::max(top,q.p.z-High);
        const bool roof=H.Roof[3]>0.f && reached(H.Roof[0],H.Roof[1],H.Roof[2],H.Roof[3]+.5); roofs+=roof;
        all+=nodes.size(); bad+=wrong;
        std::printf("%-12s %6zu places, highest %5.1f%s\n%s",H.Id,nodes.size(),top,roof?" (its roof)":"",text.c_str());
        if(argc>2) { const double z=std::atof(argv[2]);                                                                                     // a floor as a map
            for(double y=6.;y>-H.Deep-3.;y-=S) { for(double x=-H.Front*.5-3.;x<H.Front*.5+3.;x+=S) { const auto it=seen.find({int(std::lround(x/S)),int(std::lround(y/S)),int(std::lround(z/.3))}); std::putchar(it==seen.end()?'#':home[size_t(it->second)]?'.':'!'); } std::putchar('\n'); } }
    }
    std::printf("%d buildings, %zu places: %d front doors, %d halls, %d slides, %d lifts, %d roofs he can walk to; %d walls laid at the end\n%s\n",n,all,bells,halls,slides,lifts,roofs,laid,bad?"NOT YET":"DOORS OK");
    return bad?1:0;
}
