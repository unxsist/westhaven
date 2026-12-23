// A look at one moment between two games, for whoever is searching. Not a test.
#include "SpelYard.h"
#include "IslandSpelSport.h"
int main(int n,char** a)
{
    if(n>1 && a[1][0]=='w') {
        Yard w(2,Lines[1],901u); w.Run(4.); for(int t=1;t<Weide::Toys;t++) for(int s=0;s<2;s++) { const auto f=Weide::Spot(Weide::Toy(t),s); w.Stand(0,f.x,f.y,f.yaw); w.Stand(1,-690.,50.); w.Run(.12); Weide& m=w.G(0).spel.Play().weide; Weide::Toy q=Weide::None; int side=-1; const bool near=m.Near(w.G(0),q,side); const auto& p=w.G(0).Player();
            w.kids[0]->c.use=true; w.Run(.03); std::printf("toy %d side %d: near %d (%d %d) air %d z %.2f; then on %d busy %d\n",t,s,near,int(q),side,w.G(0).airborne,p.z,int(m.me.on),w.G(0).spel.busy); w.Run(1.); w.kids[0]->c.use=true; w.Run(.03); std::printf("   after a second: on %d busy %d hauled %d\n",int(m.me.on),w.G(0).spel.busy,w.G(0).Hauled()); w.Run(.5); }
        return 0;
    }
    if(n>1 && a[1][0]=='b') {
        Yard w(2,Lines[0],300u); w.Run(4.); for(int i=0;i<2;i++) { w.Put(i,Park::Bumpers); w.Run(.1); w.Press(i); w.Run(.5); } const int car[2]={w.F(0).seat,w.F(1).seat};
        for(int i=0;i<2;i++) w.kids[size_t(i)]->does=[&w,&car,i](Yard::Kid& k,double) { const Bumper &me=k.g->fair.cars[size_t(car[i])],&he=k.g->fair.cars[size_t(car[1-i])]; const double b=std::remainder(std::atan2(he.y-me.y,he.x-me.x)-me.yaw,6.2831853); k.c.go=std::abs(b)<1.2?1.:std::abs(b)<2.2?.45:0.; k.c.brake=k.c.go>0.?0.:1.; k.c.steer=std::clamp(b*1.6,-1.,1.); };
        for(int s=0;s<60;s++) { w.Run(.5); std::printf("%5.1f:",s*.5); for(int i=0;i<2;i++) { const Bumper& b=w.F(i).cars[size_t(car[i])]; std::printf("  %6.2f %6.2f yaw %5.2f v %5.2f %5.2f go %.2f br %.2f st %5.2f bops %d",b.x-Park::RinkX,b.y-Park::RinkY,b.yaw,b.vx,b.vy,w.kids[size_t(i)]->c.go,w.kids[size_t(i)]->c.brake,w.kids[size_t(i)]->c.steer,w.F(i).bops); } int near=0; const Bumper& m=w.F(0).cars[size_t(car[0])]; for(const Bumper& b:w.F(0).cars) near+=std::hypot(b.x-m.x,b.y-m.y)<2.4; std::printf("  near %d rink %.0f\n",near-1,w.F(0).rink); }
        return 0;
    }
    for(const auto ride:{Park::Draak,Park::Logs}) {
        Yard w(2,Lines[0],uint32_t(int(ride)*2)); w.Run(4.); const auto hold=[&](int i) { w.kids[size_t(i)]->does=[&w,i,ride](Yard::Kid& k,double) { if(k.g->fair.on==Park::None) w.Put(i,ride); }; }; hold(0); hold(1);
        const auto tell=[&](const char* when) { std::printf("%-8s %s:",Park::Name(ride),when); for(int i=0;i<2;i++) { const Park& f=w.F(i); const int k=f.on==ride?f.train:0; const auto& b=f.berths[Park::Dock(ride,k)]; const auto& c=w.G(i).company.all[size_t(w.Slot(1-i))]; const bool open=ride==Park::Draak?f.dragon.trains[k].phase==CoasterTrain::Open:f.stream.logs[k].open;
            std::printf("  [%d lead %d on %d tr %d open %d wants %d away %d waited %.2f | mate on %d at %d here %d | friend here %d rides %d aloft %d still %d %.1f %.1f | me z %.2f]",i,f.leads,f.on,k,open,b.wants,b.away,b.waited,f.mates[size_t(w.Slot(1-i))].on,f.mates[size_t(w.Slot(1-i))].at,f.mates[size_t(w.Slot(1-i))].here,c.here,c.rides,c.aloft,c.still,c.x,c.y,w.G(i).Player().z); } std::printf("\n"); };
        w.Until(70.,[&] { return w.F(0).Near(w.G(0))==ride && w.F(0).Rests(ride); }); tell("before"); w.Press(0); tell("pressed"); for(int s=0;s<9;s++) { w.Run(.25); tell("then"); }
    }
}
