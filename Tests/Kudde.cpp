// The families of the new land (IslandDierenKudde.cpp), each put down somewhere it fits: he stands still, runs, honks, jumps, strokes, drives, and they do what they
// are for. KUDDE_WHO=4..17 only that family, KUDDE_TRACE=1 says what happens.
#include "IslandDierenKudde.h"
#include "IslandSim.h"
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <string>
using namespace island; using Wild=Dieren::Wild; using Volk=Wild::Volk;
namespace
{
int poor=0; void Must(bool good,const std::string& what) { if(!good) { ++poor; if(poor<60) std::printf("FAIL %s\n",what.c_str()); } }
constexpr double F=1./30.; bool luid=false;
struct Rnd { unsigned s; double operator()() { s=s*1664525u+1013904223u; return double(s>>8)*(1./16777216.); } };
struct Oog { double x[Wild::Meest]={},y[Wild::Meest]={},z[Wild::Meest]={},yaw[Wild::Meest]={}; bool on[Wild::Meest]={}; double hop=0.,spin=0.,wall=0.,time=0.; int seen=0,douche=0,hap=0,events=0; } o;
double Wrap(double a) { while(a>3.14159) a-=6.28319; while(a<-3.14159) a+=6.28319; return a; }
void Tick(Game& g,const Control& c,int v)
{
    g.Step(c,F); g.dieren.Show(g,F); auto& W=*g.dieren.wild;
    for(;o.events<g.dieren.events;o.events++) { const auto& e=g.dieren.ring[size_t(o.events&31)]; if(e.who>=Dieren::Wilde) { o.douche+=e.what==Dieren::Zeg::Douche; o.hap+=e.what==Dieren::Zeg::Hap; } }
    for(int i=Wild::Eerste[v];i<Wild::Eerste[v+1];i++) {
        const auto& w=W.alle[size_t(i)]; if(!w.is) { o.on[i]=false; continue; }
        Must(std::isfinite(w.x+w.y+w.z+w.yaw+w.speed+w.roll+w.deep),"it is somewhere"); o.time+=F; const bool loose=w.mee || w.deep>.1 || w.clock<.8;
        if(o.on[i] && !loose) { const double q=std::hypot(std::hypot(w.x-o.x[i],w.y-o.y[i]),w.z-o.z[i])/F; if(luid && q>16.) std::printf("    %d leaps %.1f m/s, z %.2f to %.2f swims %d air %d\n",i,q,o.z[i],w.z,w.swims,w.air); o.hop=std::max(o.hop,q); o.spin=std::max(o.spin,std::abs(Wrap(w.yaw-o.yaw[i]))/F); }
        if(!w.mee && !w.air && w.deep<.1 && g.Obstructed(w.x,w.y,w.z+.1,.05,.5)) o.wall+=F;
        float bone[dino::MostBones*12]; w.body.Export(bone); float sum=0.f; for(float q:bone) sum+=q; Must(std::isfinite(sum),"its bones are numbers");
        o.x[i]=w.x; o.y[i]=w.y; o.z[i]=w.z; o.yaw[i]=w.yaw; o.on[i]=!loose;
    }
}
void Put(Game& g,double x,double y) { g.SetActiveForTest(Foot); Pose& p=g.fleet[Foot]; p.x=x; p.y=y; p.z=g.Floor(x,y,Terrain(x,y)+1.); p.speed=p.vz=0.; g.airborne=false; g.swim=false; }
double Near(const Game& g,int v,int from=0) { double best=1.e9; const Pose& p=g.Player(); for(int i=Wild::Eerste[v]+from;i<Wild::Eerste[v+1];i++) { const auto& w=g.dieren.wild->alle[size_t(i)]; if(w.is) best=std::min(best,std::hypot(w.x-p.x,w.y-p.y)); } return best; }
bool Roomy(const Game& g,double x,double y,double r) { if(!wildernis::Droog(g,x,y)) return false; for(double q=r*.33;q<=r;q+=r*.33) for(int k=0;k<8;k++) if(!wildernis::Droog(g,x+q*std::cos(k*.785),y+q*std::sin(k*.785))) return false; return true; }
}
int main()
{
    const char* e=std::getenv("KUDDE_WHO"); const int only=e?std::atoi(e):-1; luid=std::getenv("KUDDE_TRACE")!=nullptr;
    for(int v=4;v<Wild::Volken;v++) {
        if(only>=0 && v!=only) continue;
        const bool water=v==int(Volk::Krokodil) || v==int(Volk::Eend) || v==int(Volk::Flamingo) || v==int(Volk::Olifant); Rnd dice{unsigned(7+v)}; o=Oog{}; auto gp=std::make_unique<Game>(); Game& g=*gp; g.Restart(); g.weather.hour=11.; g.dieren.kent=0; Tick(g,{},v);
        int done=0,came=0,stroked=0,fun=0,more=0; double first=0.; auto& W=*g.dieren.wild;
        for(int tries=0;tries<200000 && done<4;tries++) {
            const double x=-3400.+6800.*dice(),y=-3400.+6800.*dice(); double hx=x,hy=y;
            if(v==int(Volk::Flamingo)) { const double q=wildernis::Diep(g,x,y); if(q<.15 || q>.5) continue; bool found=false; for(int k=0;k<8 && !found;k++) { hx=x+15.*std::cos(k*.785); hy=y+15.*std::sin(k*.785); found=wildernis::Droog(g,hx,hy); } if(!found) continue; }
            else if(v==int(Volk::Zeehond)) { if(!W.Land(g,v,x,y) || !Roomy(g,x,y,2.)) continue; bool found=false; for(int k=0;k<16 && !found;k++) { hx=x+11.*std::cos(k*.393); hy=y+11.*std::sin(k*.393); found=wildernis::Droog(g,hx,hy); } if(!found) continue; }
            else { if(!Roomy(g,x,y,v==int(Volk::Zebra)?24.:9.) || Snowfield(x,y,Terrain(x,y))>.2) continue; if(water) { bool wet=false; for(int k=0;k<8;k++) wet|=wildernis::Diep(g,x+20.*std::cos(k*.785),y+20.*std::sin(k*.785))>.8; if(!wet) continue; } const double q=dice()*6.28; hx=x+(v==int(Volk::Stokstaart)?8.:15.)*std::cos(q); hy=y+(v==int(Volk::Stokstaart)?8.:15.)*std::sin(q); if(!wildernis::Droog(g,hx,hy)) continue; }
            for(int k=0;k<Wild::Volken;k++) W.Weg(k);
            Put(g,hx,hy); if(!W.Zet(g,g.dieren,v,x,y)) continue;
            for(int k=0;k<Wild::Volken;k++) if(k!=v) W.troepen[size_t(k)].rust=1.e9;
            ++done; g.weather.hour=11.; for(bool& q:o.on) q=false; Control c; const auto member=[&](int k) -> Wild::Wezen& { return W.alle[size_t(Wild::Eerste[v]+k)]; };
            const double ring=v==int(Volk::Giraf) || v==int(Volk::Olifant)?4.:v==int(Volk::Flamingo)?99.:v==int(Volk::Krokodil)?3.2:2.4; double t=0.; for(;t<60. && Near(g,v)>ring;t+=F) Tick(g,c,v);
            const bool here=Near(g,v)<=ring; came+=here; first+=here?t:0.; if(luid) std::printf("  %s at %.0f %.0f: %s after %.0f s\n",Wild::Naam(v),x,y,here?"with him":"stayed away",t); if(luid && !here) { const Pose& p=g.Player(); const auto& q=W.troepen[size_t(v)]; std::printf("    put at %.1f %.1f, he is at %.1f %.1f %.1f (ground %.1f); family %d home %.1f %.1f goes round %.1f %.1f\n",hx,hy,p.x,p.y,p.z,Terrain(p.x,p.y),q.is,q.hx,q.hy,q.x,q.y); for(int k=0;k<Wild::Eerste[v+1]-Wild::Eerste[v];k++) { const auto& w=member(k); std::printf("      %d at %.1f %.1f %.1f, goes %d stuck %.1f wants %.1f %.1f\n",k,w.x,w.y,w.z,w.gaat,w.lag,w.gx,w.gy); } }
            const int douche=o.douche,hap=o.hap; double special=0.; bool good=false;
            for(double u=0.;u<24.;u+=F) {
                Tick(g,c,v); const Pose& p=g.Player();
                if(v==int(Volk::Giraf)) for(int k=0;k<2;k++) if(member(k).is) { const dino::V3 m=member(k).body.Mouth(); good|=std::hypot(std::hypot(m.x-p.x,m.y-p.y),m.z-p.z-1.2)<.95; }
                if(v==int(Volk::Eend)) good|=member(0).is && std::hypot(member(0).x-p.x,member(0).y-p.y)<.4;
                if(v==int(Volk::Stokstaart) || v==int(Volk::Aap)) { int up=0; for(int k=0;k<Wild::Eerste[v+1]-Wild::Eerste[v];k++) up+=member(k).is && std::hypot(member(k).x-p.x,member(k).y-p.y)<3.4; special=std::max(special,double(up)); }
            }
            if(v==int(Volk::Olifant)) good=o.douche>douche; if(v==int(Volk::Krokodil)) good=o.hap>hap || member(0).feel.open>.1; (void)hap;
            // He strokes whoever is close.
            if(v!=int(Volk::Flamingo)) { bool got=false; for(int n=0;n<700 && !got;n++) { int who=-1; if(g.dieren.Near(g,&who)==Dieren::Offer::Stroke && who>=Dieren::Wilde) { Control u; u.use=true; Tick(g,u,v); got=g.dieren.petting>0.; } else { Pose& p=g.fleet[Foot]; double best=9.; const Wild::Wezen* w=nullptr; for(int i=Wild::Eerste[v];i<Wild::Eerste[v+1];i++) { const auto& q=W.alle[size_t(i)]; const double d=std::hypot(q.x-p.x,q.y-p.y); if(q.is && q.deep<.1 && d<best) { best=d; w=&q; } } if(w && best>.9) { p.yaw=std::atan2(w->y-p.y,w->x-p.x); p.x+=.03*std::cos(p.yaw); p.y+=.03*std::sin(p.yaw); } Tick(g,c,v); } }
                stroked+=got && Wild::Kent(g.dieren,v); for(int n=0;n<90;n++) Tick(g,c,v); }
            switch(Volk(v)) {
            case Volk::Zebra: case Volk::Rendier: case Volk::Wildpaard: {
                // He runs off fast, and they run beside him.
                Pose& p=g.fleet[Foot]; int along=0,n=0; const double way=std::atan2(y-p.y,x-p.x); for(double u=0.;u<5.;u+=F) { p.yaw=way; p.x+=std::cos(way)*7.*F; p.y+=std::sin(way)*7.*F; p.z=g.Floor(p.x,p.y,p.z+1.); p.speed=7.; Tick(g,c,v); if(u>3.) { ++n; int k0=0; for(int k=0;k<4;k++) k0+=member(k).is && member(k).speed>4. && std::hypot(member(k).x-p.x,member(k).y-p.y)<34.; along+=k0>=2; } }
                good=along*2>n; p.speed=0.; for(double u=0.;u<4.;u+=F) { Tick(g,c,v); more+=member(0).feel.rise>.5; } break; }
            case Volk::Stokstaart: { special=special>=4.; g.dieren.Horn(g,g.Player().x,g.Player().y); int down=0; for(double u=0.;u<5.;u+=F) { Tick(g,c,v); int k0=0; for(int k=0;k<7;k++) k0+=member(k).is && member(k).deep>.5; down=std::max(down,k0); } int up=0; for(double u=0.;u<9.;u+=F) { Tick(g,c,v); int k0=0; for(int k=0;k<7;k++) k0+=member(k).is && member(k).deep<.1; if(u>3.) up=std::max(up,k0); } good=special>0. && down>=4 && up>=5; if(luid) std::printf("    round him %d, down their holes %d, up again %d\n",int(special),down,up); break; }
            case Volk::Konijn: { g.weather.hour=23.5; int ringed=0; Put(g,hx,hy); for(double u=0.;u<26.;u+=F) { Tick(g,c,v); g.weather.hour=23.5; if(u>16.) { int k0=0; for(int k=0;k<6;k++) { const double d=std::hypot(member(k).x-g.Player().x,member(k).y-g.Player().y); k0+=member(k).is && d>1. && d<4. && member(k).speed>.3; } ringed=std::max(ringed,k0); } } good=ringed>=4; if(luid) std::printf("    dance round him: %d\n",ringed); g.weather.hour=11.; break; }
            case Volk::Aap: {
                Control j; j.jump=true; Tick(g,j,v); int up=0; for(int n=0;n<60;n++) { Tick(g,c,v); int k0=0; for(int k=0;k<5;k++) k0+=member(k).air; up=std::max(up,k0); }
                // His car stands beside him, he gets in, waits, drives off, and gets out.
                Pose at=g.fleet[Foot]; int car=0; for(int q=1;q<VehicleCount && !car;q++) if(g.KindOf(Vehicle(q))==Kind::Car) car=q; g.fleet[car]=at; g.fleet[car].speed=0.; g.SetActiveForTest(Vehicle(car)); int on=0; for(double u=0.;u<14.;u+=F) { Tick(g,c,v); int k0=0; for(int k=0;k<5;k++) k0+=member(k).mee; on=std::max(on,k0); }
                Control go; go.go=.35; int ride=0; for(double u=0.;u<3.;u+=F) { Tick(g,go,v); int k0=0; for(int k=0;k<5;k++) k0+=member(k).mee && std::hypot(member(k).x-g.Player().x,member(k).y-g.Player().y)<3.; ride=std::max(ride,k0); }
                at=g.Player(); Put(g,at.x+2.,at.y); for(double u=0.;u<2.;u+=F) Tick(g,c,v); int off=0; for(int k=0;k<5;k++) off+=member(k).mee; good=up>=2 && on>=1 && ride>=1 && off==0; if(luid) std::printf("    jump along %d, near him %.0f, on the roof %d, riding %d, still on %d\n",up,special,on,ride,off); break; }
            case Volk::Leeuw: good=Near(g,v,2)<4.; break;
            case Volk::Zeehond: {
                // The ball: he stands beside them, and it comes to him and goes back. Then he runs at them, and they flop into the sea; and later they lie there again.
                const auto& B=W.bal; for(double u=0.;u<40. && B.kopbal<3;u+=F) { Pose& p=g.fleet[Foot]; const auto& w=member(0).is && !member(0).swims?member(0):member(1); const double d=std::hypot(w.x-p.x,w.y-p.y); if(d>4.5 && w.is) { p.x+=(w.x-p.x)/d*1.3*F; p.y+=(w.y-p.y)/d*1.3*F; p.z=g.Floor(p.x,p.y,p.z+1.); p.speed=1.3; } else p.speed=0.; Tick(g,c,v); }
                const int hoofd=B.kopbal; auto& q=W.troepen[size_t(v)]; q.vertrouwen=0.; Pose& p=g.fleet[Foot]; int nat=0,droog=0,uit=0; for(double u=0.;u<16.;u+=F) { if(u<1.6) { const double way=std::atan2(q.wy-p.y,q.wx-p.x); p.x+=std::cos(way)*5.5*F; p.y+=std::sin(way)*5.5*F; p.z=std::max(.2,g.Floor(p.x,p.y,p.z+1.)); p.speed=5.5; } else p.speed=0.; q.vertrouwen=std::min(q.vertrouwen,u<2.?0.:1.); Tick(g,c,v); int k0=0,k1=0; for(int k=0;k<6;k++) { k0+=member(k).swims; k1+=member(k).swims && member(k).pitch>.8; } nat=std::max(nat,k0); uit=std::max(uit,k1); }
                if(luid) for(int k=0;k<6;k++) { const auto& w=member(k); std::printf("      %d: swims %d, %.1f m from the water place, %.1f m from its bed, z %.2f, floor %.2f, water %.2f, speed %.2f, goes %d stuck %.1f, weg %.1f\n",k,w.swims,std::hypot(w.x-q.nx,w.y-q.ny),std::hypot(w.x-q.hx,w.y-q.hy),w.z,g.Floor(w.x,w.y,w.z+1.),g.Water(w.x,w.y,w.z+.5),w.speed,w.gaat,w.lag,q.weg); } if(luid) std::printf("      the ball: there %d, headed %d, %.1f m from the first one\n",B.is,B.kopbal,std::hypot(B.x-member(0).x,B.y-member(0).y));
                for(double u=0.;u<36.;u+=F) Tick(g,c,v); int leden=0; for(int k=0;k<6;k++) { leden+=member(k).is; droog+=member(k).is && !member(k).swims; }
                good=hoofd>=2 && nat>=leden-1 && uit>=2 && droog>=leden-1; if(luid) std::printf("    ball on his head %d times, %d of %d in the sea, %d heads up at once, %d back on land, water %d\n",hoofd,nat,leden,uit,droog,q.nat); break; }
            case Volk::Bruin: { g.dieren.Horn(g,g.Player().x,g.Player().y); for(double u=0.;u<2.;u+=F) { Tick(g,c,v); good|=member(0).feel.rise>.5; } break; }
            case Volk::Flamingo: { Pose& p=g.fleet[Foot]; W.troepen[size_t(v)].vertrouwen=0.; const bool other=W.troepen[size_t(v)].nat; int up=0; for(double u=0.;u<22.;u+=F) { const auto& b0=member(0); if(u<9. && !up && std::hypot(b0.x-p.x,b0.y-p.y)>4.) { const double way=std::atan2(b0.y-p.y,b0.x-p.x); p.x+=std::cos(way)*5.*F; p.y+=std::sin(way)*5.*F; p.speed=5.5; p.z=g.Floor(p.x,p.y,p.z+1.); } Tick(g,c,v); int k0=0; for(int k=0;k<8;k++) k0+=member(k).vliegt; up=std::max(up,k0); } int left=0; for(int k=0;k<8;k++) left+=member(k).vliegt; good=!other || (up>=5 && left==0); more+=other; if(luid) std::printf("    another shallow %d, on the wing %d, still flying %d\n",other,up,left); break; }
            default: break;
            }
            fun+=good; if(luid) std::printf("    its own thing: %s\n",good?"yes":"NO");
            if(luid && !good) { const Pose& p=g.Player(); const Wild::Troep& q=W.troepen[size_t(v)]; std::printf("    family %d trust %.2f fright %.1f night %.2f quiet %.1f\n",q.is,q.vertrouwen,q.schrik,g.dieren.Nacht(),g.dieren.Hem().quiet); for(int k=0;k<Wild::Eerste[v+1]-Wild::Eerste[v];k++) { const auto& w=member(k); const dino::V3 m=w.body.Mouth(); std::printf("      %d is %d away %.1f speed %.2f deep %.2f turn %d wait %.1f, mouth %.2f from his hand at %.2f\n",k,w.is,std::hypot(w.x-p.x,w.y-p.y),w.speed,w.deep,w.beurt,w.wait,std::hypot(m.x-p.x,m.y-p.y),m.z-p.z); } }
        }
        const std::string n=Wild::Naam(v); std::printf("%-13s %d places: %d come (after %.0f s), %d stroked, %d do their own thing (%d); fastest %.1f m/s, turns %.1f rad/s, in a wall %.2f%%\n",n.c_str(),done,came,came?first/came:0.,stroked,fun,more,o.hop,o.spin,100.*o.wall/std::max(1.,o.time));
        Must(done>=3,n+" find a place"); Must(came*4>=done*3,n+" come to him"); if(v!=int(Volk::Flamingo)) Must(stroked*2>=done,n+" let him stroke them"); Must(fun*4>=done*3,n+" do what they are for"); Must(o.hop<20.,n+" do not leap"); Must(o.spin<16.,n+" do not twist"); Must(o.wall<.01*o.time,n+" keep out of the walls");
    }
    // Streams and tarns on the land. Nobody lives in one; and whoever falls into it swims on top of it, and is out again in a moment.
    if(only<0 || only==99) {
        auto gp=std::make_unique<Game>(); Game& g=*gp; g.Restart(); g.weather.hour=11.; g.dieren.kent=0; Tick(g,{},0); auto& W=*g.dieren.wild; int homes=0,wet=0;
        const auto deep=[&](double x,double y) { const double z=Terrain(x,y); if(z<.35) return 0.; const Basin* p=g.Pool(x,y,z+.12); return p?p->level-z:0.; };
        for(int v=0;v<Wild::Volken;v++) {
            if(v==int(Volk::Otter) || v==int(Volk::Flamingo)) continue;
            const double cel=wildernis::Kaarten[v].cel; const int I=int(world::HalfX/cel)+1,J=int(world::HalfY/cel)+1;
            for(int i=-I;i<=I;i++) for(int j=-J;j<=J;j++) if(double x=0.,y=0.;W.Woont(g,v,i,j,x,y)) { ++homes; if(const double q=deep(x,y);q>.15) { ++wet; std::printf("  %s live %.1f m under water at %.0f %.0f\n",Wild::Naam(v),q,x,y); } }
        }
        std::printf("homes: %d, %d of them in the water\n",homes,wet); Must(wet==0,"nobody lives in a stream");
        // The fields of the cows, the sheep and the horses, and the crates with apples.
        int nat=0; for(const auto& f:Herds::Fields()) { double most=0.; for(int r=0;r<=24;r+=2) for(int k=0;k<24;k++) most=std::max(most,deep(f.x+r*std::cos(k*.2618),f.y+r*std::sin(k*.2618))); if(most>.15) { ++nat; std::printf("  a field at %.0f %.0f has %.1f m of water in it\n",f.x,f.y,most); } }
        std::printf("fields: %d, %d of them with water\n",int(Herds::Fields().size()),nat); Must(nat==0,"no field has a stream in it"); Must(Herds::Fields().size()>=24,"there are enough fields");
        W.Bouw(g); int crates=0,wetCrates=0; for(size_t i=0;i<Dieren::Kratten().size() && i<W.kratGoed.size();i++) if(W.kratGoed[i]) { ++crates; const auto& k=Dieren::Kratten()[i]; wetCrates+=deep(k.x,k.y)>.15; }
        std::printf("crates: %d of %d stand, %d in water\n",crates,int(Dieren::Kratten().size()),wetCrates); Must(wetCrates==0,"no crate stands in the water");
        Rnd dice{77u}; int places=0,out=0,runs=0; double under=0.,slow=0.;
        for(int tries=0;tries<400000 && places<6;tries++) {
            const double x=-3400.+6800.*dice(),y=-3400.+6800.*dice(); if(const double q=deep(x,y);q<.8 || q>2.2) continue;
            double hx=0.,hy=0.; bool found=false; for(int k=0;k<24 && !found;k++) { hx=x+(9.+k%3*4.)*std::cos(k*.785); hy=y+(9.+k%3*4.)*std::sin(k*.785); found=Roomy(g,hx,hy,3.); } if(!found) continue;
            ++places;
            for(const int v:{int(Volk::Vos),int(Volk::Konijn),int(Volk::Hert),int(Volk::Leeuw)}) {
                for(int k=0;k<Wild::Volken;k++) W.Weg(k);
                Put(g,hx,hy); if(!W.Zet(g,g.dieren,v,hx,hy)) continue;
                for(int k=0;k<Wild::Volken;k++) if(k!=v) W.troepen[size_t(k)].rust=1.e9;
                ++runs; for(bool& q:o.on) q=false;
                auto& w=W.alle[size_t(Wild::Eerste[v])]; w.x=x; w.y=y; w.z=Terrain(x,y); w.air=false; double dry=-1.,below=0.;
                for(double t=0.;t<25. && dry<0.;t+=F) { Tick(g,{},v); const double q=deep(w.x,w.y); if(t>1.5 && q>0. && Terrain(w.x,w.y)+q>w.z+w.scale*w.body.high) below+=F; if(t>.5 && q<.15) dry=t; }
                under=std::max(under,below); out+=dry>=0.; slow=std::max(slow,dry); if(luid || dry<0. || below>.5) std::printf("  %s in %.1f m at %.0f %.0f: out after %.1f s, under water for %.1f s\n",Wild::Naam(v),deep(x,y),x,y,dry,below);
            }
        }
        std::printf("fell into a stream %d times at %d places: %d got out (at most after %.0f s), longest under water %.1f s\n",runs,places,out,slow,under);
        Must(places>=4,"there are streams to fall into"); Must(out>=runs-1,"whoever falls into a stream gets out of it"); Must(under<.6,"nobody walks over the bottom of a stream");
    }
    std::printf(poor?"ISLAND_KUDDE_FAIL %d\n":"ISLAND_KUDDE_PASS\n",poor); return poor?1:0;
}
