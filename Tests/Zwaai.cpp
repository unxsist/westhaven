// ZOEF, the plane that does what his arms say: it goes where he points, knocks the pins over, flies four different tricks and comes back to his feet; what it
// flies past stands clear of it; he can sit in it and get out at every moment; and two games see the same.
#include "IslandSim.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <memory>
#include <sstream>
using namespace island;
namespace
{
constexpr double Dt=1./60.; using Z=Zwaai; int wrong=0;
void Must(bool good,const char* what) { if(!good) { std::printf("FAIL %s\n",what); ++wrong; } }
void Loop(Game& g,double s,const Control& c={}) { for(int i=0;i<int(s/Dt);i++) g.Step(c,Dt); }
Control E() { Control c; c.use=true; return c; }
Control Arms(double go,double steer,bool up=false) { Control c; c.go=std::max(0.,go); c.brake=std::max(0.,-go); c.steer=steer; c.jump=up; return c; }
// What stands round it in the real world (hangars, houses): it flew right through a hangar for a day, because nothing stood here.
const std::vector<Block>& Town()
{
    static const std::vector<Block> all=[] { std::vector<Block> t; std::ifstream in("Tests/World.txt"); std::string line; while(std::getline(in,line)) if(line.size()>2 && line[0]=='W') { std::istringstream s(line.substr(1)); Block b{}; int deck=0; s>>b.x>>b.y>>b.halfX>>b.halfY>>b.top>>b.low>>deck; if(double turn=0.;s>>turn) b.turn=turn; b.deck=deck!=0; if(std::abs(b.x-Z::X)<170. && std::abs(b.y-Z::Y)<170. && b.top>5.) t.push_back(b); } return t; }();
    return all;
}
std::unique_ptr<Game> There(double x,double y,double z=Z::Floor) { auto g=std::make_unique<Game>(); Z::Stand(*g); for(const Block& b:Town()) g->walls.push_back(b); for(int r=0;r<4;r++) for(int k=0;k<=r;k++) g->AddProp(Toy::Pin,Z::PinX+r*1.5,Z::PinY+(k-r*.5)*1.5,0.,1.6,900,Z::Floor); g->AddProp(Toy::Ball,Z::BallX,Z::BallY,0.,1.2,901,Z::Floor);
    g->SetActiveForTest(Foot); g->fleet[size_t(Foot)]={x,y,z,0.}; g->airborne=false; g->Step({},Dt); return g; }
}
int main(int n,char** a)
{
    const auto Want=[&](const char* one) { if(n<2) { std::printf("== %s\n",one); return true; } for(int i=1;i<n;i++) if(!std::strcmp(a[i],one)) return true; return false; };
    if(Want("zwaaien")) {
        auto g=There(Z::SpotX+1.,Z::SpotY-.6); auto& z=g->werf.zwaai; Must(g->werf.Near(*g)==Werf::Offer::Wand,"nothing to wave with"); g->Step(E(),Dt); Must(z.mine,"he does not wave"); Loop(*g,.6);
        const auto Goes=[&](double go,double steer,double s) { const auto w=z.plane.at; Loop(*g,s,Arms(go,steer)); return Z::V{z.plane.at.x-w.x,z.plane.at.y-w.y,0.}; };
        const auto left=Goes(0.,-1.,2.4),back=Goes(0.,1.,2.6),away=Goes(1.,0.,3.),come=Goes(-1.,0.,3.); std::printf("points left: %+.1f east; right: %+.1f; away: %+.1f south; here: %+.1f\n",left.x,back.x,away.y,come.y);
        Must(left.x>3. && back.x<-3. && away.y>3. && come.y<-3.,"it goes another way than he points");                                // he looks to the south: his left is the east
        const auto& p=g->Player(); Must(std::hypot(p.x-Z::SpotX,p.y-Z::SpotY)<.4,"he walks away himself"); double far_=0.; for(double q=0.;q<6.3;q+=.4) { Loop(*g,1.3,Arms(std::cos(q),std::sin(q))); far_=std::max(far_,std::hypot(z.plane.at.x-Z::X,z.plane.at.y-Z::Y)); }
        std::printf("round the edge: at most %.1f m from the middle\n",far_); Must(far_<Z::Room+.2,"off its field"); g->Step(E(),Dt); Loop(*g,.2); Must(!z.mine,"he cannot stop"); Loop(*g,1.,Arms(1.,0.)); Must(std::hypot(p.x-Z::SpotX,p.y-Z::SpotY)>1.,"he does not walk again");
        Loop(*g,40.); std::printf("home by itself: %.1f m\n",std::hypot(z.plane.at.x-Z::HomeX,z.plane.at.y-Z::HomeY)); Must(std::hypot(z.plane.at.x-Z::HomeX,z.plane.at.y-Z::HomeY)<1.2,"it does not go home");
    }
    if(Want("kegels")) {
        // At the pins and at the ball, as a child would steer it: always the arm that points at them most.
        auto g=There(Z::SpotX,Z::SpotY); auto& z=g->werf.zwaai; g->Step(E(),Dt); double t=0.; int down=0; for(;t<40.;t+=Dt) { const double dx=Z::PinX+2.-z.plane.at.x,dy=Z::PinY-z.plane.at.y; if(std::hypot(dx,dy)<1.5) break; g->Step(std::abs(dx)>std::abs(dy)*1.2?Arms(0.,dx>0.?-1.:1.):Arms(dy>0.?1.:-1.,0.),Dt); }
        for(double k=0.;k<2.;k+=Dt) g->Step(Arms(0.,-1.),Dt);
        for(const auto& q:g->props) if(q.group==900 && q.moved) ++down; std::printf("%.1f s to the pins, %d down\n",t,down); Must(down>=6,"the pins stand");
        for(t=0.;t<40.;t+=Dt) { const double dx=Z::BallX-z.plane.at.x,dy=Z::BallY-z.plane.at.y; if(std::hypot(dx,dy)<3.2) break; g->Step(std::abs(dx)>std::abs(dy)*1.2?Arms(0.,dx>0.?-1.:1.):Arms(dy>0.?1.:-1.,0.),Dt); } Loop(*g,1.5,Arms(0.,1.)); double rolls=0.; for(const auto& q:g->props) if(q.group==901) rolls=std::hypot(q.x-Z::BallX,q.y-Z::BallY);
        std::printf("the ball rolled %.1f m\n",rolls); Must(rolls>2.,"the ball lies still");
    }
    if(Want("vlucht")) {
        std::printf("%zu tall things stand round it\n",Town().size()); Must(Town().size()>8,"the town is not there");
        auto g=There(Z::SpotX,Z::SpotY); auto& z=g->werf.zwaai; g->Step(E(),Dt); int seen=0,hits=0; for(int k=0;k<4;k++) {
            Loop(*g,2.,Arms(k%2?1.:0.,k%2?0.:1.)); g->Step(Arms(0.,0.,true),Dt); Must(z.Flies(),"it does not fly"); seen|=1<<z.Which(); double t=0.,step=0.,top=0.,near=99.,calm=0.; Z::V was=z.plane.at,soft=z.Calm(0.); char where[120]="";
            for(;t<80. && z.Flies();t+=Dt) { g->Step({},Dt); const auto& q=z.plane.at; step=std::max(step,std::hypot(q.x-was.x,q.y-was.y,q.z-was.z)); was=q; top=std::max(top,q.z); if(t>20.) near=std::min(near,std::hypot(q.x-Z::SpotX,q.y-Z::SpotY)); const auto c=z.Calm(z.t); calm=std::max(calm,std::hypot(c.x-soft.x,c.y-soft.y,c.z-soft.z)); soft=c;
                if(q.z>5.) { const auto at=q; z.plane.at.z=-999.;                                       // itself out of the way for a moment
                    for(double r:{0.,2.8}) for(double h=0.;h<(r>0.?6.2:.1);h+=.785) if(g->Obstructed(at.x+r*std::cos(h),at.y+r*std::sin(h),at.z-.3,.5,2.6) || Terrain(at.x,at.y)>at.z-1.5) { if(!hits++) { std::snprintf(where,sizeof where,"  HITS something at %.0f %.0f %.1f",at.x,at.y,at.z); for(size_t i=1;i<g->fleet.size();i++) if(std::hypot(g->fleet[i].x-at.x,g->fleet[i].y-at.y)<9.) std::printf("  ride %zu %s at %.1f %.1f %.1f\n",i,g->Ride(Vehicle(i)).id,g->fleet[i].x,g->fleet[i].y,g->fleet[i].z); } }
                    z.plane.at=at; } }
            std::printf("trick %d: %.1f s, top %.0f m, fastest %.2f m a frame (film %.2f), %.1f m over him, home within %.2f m%s\n",z.Which(),t,top-3.,step,calm,near,std::hypot(z.plane.at.x-Z::HomeX,z.plane.at.y-Z::HomeY),where); Must(t>35. && t<60. && step<.35 && calm<.35 && std::hypot(z.plane.at.x-Z::HomeX,z.plane.at.y-Z::HomeY)<.2,"the flight"); Must(z.mine,"the wands are gone"); Loop(*g,1.);
        }
        Must(seen==15 && !hits,"four tricks in the clear");
    }
    if(Want("erin")) {
        // He gets in, the man with the ear muffs waves, it flies and he is back beside it. And out at every moment.
        auto g=There(Z::HomeX+2.2,Z::HomeY+1.9); auto& w=g->werf; Must(w.Near(*g)==Werf::Offer::Zoef,"no way in"); g->Step(E(),Dt); Must(w.on==Werf::Zoef,"not in it"); double t=0.,off=0.; for(;t<80.;t+=Dt) { g->Step({},Dt); const auto s=w.Sits(); const auto& p=g->Player(); off=std::max(off,std::hypot(p.x-s.x,p.y-s.y,p.z+.46-s.z)); if(t>5. && !w.zwaai.Flies()) break; }
        std::printf("up and round and down again: %.0f s, never more than %.2f m from his seat\n",t,off); Must(t>38. && t<65. && off<.02 && w.on==Werf::Zoef,"the ride"); g->Step(E(),Dt); Loop(*g,1.); Must(w.on==Werf::None && !g->airborne,"he does not get out");
        int bad=0; for(double out=.8;out<52.;out+=2.9) { auto h=There(Z::HomeX+2.2,Z::HomeY+1.9); h->Step(E(),Dt); Loop(*h,out); h->Step(E(),Dt); const bool air=h->airborne; Loop(*h,.5); Control c; for(double q=0.;q<90. && h->airborne;q+=Dt) h->Step(c,Dt); Loop(*h,2.); if(h->werf.on!=Werf::None || h->airborne) { ++bad; std::printf("  out after %.1f s (%s): still %s at %.0f %.0f %.1f\n",out,air?"in the air":"on the ground",h->werf.on?"in it":"in the air",h->Player().x,h->Player().y,h->Player().z); } }
        Must(!bad,"somewhere he cannot get out");
    }
    if(Want("hond")) {
        // His dog: on the other seat for the whole flight, out again with him, and down with him when he jumps.
        for(double out:{0.,24.}) {
            auto g=There(Z::HomeX+2.2,Z::HomeY+1.9); auto& w=g->werf; const Pet& d=g->pet; g->pet.on=true; g->pet.Whistle(*g); Loop(*g,1.); g->Step(E(),Dt); Loop(*g,.5); Must(w.on==Werf::Zoef && d.aloft==5,"the dog stays behind"); double t=0.; bool along=true;
            for(;t<80.;t+=Dt) { g->Step({},Dt); along&=d.aloft==5; if(out>0. && t>out) break; if(t>5. && !w.zwaai.Flies()) break; }
            Must(along,"the dog falls out of it"); g->Step(E(),Dt); for(double q=0.;q<90. && g->airborne;q+=Dt) g->Step({},Dt); Loop(*g,8.);
            const auto& p=g->Player(); const double far_=std::hypot(d.x-p.x,d.y-p.y),high=d.z-g->Floor(d.x,d.y,d.z+.3); std::printf("out %s: the dog %.1f m from him, %.2f above the ground\n",out>0.?"in the air":"at home",far_,high); Must(!d.aloft && far_<12. && std::abs(high)<.3,"the dog is lost");
        }
    }
    if(Want("bouwdoos")) {
        // The box of building blocks: every tile changes its own part, six times round is back where it began, he walks over them without being held, and what
        // he keeps comes back. Then two at once, at the same tile too: both have the same plane in the end, and a third who comes in later has it as well.
        auto g=There(Z::X+Z::TileX,Z::TileY(0)); auto& z=g->werf.zwaai;
        for(double s:{-1.,1.}) for(int k=0;k<4;k++) {
            auto& p=g->fleet[size_t(Foot)]; p.x=Z::X+s*Z::TileX; p.y=Z::TileY(k); p.z=Z::Floor; g->Step({},Dt); Must(g->werf.Near(*g)==Werf::Offer::Swap,"no tile"); const auto was=z.parts; g->Step(E(),Dt); Loop(*g,.3);
            int other=0; for(int i=0;i<4;i++) if(i!=k && z.parts[size_t(i)]!=was[size_t(i)]) ++other; Must(z.parts[size_t(k)]==(was[size_t(k)]+1)%6 && !other && z.swapped[size_t(k)]<.5,"the wrong part"); Must(g->werf.on==Werf::None && g->active==Foot && std::hypot(p.x-(Z::X+s*Z::TileX),p.y-Z::TileY(k))<.3,"it holds him");
        }
        for(int i=0;i<4;i++) { auto& p=g->fleet[size_t(Foot)]; p.x=Z::X-Z::TileX; p.y=Z::TileY(2); p.z=Z::Floor; g->Step(E(),Dt); Loop(*g,.1); } Must(z.parts[2]==0,"six are not a round"); const int all=z.Built(); Zwaai again; again.Build(all); Must(again.parts==z.parts,"he does not find it as he left it"); again.Build(99999); Must(!again.Built(),"nonsense gets in"); again.Build(-3); Must(!again.Built(),"nonsense gets in");
        z.Hear(Z::Builds,8*5+1,9.,0.,0.,0.,0.); z.Hear(Z::Builds,7,9.,0.,0.,0.,0.); z.Hear(Z::Builds,-4,9.,0.,0.,0.,0.); Must(z.Built()==all,"nonsense comes over the line");
        // While it is in the air as well.
        z.Start(g->werf.clock); Loop(*g,20.); { auto& p=g->fleet[size_t(Foot)]; p.x=Z::X+Z::TileX; p.y=Z::TileY(3); p.z=Z::Floor; const auto was=z.parts[3]; g->Step(E(),Dt); Must(z.Flies() && z.parts[3]!=was,"not in the air"); }
        std::unique_ptr<Game> who[3]; for(int i=0;i<3;i++) { who[i]=There(Z::X+(i?1.:-1.)*Z::TileX,Z::TileY(0)); who[i]->words.me=i; who[i]->words.on=true; who[i]->words.who=3; who[i]->werf.outside=true; } who[0]->werf.zwaai.Build(1295); who[1]->werf.zwaai.Build(77);
        std::vector<std::pair<int,std::pair<int,Werf::Note>>> post; int step=0; double now=50.; const auto All=[&](unsigned uses) {
            now+=Dt; ++step; for(auto& m:post) if(m.first==step) for(int i=0;i<3;i++) if(i!=m.second.first && (who[i]->words.who>>i&1)) who[i]->werf.Hear(m.second.second);
            for(int i=0;i<3;i++) { who[i]->werf.clock=now; Control c; c.use=uses>>i&1; who[i]->Step(c,Dt); for(const auto& m:who[i]->werf.told) post.push_back({step+5+3*i,{i,m}}); who[i]->werf.told.clear(); } };
        for(int i=0;i<200;i++) All(0); Must(who[0]->werf.zwaai.parts==who[1]->werf.zwaai.parts,"they begin with two planes");
        for(int k=0;k<400;k++) { const unsigned r=unsigned(k*2654435761u)>>13; for(int i=0;i<2;i++) if(r>>(8+i)&1) { auto& p=who[i]->fleet[size_t(Foot)]; p.y=Z::TileY(int(r>>(3+2*i))&3); } All(k%23==7?3:r%29==1?1:r%31==2?2:0); }
        for(int i=0;i<30;i++) All(0); Must(who[0]->werf.zwaai.parts==who[1]->werf.zwaai.parts,"they build two planes"); for(auto& one:who) one->words.who=7; for(int i=0;i<200;i++) All(0); Must(who[0]->werf.zwaai.parts==who[2]->werf.zwaai.parts,"who comes in later sees another plane");
        int changes=0; for(int s:who[0]->werf.zwaai.stamps) changes+=s; std::printf("three games, %d changes, one plane: %d %d %d %d\n",changes,who[2]->werf.zwaai.parts[0],who[2]->werf.zwaai.parts[1],who[2]->werf.zwaai.parts[2],who[2]->werf.zwaai.parts[3]); Must(changes>20,"nobody built");
    }
    if(Want("samen")) {
        // One waves, the other sits in it: both see the plane at the same place.
        auto x=There(Z::SpotX,Z::SpotY),y=There(Z::HomeX+2.2,Z::HomeY+1.9); x->words.me=0; y->words.me=1; x->werf.outside=y->werf.outside=true; double now=50.; std::vector<std::pair<int,Werf::Note>> post; int step=0;
        const auto Both=[&](const Control& cx,const Control& cy) {
            now+=Dt; ++step; x->werf.clock=y->werf.clock=now; const auto &p=x->Player(),&q=y->Player(); x->werf.others={{q.x,q.y,q.z}}; y->werf.others={{p.x,p.y,p.z}}; for(auto& m:post) if(m.first/2==step) (m.first%2?*x:*y).werf.Hear(m.second); x->Step(cx,Dt); y->Step(cy,Dt);
            for(const auto& m:x->werf.told) { post.push_back({(step+6)*2,m}); }
            for(const auto& m:y->werf.told) { post.push_back({(step+6)*2+1,m}); }
            x->werf.told.clear(); y->werf.told.clear(); };
        const auto Apart=[&] { const auto &p=x->werf.zwaai.plane.at,&q=y->werf.zwaai.plane.at; return std::hypot(p.x-q.x,p.y-q.y,p.z-q.z); }; double most=0.,air=0.;
        Both(E(),{}); for(int i=0;i<30;i++) Both({},{}); Both({},E()); for(int i=0;i<30;i++) Both({},{}); Must(x->werf.zwaai.mine && y->werf.on==Werf::Zoef && x->werf.zwaai.Other(0),"he does not see his friend in it");
        for(int i=0;i<600;i++) { Both(Arms(i%300<150?1.:-1.,i%200<100?.4:-.4),{}); most=std::max(most,Apart()); } Must(!y->werf.zwaai.Flies(),"it went by itself while somebody waved"); Both(Arms(0.,0.,true),{}); for(int i=0;i<60;i++) Both({},{}); Must(x->werf.zwaai.Flies() && y->werf.zwaai.Flies(),"not both see it fly");
        for(int i=0;i<3600 && x->werf.zwaai.Flies();i++) { Both({},{}); if(x->werf.zwaai.Flies() && y->werf.zwaai.Flies()) air=std::max(air,Apart()); } std::printf("apart on the ground at most %.2f m, in the air %.2f m; trick %d and %d\n",most,air,x->werf.zwaai.Which(),y->werf.zwaai.Which()); Must(most<1.8 && air<.4 && x->werf.zwaai.Which()==y->werf.zwaai.Which(),"they do not see the same");
        Must(y->werf.on==Werf::Zoef && x->werf.zwaai.mine,"thrown out after the landing");
    }
    std::printf(wrong?"%d WRONG\n":"ALL GOOD\n",wrong); return wrong?1:0;
}
