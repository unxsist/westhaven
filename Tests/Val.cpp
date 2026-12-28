// He falls and whistles, and the dragon catches him (IslandDieren.cpp, Vang); the elephant lifts him up with her trunk; and the starlings of the evening.
#include "IslandSim.h"
#include "IslandDierenView.h"
#include "IslandDierenWild.h"
#include "IslandSites.h"
#include "IslandCityPlaces.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <string>
#define main ChildMain
#include "Child.cpp"
#undef main
using Wild=Dieren::Wild;
static int slecht=0; static void Goed(bool good,const std::string& what) { if(!good) { ++slecht; std::printf("FAIL %s\n",what.c_str()); } }
int main()
{
    constexpr double F=1./60.; const bool loud=std::getenv("VAL_TRACE")!=nullptr; auto gp=std::make_unique<Game>(); Game& g=*gp; Load(g,"Tests/World.txt"); g.Restart(); Control none; g.weather.hour=12.; auto& d=g.dieren; g.Step(none,F);
    const char* env=std::getenv("VAL_DEEL"); const int deel=env?std::atoi(env):0;
    // ---- Falling.
    if(!deel || deel==1) {
    struct Sprong { double x,y,up,v; bool chute; }; static const Sprong Wat[]={{-400.,60.,420.,12.,false},{-300.,260.,160.,14.,false},{60.,-90.,95.,6.,true},{-900.,900.,60.,4.,true},{300.,300.,700.,16.,false},{-200.,1000.,35.,3.,true}};
    int caught=0,n=0; double leap=0.,whip=0.,took=0.; for(const auto& w:Wat) {
        g.SetActiveForTest(Foot); Pose& p=g.fleet[Foot]; p.x=w.x; p.y=w.y; p.z=std::max(0.,Terrain(w.x,w.y))+w.up; p.yaw=.8*n; p.speed=w.v; p.vz=w.chute?-5.:-30.; g.airborne=true; g.skydive=!w.chute; g.chute=w.chute; g.swim=false; d.last=n%2?Dieren::Draak:-1; ++n;
        for(int k=0;k<20;k++) g.Step(none,F);
        Control c; c.whistle=true; g.Step(c,F); const bool comes=d.Vangt(); double t=0.,lx=p.x,ly=p.y,lz=p.z; DierenView v; v.x=p.x-6.*std::cos(p.yaw); v.y=p.y-6.*std::sin(p.yaw); v.z=p.z+2.; v.yaw=p.yaw; bool first=true; double cy=v.yaw,far=0.,high=1.e9;
        for(;t<9.;t+=F) {
            g.Step(none,F); d.Show(g,F); const auto s=d.Sits(); const auto& b=d.Onder(); if(d.Busy()) { v.Step(g,d,0.,0.,F,first); const double turn=std::abs(std::remainder(v.yaw-cy,6.2831853))/F*57.3; if(!first) whip=std::max(whip,turn); cy=v.yaw; first=false; }
            const double step=std::hypot(std::hypot(p.x-lx,p.y-ly),p.z-lz); if(t>.05) leap=std::max(leap,step-std::max(b.speed,40.)*F); if(loud && int(t*60.)%12==0 && t<3.) std::printf("    %.1f s he %.1f %.1f %.1f, it %.1f %.1f %.1f yaw %.2f v %.1f, picture %.1f %.1f %.1f\n",t,s.x,s.y,s.z,b.x,b.y,b.z,b.yaw,b.speed,v.x,v.y,v.z); lx=p.x; ly=p.y; lz=p.z; far=std::max(far,step); high=std::min(high,p.z-std::max(0.,Terrain(p.x,p.y)));
            if(d.Rides() && took==0.) took=t;
        }
        const bool on=d.Rides() && d.Onder().air; caught+=on; std::printf("  from %.0f m: %s, %s, lowest %.1f m over the land\n",w.up,comes?"it comes":"nobody comes",on?"he flies":"he does not fly",high); Goed(!comes || on,"whoever is caught flies on"); Goed(!comes || high>1.5,"he is caught before the ground"); if(d.Busy()) d.Drop(g); for(int k=0;k<30;k++) g.Step(none,F);
    }
    std::printf("caught %d of %d, after %.1f s; biggest leap %.2f m a picture, the view turns %.0f deg/s\n",caught,n,took,leap,whip); Goed(caught>=5,"the dragon catches him"); Goed(leap<.8,"he does not leap when he is caught"); Goed(whip<130.,"the view stays calm when he is caught");
    }
    // ---- On her trunk.
    if(!deel || deel==2) {
        const auto& b=d.all[size_t(Dieren::Olifant)]; const auto& a=Dieren::Van(Dieren::Olifant); Pose& p=g.fleet[Foot]; int good=0; double most=0.,rise=0.,off=0.;
        for(int k=0;k<4;k++) {
            g.SetActiveForTest(Foot); const double way=b.yaw+(k==0?0.:k==1?1.2:k==2?-1.6:2.6),r=(k==0?a.front:a.half)*b.scale+1.4; p.x=b.x+r*std::cos(way); p.y=b.y+r*std::sin(way); p.z=g.Floor(p.x,p.y,b.z+1.); p.speed=p.vz=0.; g.airborne=false; for(int q=0;q<20;q++) g.Step(none,F);
            Control c; c.use=true; for(int q=0;q<60 && !d.Busy();q++) { int near=-1; if(d.Near(g,&near)!=Dieren::Offer::Nothing && near==Dieren::Olifant) g.Step(c,F); else g.Step(none,F); d.Show(g,F); }
            if(!d.Busy()) { std::printf("  trunk %d: she does not offer\n",k); continue; }
            double t=0.; auto s=d.Sits(); while(d.Busy() && !d.Rides() && t<7.) { g.Step(none,F); d.Show(g,F); const auto q=d.Sits(); const double step=std::hypot(std::hypot(q.x-s.x,q.y-s.y),q.z-s.z); if(step>most) most=step; const dino::V3 m=b.body.Mouth(); if(d.stap==Dieren::Stap::Sprong) { rise=std::max(rise,q.z-b.z); if(d.since>1. && d.since<2.) off=std::max(off,std::hypot(std::hypot(q.x-m.x,q.y-m.y),q.z-m.z)); if(loud && int(t*60.)%10==0) std::printf("    %.1f s he %.2f %.2f %.2f trunk %.2f %.2f %.2f wants %.2f %.2f %.2f\n",d.since,q.x-b.x,q.y-b.y,q.z-b.z,m.x-b.x,m.y-b.y,m.z-b.z,b.at.to.x-b.x,b.at.to.y-b.y,b.at.to.z-b.z); } s=q; t+=F; }
            good+=d.Rides(); std::printf("  trunk %d: he sits after %.1f s\n",k,t); d.Drop(g); for(int q=0;q<60;q++) { g.Step(none,F); d.Show(g,F); }
        }
        std::printf("elephant: %d of 4 times up, biggest step %.2f m a picture, highest %.1f m, at most %.2f m from her trunk\n",good,most,rise,off); Goed(good==4,"the elephant lifts him up"); Goed(most<.16,"he does not jump on her trunk"); Goed(rise>2.6,"over her head"); 
    }
    // ---- The starlings.
    if(!deel || deel==3) {
        Pose& p=g.fleet[Foot]; g.SetActiveForTest(Foot); double pulse=0.; int seen=0; g.weather.Set(Climate::Sunny,18.); auto& z=d.wild->zwerm; dino::V3 was[40]; bool have=false; double from=-1.,to=-1.; for(double t=0.;t<240.;t+=F*2.) { g.weather.hour=17.+t/60.; g.Step(none,F*2.); d.Show(g,F*2.); if(z.Hoeveel()) { ++seen; if(from<0.) from=g.weather.hour; to=g.weather.hour; for(int i=0;i<40;i++) { dino::V3 at,way; double flap; z.Vogel(i*8,at,way,flap); if(have) pulse=std::max(pulse,std::hypot(std::hypot(at.x-was[i].x,at.y-was[i].y),at.z-was[i].z)/F/2.); was[i]=at; } have=true; } else have=false; if(z.Hoeveel()) Goed(std::hypot(z.mid.x-p.x,z.mid.y-p.y)<700.,"the starlings are near him"); }
        std::printf("starlings: from %.1f to %.1f o'clock, %d pictures, fastest %.0f m/s\n",from,to,seen,pulse); Goed(seen>300,"the starlings come at dusk"); Goed(pulse<75.,"no starling jumps");
    }
    // ---- On the back of the wild ones: once they know him; their family comes along, and afterwards it is one of them again.
    if(!deel || deel==4) {
        double wx=Dieren::WeiX,wy=Dieren::WeiY; Dieren::WeiPlek(wx,wy); auto& W=*d.wild; double most=0.,high=0.; int fine=0,wild=0;
        for(int v=0;v<Wild::Volken;v++) {
            if(Wild::Rijdbaar(v)<0) continue;
            ++wild; g.SetActiveForTest(Foot); Pose& p=g.fleet[Foot]; g.weather.hour=11.; for(int k=0;k<Wild::Volken;k++) { W.Weg(k); W.troepen[size_t(k)].rust=1.e9; }
            for(auto& b:d.all) if(Dieren::Er(int(b.soort)) && int(b.soort)!=Dieren::Klein && Dieren::Van(int(b.soort)).waar!=Dieren::Waar::Zee) { b.x=wx-400.; b.y=wy-400.; b.what=Dieren::Doet::Slaapt; b.wait=900.; }
            p.x=wx; p.y=wy+18.; p.z=g.Floor(p.x,p.y,Terrain(p.x,p.y)+1.); p.speed=p.vz=0.; g.airborne=false; d.kent=0; W.kent2=0; if(!W.Zet(g,d,v,wx,wy+30.)) { std::printf("  %s: no place\n",Wild::Naam(v)); continue; } W.troepen[size_t(v)].vertrouwen=1.;
            // He strokes the biggest one, and then he may on its back.
            int first=Wild::Eerste[v]; const auto beside=[&]() { const auto& w=W.alle[size_t(first)]; const double side=.9*w.scale+(v==int(Wild::Volk::Giraf)?.4:0.); p.x=w.x-side*std::sin(w.yaw); p.y=w.y+side*std::cos(w.yaw); p.z=g.Floor(p.x,p.y,w.z+1.); p.speed=0.; };
            bool stroked=false,on=false; for(int k=0;k<900 && !on;k++) { Control c; if(k%30==0) { if(!d.Busy() && d.petting<=0.) beside(); int who=-1; const auto o=d.Near(g,&who); if(o==Dieren::Offer::Stroke && who==Dieren::Wilde+first) { c.use=true; stroked=true; } if(o==Dieren::Offer::Mount && who>=Dieren::Wilde+first && who<Dieren::Wilde+Wild::Eerste[v+1]) { Goed(stroked,"he strokes it first"); c.use=true; } if(loud) std::printf("      %s: offer %d of %d (first %d), it is %.1f m away, stroke %.1f, in the air %d deep %.2f\n",Wild::Naam(v),int(o),who-Dieren::Wilde,first,std::hypot(W.alle[size_t(first)].x-p.x,W.alle[size_t(first)].y-p.y),W.alle[size_t(first)].stroke,W.alle[size_t(first)].air,W.alle[size_t(first)].deep); } g.Step(c,F); d.Show(g,F); on=d.Rides(); }
            if(!on) { std::printf("  %s: he cannot get on (stroked %d)\n",Wild::Naam(v),stroked); Goed(false,std::string(Wild::Naam(v))+" let him on their back"); if(d.Busy()) d.Drop(g); continue; }
            const int wie=W.leen; const auto& w=W.alle[size_t(std::max(0,wie))]; auto s=d.Sits(); double far=0.,near=1.e9,up=0.,lang=0.; int along=0,n0=0; const double x0=s.x,y0=s.y; for(double t=0.;t<16.;t+=F) { Control c; c.go=t<13.?1.:0.; c.brake=t>13.?1.:0.; c.boost=t>5.; c.steer=std::fmod(t,5.)<1.2?1.:0.; { const auto droog=[&](double e) { const Dieren::Dier& o=d.Onder(); for(double r:{8.,16.,28.}) if(Terrain(o.x+r*std::cos(o.yaw+e),o.y+r*std::sin(o.yaw+e))<1.2) return false; return true; }; if(!droog(c.steer*.4)) for(double e:{0.,.6,-.6,1.2,-1.2,2.,-2.,3.}) if(droog(e)) { c.steer=std::clamp(e*2.,-1.,1.); break; } } c.jump=std::fmod(t,3.)>2.9 && std::fmod(t+F,3.)<.1; g.Step(c,F); d.Show(g,F); const auto q=d.Sits(); most=std::max(most,std::hypot(std::hypot(q.x-s.x,q.y-s.y),q.z-s.z)); lang+=std::hypot(q.x-s.x,q.y-s.y); s=q; far=std::max(far,std::hypot(s.x-x0,s.y-y0)); up=std::max(up,d.Onder().z-g.Floor(s.x,s.y,d.Onder().z)); if(loud && int(t*60.)%60==0) { std::printf("        %4.0f s he at %.0f %.0f %.1f, %.1f m/s:",t,s.x,s.y,s.z,d.Onder().speed); for(int i=first;i<Wild::Eerste[v+1];i++) { const auto& o=W.alle[size_t(i)]; if(o.is && i!=wie) std::printf("  %.0f m %.1f/s lost %.1f%s%s",std::hypot(o.x-s.x,o.y-s.y),o.speed,o.kwijt,o.gaat?"":" stands",o.air?" air":""); } std::printf("\n"); } if(t>4.) { for(int i=first;i<Wild::Eerste[v+1];i++) { const auto& o=W.alle[size_t(i)]; if(!o.is || i==wie) continue; ++n0; along+=std::hypot(o.x-s.x,o.y-s.y)<26.; } } }
            const double bx=d.Onder().x,by=d.Onder().y; double t=0.; while(d.Busy() && t<9.) { Control c; c.brake=d.Onder().speed>.3?1.:0.; c.use=!(int(t*60.)%40) && std::abs(d.Pace())<2.; g.Step(c,F); d.Show(g,F); t+=F; if(std::getenv("VAL_AF") && !(int(t*60.)%20)) { const auto& o=d.Onder(); std::printf("        %.2f stap %d since %.2f pace %.2f air %d z %.2f floor %.2f offer %d use %d\n",t,int(d.stap),d.since,d.Pace(),o.air,o.z,g.Floor(o.x,o.y,o.z+1.),int(d.Near(g)),c.use); } } const bool off=!d.Busy(); near=std::hypot(w.x-bx,w.y-by); for(int k=0;k<120;k++) { g.Step(none,F); d.Show(g,F); }
            const bool good=off && W.leen<0 && w.is && near<9. && (far>25. || lang>60.); fine+=good;                  // between the water it may be a round
            high=std::max(high,v==int(Wild::Volk::Rendier)?up:0.); std::printf("  %-12s %3.0f m on its back (%.0f m away), %3.0f%% of its family beside him, highest %.1f m; off %d, again one of them %d, %.1f m from there\n",Wild::Naam(v),lang,far,100.*along/std::max(1,n0),up,off,w.is && W.leen<0,near); Goed(good,std::string("a ride on the ")+Wild::Naam(v)); Goed(along*2>n0,std::string("the family comes along: ")+Wild::Naam(v));
        }
        std::printf("caught none: %d of %d wild ones carried him; biggest step %.2f m a picture, the reindeer flew %.1f m high\n",fine,wild,most,high); Goed(most<1.1,"nobody jumps under him"); Goed(high>5.,"the reindeer flies");
    }
    // ---- The parade: he calls from her back, and whoever knows him falls in behind, through the city.
    if(!deel || deel==5) {
        const int who=Dieren::Drie; auto& W=*d.wild; d.kent=~0u>>(32-Dieren::Vast); d.uit=false; d.Settle(g); g.weather.hour=11.; for(int k=0;k<60;k++) { g.Step(none,F); d.Show(g,F); }
        const auto& b=d.all[size_t(who)]; Pose& p=g.fleet[Foot]; g.SetActiveForTest(Foot); const double side=Dieren::Van(who).half*b.scale+1.2; p.x=b.x-side*std::sin(b.yaw); p.y=b.y+side*std::cos(b.yaw); p.z=g.Floor(p.x,p.y,b.z+1.); p.speed=p.vz=0.; g.airborne=false;
        for(int k=0;k<400 && !d.Rides();k++) { int near=-1; Control c; c.use=k%30==0 && !d.Busy() && d.Near(g,&near)==Dieren::Offer::Mount && near==who; g.Step(c,F); d.Show(g,F); } Goed(d.Rides(),"he sits on the triceratops");
        static constexpr double Weg[][2]={{-640.,640.},{-560.,560.},{-420.,420.},{-300.,300.},{-180.,240.},{-60.,180.},{60.,60.},{120.,-90.}}; auto kijkt=std::make_unique<Game>(); Load(*kijkt,"Tests/World.txt"); kijkt->Restart(); kijkt->weather.hour=11.; kijkt->dieren.kent=0; kijkt->SetActiveForTest(Foot); kijkt->Step(none,F); int zag=0; double ruk=0.,uit=0.,uitn=0.; std::array<dino::V3,Dieren::Count> toen; std::array<bool,Dieren::Count> er{};
        int doel=0,most=0; double leap=0.,mis=0.,missen=0.,ergst=0.,out=0.; std::array<dino::V3,Dieren::Count> was; bool have=false; std::string wie;
        for(double t=0.;t<110.;t+=F) {
            const double e=std::remainder(std::atan2(Weg[doel][1]-b.y,Weg[doel][0]-b.x)-b.yaw,6.2831853); if(std::hypot(Weg[doel][0]-b.x,Weg[doel][1]-b.y)<14. && doel<7) ++doel;
            Control c; c.go=t>5. && t<100.?1.:0.; c.boost=t>60. && t<75.; c.steer=t>5.?std::clamp(e*1.6,-1.,1.):0.; c.horn=std::fmod(t,9.)<F && t>1.; if(t>1. && t<1.+F) c.horn=true; if(t>100.) c.brake=std::abs(b.speed)>.3?1.:0.; g.Step(c,F); d.Show(g,F);
            most=std::max(most,W.lang); for(int n=0;n<W.lang;n++) { const auto& q=d.all[size_t(W.stoet[size_t(n)])]; const dino::V3 o=was[size_t(q.soort)]; const double step=std::hypot(q.x-o.x,q.y-o.y); if(have && step>leap) { leap=step; wie=Dieren::Van(int(q.soort)).name; }
                if(t>30. && t<100.) { double need=-Dieren::Van(who).rear*b.scale; for(int m=0;m<=n;m++) { const auto& r=d.all[size_t(W.stoet[size_t(m)])]; const auto& a=Dieren::Van(int(r.soort)); need+=1.3+.22*std::abs(b.speed)+(m<n?a.front-a.rear:a.front)*r.scale; } const double off=std::hypot(q.x-b.x,q.y-b.y)-need; mis+=std::max(0.,off); missen+=1.; ergst=std::max(ergst,off); out+=off>14.; } }
            // The other one looks on: he sees the same line on his own PC.
            {
                Dieren& o=kijkt->dieren; Pose& hij=kijkt->fleet[Foot]; hij.x=b.x+14.; hij.y=b.y+9.; hij.z=kijkt->Floor(hij.x,hij.y,b.z+4.); hij.speed=0.; o.vrienden.clear(); if(d.Busy()) o.vrienden.push_back({1,who,(b.joy>0.?64u:0u)|W.Stoetcode()<<8,b.x,b.y,b.z,b.yaw,b.speed,b.pitch,b.scale}); kijkt->Step(none,F); o.Show(*kijkt,F);
                int n=0; std::array<bool,Dieren::Count> nu{}; for(const auto& q:o.wild->anderen) if(q.volgt) { ++n; const size_t i=size_t(q.dier.soort); if(er[i]) ruk=std::max(ruk,std::hypot(q.dier.x-toen[i].x,q.dier.y-toen[i].y)); toen[i]={q.dier.x,q.dier.y,q.dier.z}; nu[i]=true; if(t>40. && t<100.) { uit+=std::hypot(q.dier.x-d.all[i].x,q.dier.y-d.all[i].y); uitn+=1.; } } er=nu; zag=std::max(zag,n); if(t>40. && t<95.) Goed(n==std::min(11,W.lang),"the friend sees the whole line");
            }
            for(int i=0;i<Dieren::Count;i++) was[size_t(i)]={d.all[size_t(i)].x,d.all[size_t(i)].y,d.all[size_t(i)].z}; have=true;
            if(loud && int(t*60.)%300==0) { std::printf("    %5.1f s he %.0f %.0f v %.1f, line of %d:",t,b.x,b.y,b.speed,W.lang); for(int n=0;n<W.lang;n++) { const auto& q=d.all[size_t(W.stoet[size_t(n)])]; std::printf(" %s %.0f%s",Dieren::Van(int(q.soort)).name,std::hypot(q.x-b.x,q.y-b.y),q.stuck>.5?"!":""); } std::printf("\n"); }
        }
        std::printf("the friend sees: %d of them, %.1f m from where they are here, biggest step %.2f m a picture\n",zag,uit/std::max(1.,uitn),ruk); Goed(zag==most,"the friend sees as many"); Goed(ruk<1.,"nobody jumps for the friend"); Goed(uit<7.*uitn,"the friend sees them in the same place");
        // Every order of the nine has its number and comes back.
        { unsigned seed=5u; int wrong=0; for(int n=0;n<20000;n++) { int from[9]={0,1,2,3,9,10,11,12,13}; const int many=n%10; for(int k=0;k<9;k++) { seed=seed*1664525u+1013904223u; std::swap(from[k],from[k+int((seed>>12)%unsigned(9-k))]); } auto copy=std::make_unique<Wild>(W); copy->lang=many; for(int k=0;k<many;k++) copy->stoet[size_t(k)]=from[k]; const unsigned code=copy->Stoetcode(); int back[9]{}; const int got=Wild::Stoetlijst(code,back); bool same=got==many && code<(1u<<24); for(int k=0;k<many;k++) same&=back[k]==from[k]; wrong+=!same; if(n>300) n+=60; } Goed(wrong==0,"the number of the line comes back"); }
        const int end=W.lang; double t=0.; while(d.Busy() && t<8.) { Control c; c.brake=std::abs(b.speed)>.3?1.:0.; c.use=!(int(t*60.)%40); g.Step(c,F); d.Show(g,F); t+=F; } for(int k=0;k<360;k++) { g.Step(none,F); d.Show(g,F); } int by=0; for(int i=0;i<Dieren::Vast;i++) if(i!=who && Dieren::Van(i).waar!=Dieren::Waar::Zee && i!=Dieren::Klein) by+=std::hypot(d.all[size_t(i)].x-p.x,d.all[size_t(i)].y-p.y)<30.;
        std::printf("parade: %d in the line, %d at the end, %.1f m from their place (worst %.0f, %.0f%% far behind), biggest step %.2f m a picture (%s), %d round him afterwards\n",most,end,mis/std::max(1.,missen),ergst,100.*out/std::max(1.,missen),leap,wie.c_str(),by); Goed(most>=6,"they fall in"); Goed(end*3>=most*2,"they stay in the line"); Goed(out<.15*missen,"they keep their place"); Goed(leap<1.6,"nobody jumps in the parade"); Goed(by>=3,"they stand round him afterwards");
    }
    // ---- He whistles three times: everybody who knows him comes, one after the other.
    if(!deel || deel==6) {
        static constexpr double Waar[][2]={{-60.,-90.},{-640.,600.},{120.,-60.},{-300.,300.}}; int goed=0; double leap=0.; std::string wie;
        for(const auto& w:Waar) {
            d.kent=~0u>>(32-Dieren::Vast); d.uit=false; d.Settle(g); g.weather.hour=11.; Pose& p=g.fleet[Foot]; g.SetActiveForTest(Foot); for(int k=0;k<400;k++) { const double q=k*2.4,r=1.2*std::sqrt(double(k)); p.x=w[0]+r*std::cos(q); p.y=w[1]+r*std::sin(q); if(Terrain(p.x,p.y)>1. && !g.Obstructed(p.x,p.y,Terrain(p.x,p.y)+.1,1.2,2.)) break; } p.z=g.Floor(p.x,p.y,Terrain(p.x,p.y)+1.); p.speed=p.vz=0.; g.airborne=false;
            std::array<dino::V3,Dieren::Count> was; int by=0; double t=0.,vol=0.; for(;t<30.;t+=F) { Control c; c.whistle=std::fmod(t,1.)<F && t>.9 && t<3.5; g.Step(c,F); d.Show(g,F); by=0; for(int i=0;i<Dieren::Vast;i++) { const auto& q=d.all[size_t(i)]; const double off=std::hypot(q.x-p.x,q.y-p.y); if(Dieren::Van(i).waar!=Dieren::Waar::Zee && i!=Dieren::Klein) { by+=off<24.; if(t>1. && off<60.) { const double step=std::hypot(q.x-was[size_t(i)].x,q.y-was[size_t(i)].y); if(step<40. && step>leap && std::hypot(was[size_t(i)].x-p.x,was[size_t(i)].y-p.y)<27.) { leap=step; wie=Dieren::Van(i).name; } } } was[size_t(i)]={q.x,q.y,q.z}; } if(by>=8 && vol==0.) vol=t; }
            std::printf("  whistled at %.0f %.0f: %d of 9 round him (eight after %.0f s)%s",p.x,p.y,by,vol,"\n"); goed+=by>=7; if(loud) for(int i=0;i<Dieren::Vast;i++) if(Dieren::Van(i).waar!=Dieren::Waar::Zee) { const auto& q=d.all[size_t(i)]; std::printf("      %s %.0f m, does %d, stuck %.1f\n",Dieren::Van(i).name,std::hypot(q.x-p.x,q.y-p.y),int(q.what),q.stuck); }
        }
        std::printf("three whistles: %d of 4 times everybody came; biggest step close to him %.2f m (%s)\n",goed,leap,wie.c_str()); Goed(goed>=3,"they all come"); Goed(leap<1.5,"nobody jumps before his eyes");
    }
    // ---- Football and skittles from the back of an animal: "yes, and".
    if(!deel || deel==7) {
        int spelers=0,doelpunten=0,om=0; for(int who:{int(Dieren::Drie),int(Dieren::Paard),int(Dieren::Ren)}) {
            d.kent=~0u>>(32-Dieren::Vast); d.uit=false; d.Settle(g); g.weather.hour=11.; Pose& p=g.fleet[Foot]; g.SetActiveForTest(Foot); auto& b=d.all[size_t(who)]; const auto& a=Dieren::Van(who);
            const auto erop=[&](double x,double y,double yaw) {
                g.SetActiveForTest(Foot); if(d.Busy()) d.Drop(g); b.x=x; b.y=y; b.z=Surface(x,y); b.yaw=yaw; b.speed=0.; b.what=Dieren::Doet::Volgt; b.air=b.swims=false; const double side=a.half*b.scale+1.; p.x=x-side*std::sin(yaw); p.y=y+side*std::cos(yaw); p.z=g.Floor(p.x,p.y,b.z+1.); p.speed=p.vz=0.; g.airborne=false; g.swim=false;
                for(int k=0;k<400 && !d.Rides();k++) { int near=-1; Control c; c.use=k%30==0 && !d.Busy() && d.Near(g,&near)==Dieren::Offer::Mount && near==who; g.Step(c,F); d.Show(g,F); } return d.Rides(); };
            int bal=-1; for(int i=0;i<int(g.props.size());i++) if(g.props[size_t(i)].kind==Toy::Football && g.props[size_t(i)].size>.6 && std::abs(g.props[size_t(i)].hx-PitchX)<20.) bal=i; Goed(bal>=0,"there is a ball"); if(bal<0) break; const int goals=g.goals,smashed=g.smashed;
            if(!erop(PitchX-22.,.5,0.)) { std::printf("  %s: not on its back\n",a.name); Goed(false,"he gets on"); continue; } ++spelers; double t=0.,hard=0.,ver=0.;
            for(;t<30. && g.goals==goals;t+=F) { const auto& toy=g.props[size_t(bal)]; const double e=std::remainder(std::atan2(toy.y-b.y,toy.x-b.x)-b.yaw,6.2831853); Control c; c.go=1.; c.steer=toy.x>b.x?std::clamp(e*2.,-1.,1.):0.; g.Step(c,F); d.Show(g,F); hard=std::max(hard,std::hypot(toy.vx,toy.vy)); ver=std::max(ver,toy.x-toy.hx); if(loud && int(t*60.)%60==0) std::printf("    %4.1f s it %.1f %.1f v %.1f, ball %.1f %.1f %.1f v %.1f\n",t,b.x-PitchX,b.y,b.speed,toy.x-PitchX,toy.y,toy.z,std::hypot(toy.vx,toy.vy)); }
            const int in=g.goals-goals; doelpunten+=in>0; std::printf("  %-12s %s after %.0f s, the ball went %.0f m, at most %.0f m/s\n",a.name,in?"GOAL":"no goal",t,ver,hard);
            // A row of skittles or crates.
            int rij=-1; double bx=0.,by=0.; for(int i=0;i<int(g.props.size());i++) { const auto& toy=g.props[size_t(i)]; if((toy.kind==Toy::Pin || toy.kind==Toy::Box) && toy.group>=0 && !toy.moved && std::abs(toy.z-Surface(toy.x,toy.y))<.3) { rij=toy.group; bx=toy.x; by=toy.y; break; } }
            if(rij>=0) for(int n=0;n<8;n++) { const double w=n*.785,x=bx-16.*std::cos(w),y=by-16.*std::sin(w); Pose van; van.x=x; van.y=y; van.z=Surface(x,y); bool vrij=Terrain(x,y)>1.; for(double q=0.;q<13. && vrij;q+=1.) vrij=!g.Hits(van,x+q*std::cos(w),y+q*std::sin(w),van.z+.2,1.4); if(!vrij || !erop(x,y,w)) continue; for(double u=0.;u<6.;u+=F) { Control c; c.go=1.; g.Step(c,F); d.Show(g,F); } break; }
            std::printf("  %-12s knocked over %d\n",a.name,g.smashed-smashed); om+=g.smashed>smashed; if(d.Busy()) d.Drop(g);
        }
        Goed(doelpunten>=2,"an animal scores"); Goed(om>=2,"and the skittles fall"); std::printf("football: %d of %d scored, %d knocked something over\n",doelpunten,spelers,om);
    }
    // ---- A fire, and an elephant: from her back, and when she only walks along with him.
    if(!deel || deel==8) {
        const int who=Dieren::Olifant; int uit=0,zelf=0; double lang=0.;
        for(int n=0;n<6;n++) {
            d.kent=~0u>>(32-Dieren::Vast); d.uit=false; d.Settle(g); g.weather.hour=11.; Pose& p=g.fleet[Foot]; g.SetActiveForTest(Foot); if(d.Busy()) d.Drop(g); auto& b=d.all[size_t(who)]; double x=Dieren::WeiX,y=Dieren::WeiY; Dieren::WeiPlek(x,y); x+=-10.+4.*n; y-=6.; const double yaw=n*1.1,ver=5.+2.4*n,naast=n%2?.6:-.6;
            b.x=x; b.y=y; b.z=Surface(x,y); b.yaw=yaw; b.speed=0.; b.what=Dieren::Doet::Volgt; b.wait=60.; const double side=Dieren::Van(who).half*b.scale+1.2; p.x=x-side*std::sin(yaw); p.y=y+side*std::cos(yaw); p.z=g.Floor(p.x,p.y,b.z+1.); p.speed=p.vz=0.; g.airborne=false; g.swim=false;
            const bool rijdt=n<3; if(rijdt) for(int k=0;k<400 && !d.Rides();k++) { int near=-1; Control c; c.use=k%30==0 && !d.Busy() && d.Near(g,&near)==Dieren::Offer::Mount && near==who; g.Step(c,F); d.Show(g,F); }
            for(int k=0;k<90;k++) { g.Step(none,F); d.Show(g,F); }
            const double fx=b.x+ver*std::cos(b.yaw+naast),fy=b.y+ver*std::sin(b.yaw+naast); g.fires.push_back({fx,fy,Surface(fx,fy)}); const size_t vuur=g.fires.size()-1; double t=0.; int druk=0;
            for(;t<14. && g.fires[vuur].heat>0.;t+=F) { Control c; if(rijdt && std::fmod(t,2.)<F) { c.jump=true; ++druk; } g.Step(c,F); d.Show(g,F); if(loud && int(t*60.)%90==0) std::printf("      %.1f s heat %.2f, she does %d wait %.1f douche %.2f straal %.1f mik %.2f, %.1f m off, %.2f beside, he %.1f m away\n",t,g.fires[vuur].heat,int(b.what),b.wait,b.douche,b.straal,b.mik,std::hypot(fx-b.x,fy-b.y),std::remainder(std::atan2(fy-b.y,fx-b.x)-b.yaw,6.2831853),std::hypot(p.x-b.x,p.y-b.y)); }
            const bool ok=g.fires[vuur].heat<=0.; (rijdt?uit:zelf)+=ok; lang=std::max(lang,t); std::printf("  fire %.0f m away, %s: %s after %.1f s (%d presses)\n",ver,rijdt?"from her back":"she walks along",ok?"out":"still burns",t,druk); g.fires.pop_back(); if(d.Busy()) d.Drop(g);
        }
        std::printf("fires: %d of 3 from her back, %d of 3 by herself, at most %.1f s\n",uit,zelf,lang); Goed(uit==3,"she puts it out"); Goed(zelf==3,"she does it by herself");
    }
    // ---- The little one rides along on whatever he drives, and hops off beside him.
    if(!deel || deel==9) {
        int kan=0,mee=0,af=0,hop=0,uitgezet=0; double los=0.; std::string wie;
        for(int v=1;v<int(VehicleCount);v++) {
            if(!g.present[size_t(v)]) continue;
            d.kent=1u<<Dieren::Klein; d.uit=true; d.groei=.1; d.last=-1; g.weather.hour=11.; Pose& p=g.fleet[Foot]; auto& b=d.all[size_t(Dieren::Klein)]; const Pose& r=g.fleet[size_t(v)]; const Model& m=g.Ride(Vehicle(v));
            g.SetActiveForTest(Foot); if(d.Busy()) d.Drop(g); d.Settle(g); const bool boot=m.kind==Kind::Boat; const double side=m.width*.5+(boot?.3:1.); p.x=r.x-side*std::sin(r.yaw); p.y=r.y+side*std::cos(r.yaw); p.z=g.Floor(p.x,p.y,r.z+1.5); p.speed=p.vz=0.; g.airborne=false; g.swim=false;
            b.x=r.x-(side+2.5)*std::sin(r.yaw)-3.*std::cos(r.yaw); b.y=r.y+(side+2.5)*std::cos(r.yaw)-3.*std::sin(r.yaw); b.z=std::max(g.Floor(b.x,b.y,r.z+1.5),boot?-.2:-9.); b.what=Dieren::Doet::Volgt; b.air=b.swims=false; b.trip=0.; b.speed=0.; b.stuck=0.; b.body.Forget();
            g.SetActiveForTest(Vehicle(v)); g.Step(none,F); Dieren::Zit q; const bool zit=Dieren::Zitplaats(g,0,q); double t=0.,op=-1.,lx=b.x,ly=b.y,lz=b.z,most=0.,off=0.; Pose was=g.Player();
            bool eruit=false; for(;t<16.;t+=F) {
                if(t>0. && g.active!=Vehicle(v)) { eruit=true; break; }      // thrown out, or put on his feet on the beach: that is somebody else's test
                Control c; if(t>4.) { c.go=1.; c.steer=t>8. && t<10.?.6:0.; } g.Step(c,F); d.Show(g,F); if(g.active!=Vehicle(v)) continue; const Pose& h=g.Player(); if(b.what==Dieren::Doet::Mee && op<0.) op=t;
                const bool ver=std::hypot(h.x-was.x,h.y-was.y)>4.; if(op>=0. && t>op+2. && b.nr>=0) { const auto at=Dieren::Opzit(h,q.along,q.side,q.up); const double was0=off; off=std::max(off,std::hypot(std::hypot(b.x-at.x,b.y-at.y),b.z-at.z)); if(loud && was0<.3 && off>=.3) std::printf("    LOOSE %s at %.2f s: car %.1f %.1f %.2f yaw %.2f pitch %.2f roll %.2f pace %.1f (before %.1f %.1f %.2f), it %.1f %.1f %.2f, does %d, on %d, air %d swims %d\n",m.id,t,h.x,h.y,h.z,h.yaw,h.pitch,h.bank,h.speed,was.x,was.y,was.z,b.x,b.y,b.z,int(b.what),b.nr,int(g.airborne),int(b.swims)); } if(loud && op>=0. && t>op && !ver && std::hypot(std::hypot(b.x-lx,b.y-ly),b.z-lz)-std::hypot(std::hypot(h.x-was.x,h.y-was.y),h.z-was.z)>.3) std::printf("    %s at %.2f s (on at %.2f): it %.2f %.2f %.2f from %.2f %.2f %.2f, the car %.2f %.2f %.2f yaw %.3f from %.2f %.2f %.2f yaw %.3f, clock %.2f\n",m.id,t,op,b.x,b.y,b.z,lx,ly,lz,h.x,h.y,h.z,h.yaw,was.x,was.y,was.z,was.yaw,b.clock); if(op>=0. && t>op && t<op+1.7 && !ver) most=std::max(most,std::hypot(std::hypot(b.x-lx,b.y-ly),b.z-lz)-std::hypot(std::hypot(h.x-was.x,h.y-was.y),h.z-was.z)); lx=b.x; ly=b.y; lz=b.z; was=h;
            }
            const double reed=std::hypot(g.Player().x-r.x,g.Player().y-r.y); (void)reed; Pose& car=g.fleet[size_t(v)]; car.speed=0.; for(int k=0;k<40;k++) { Control c; c.brake=1.; g.Step(c,F); d.Show(g,F); } eruit|=g.active!=Vehicle(v);
            const Pose laatst=g.Player(); g.SetActiveForTest(Foot); p.x=laatst.x-(m.width*.5+1.)*std::sin(laatst.yaw); p.y=laatst.y+(m.width*.5+1.)*std::cos(laatst.yaw); p.z=g.Floor(p.x,p.y,laatst.z+1.5); p.speed=0.; double hard=0.; lx=b.x; ly=b.y; for(int k=0;k<150;k++) {
                g.Step(none,F); d.Show(g,F); const double stap=std::hypot(b.x-lx,b.y-ly); const bool ziet=d.Gezien(b); if(ziet) hard=std::max(hard,stap);
                if(loud && stap>.3) std::printf("    OFF%s %s, picture %d: it %.2f %.2f %.2f from %.2f %.2f, does %d on %d, clock %.2f, stuck %.2f, speed %.1f, air %d; he %.2f %.2f %.2f at %.1f m/s, the ride %.2f %.2f %.2f at %.1f m/s\n",ziet?"":" (behind his back)",m.id,k,b.x,b.y,b.z,lx,ly,int(b.what),b.nr,b.clock,b.stuck,b.speed,b.air,p.x,p.y,p.z,p.speed,car.x,car.y,car.z,car.speed);
                lx=b.x; ly=b.y; }
            const bool weg=std::hypot(p.x-laatst.x,p.y-laatst.y)>m.width*.5+4.;      // a car of the traffic pushed him off the road
            if(eruit || weg) for(int k=0;k<420 && std::hypot(b.x-g.Player().x,b.y-g.Player().y)>9.;k++) { g.Step(none,F); d.Show(g,F); }      // put on the beach from a long ship: it gets seven seconds to come after him
            const double bij=std::hypot(b.x-g.Player().x,b.y-g.Player().y); const bool er=b.what!=Dieren::Doet::Mee; if(zit && op>=0. && !(er && bij<=9.)) std::printf("  STAYS BEHIND %s: he %.0f %.0f %.1f swims %d, it %.0f %.0f %.1f does %d swims %d, the ride %.0f %.0f %.1f, put out %d, %.1f m\n",m.id,g.Player().x,g.Player().y,g.Player().z,int(g.swim),b.x,b.y,b.z,int(b.what),int(b.swims),car.x,car.y,car.z,int(eruit),bij); if(zit) { ++kan; mee+=op>=0.; af+=op<0. || (er && bij<=9.); uitgezet+=eruit; hop+=!eruit && (most>.3 || hard>.35); if(off>los) { los=off; wie=m.id; } }
            if(loud) std::printf("  %-14s %s, on after %.1f s, at %.2f %.2f %.2f, loose %.2f m, step %.2f/%.2f m, off again %s %.1f m from him\n",m.id,zit?"seat":"none",op,q.along,q.side,q.up,off,most,hard,er?"yes":"NO",bij);
        }
        std::printf("riding along: %d of %d got on, %d off again, %d with a jump, at most %.2f m loose (%s), %d times he was put out himself\n",mee,kan,af,hop,los,wie.c_str(),uitgezet); Goed(mee>=kan*8/10,"the little one rides along"); Goed(af==kan,"and gets off beside him"); Goed(hop==0,"without a jump"); Goed(los<.3,"it sits still up there");
        // Too big for it: it runs along.
        d.groei=.6; g.SetActiveForTest(Vehicle(1)); for(int k=0;k<200;k++) { g.Step(none,F); d.Show(g,F); } Goed(d.all[size_t(Dieren::Klein)].what!=Dieren::Doet::Mee,"a big one does not climb on a car"); g.SetActiveForTest(Foot);
    }
    // ---- Stars, rings and the arrows on the road, from the back of an animal.
    if(!deel || deel==10) {
        int sterren=0,pijlen=0,ringen=0,n=0; double snel=0.;
        for(int who:{int(Dieren::Drie),int(Dieren::Lang),int(Dieren::Paard),int(Dieren::Olifant),int(Dieren::Draak)}) {
            ++n; d.kent=~0u>>(32-Dieren::Vast); d.uit=false; d.Settle(g); g.weather.hour=11.; Pose& p=g.fleet[Foot]; g.SetActiveForTest(Foot); if(d.Busy()) d.Drop(g); auto& b=d.all[size_t(who)]; const auto& a=Dieren::Van(who); double x=Dieren::WeiX,y=Dieren::WeiY; Dieren::WeiPlek(x,y); x-=14.; y-=14.;
            for(auto& q:d.all) if(int(q.soort)!=who && Dieren::Er(int(q.soort)) && Dieren::Van(int(q.soort)).waar!=Dieren::Waar::Zee) { q.x=x-300.; q.y=y-300.; q.z=Surface(q.x,q.y); q.what=Dieren::Doet::Slaapt; q.wait=900.; }      // everybody knows him, and would come and stand in the way of the star
            b.x=x; b.y=y; b.z=Surface(x,y); b.yaw=-1.57; b.speed=0.; b.what=Dieren::Doet::Volgt; b.wait=60.; b.air=b.swims=false; const double side=a.half*b.scale+1.1; p.x=x+side; p.y=y; p.z=g.Floor(p.x,p.y,b.z+1.); p.speed=p.vz=0.; g.airborne=false; g.swim=false;
            for(int k=0;k<500 && !d.Rides();k++) { int near=-1; Control c; c.use=k%30==0 && !d.Busy() && d.Near(g,&near)==Dieren::Offer::Mount && near==who; g.Step(c,F); d.Show(g,F); } if(!d.Rides()) { std::printf("  %s: not on it\n",a.name); continue; } for(int k=0;k<60;k++) { g.Step(none,F); d.Show(g,F); }
            const size_t eerst=g.pickups.size(); const auto leg=[&](Item kind,double ver,double op) { Pickup q; q.kind=kind; q.x=b.x+ver*std::cos(b.yaw); q.y=b.y+ver*std::sin(b.yaw); q.z=std::max(0.,Terrain(q.x,q.y))+op; q.yaw=b.yaw; g.pickups.push_back(q); };
            leg(Item::Star,14.,1.); leg(Item::Pad,22.,.1); leg(Item::Ring,48.,4.); const int s0=g.stars,r0=g.rings,v0=d.vaarten; double v=0.; for(double t=0.;t<9.;t+=F) { Control c; c.go=1.; g.Step(c,F); d.Show(g,F); v=std::max(v,b.speed); }
            const bool ster=g.stars>s0,pijl=g.pickups[eerst+1].gone>0. || d.vaarten>v0,ring=g.rings>r0; sterren+=ster; pijlen+=pijl; ringen+=ring; snel=std::max(snel,v/a.fast); std::printf("  %-12s star %d, arrow %d, ring %d, fastest %.1f m/s (by itself %.1f)\n",a.name,ster,pijl,ring,v,a.fast); g.pickups.resize(eerst); if(d.Busy()) d.Drop(g);
        }
        std::printf("from an animal: %d stars, %d arrows, %d rings of %d\n",sterren,pijlen,ringen,n); Goed(sterren>=4,"it takes the star along"); Goed(pijlen>=4,"the arrow gives it a push"); Goed(ringen>=3,"and the ring counts"); Goed(snel>1.05,"faster than by itself");
    }
    // ---- Something good in his hand: out of the crate, to every one of them, wild or not; thrown; and left in the grass.
    if(!deel || deel==11) {
        auto& W=*d.wild; Pose& p=g.fleet[Foot]; double wx=Dieren::WeiX,wy=Dieren::WeiY; Dieren::WeiPlek(wx,wy); g.SetActiveForTest(Foot); g.weather.hour=11.; W.Bouw(g); double kx=0.,ky=0.,kz=0.; Goed(d.Kist(kx,ky,kz),"there is a crate");
        const auto stil=[&](double t) { for(double u=0.;u<t;u+=F) { g.Step(none,F); d.Show(g,F); } };
        const auto weg=[&](int wie) { for(auto& b:d.all) if(int(b.soort)!=wie && Dieren::Er(int(b.soort)) && Dieren::Van(int(b.soort)).waar!=Dieren::Waar::Zee) { b.x=wx-420.; b.y=wy-420.; b.z=Surface(b.x,b.y); b.what=Dieren::Doet::Slaapt; b.wait=900.; b.zat=b.kauwt=0.; } for(int k=0;k<Wild::Volken;k++) { W.Weg(k); W.troepen[size_t(k)].rust=1.e9; } d.worp.er=false; d.hapt=-1; };
        // He takes one out of the crate.
        weg(-1); p.x=kx-1.1; p.y=ky-.4; p.z=g.Floor(p.x,p.y,kz+1.); p.yaw=.3; p.speed=p.vz=0.; g.airborne=false; g.swim=false; stil(.1); const auto aanbod=d.Near(g); { Control c; c.use=true; g.Step(c,F); } std::printf("crate at %.1f %.1f %.2f: offer %d, apple %.2f\n",kx,ky,kz,int(aanbod),d.appel); Goed(aanbod==Dieren::Offer::Appel && d.appel>0.,"he takes an apple out of the crate");
        // His own, one after the other: from ten metres off.
        int komt=0,n=0; double lang=0.,ruk=0.;
        for(int i=0;i<Dieren::Vast;i++) {
            if(!Dieren::Er(i) || Dieren::Van(i).waar==Dieren::Waar::Zee) continue;
            ++n; d.kent=0; weg(i); d.uit=true; auto& b=d.all[size_t(i)]; p.x=wx; p.y=wy; p.z=g.Floor(p.x,p.y,Surface(p.x,p.y)+1.); p.yaw=0.; p.speed=0.; const double ver=10.+Dieren::Van(i).front*b.scale; b.x=wx+ver; b.y=wy+2.; b.z=Surface(b.x,b.y); b.yaw=2.4; b.speed=0.; b.air=b.swims=false; b.what=Dieren::Doet::Staat; b.wait=5.; b.zat=b.kauwt=b.trip=0.; b.hapjes=0; b.gz=b.z; b.gv=b.vz=0.; b.body.Forget();
            d.appel=1.; int g0=d.gegeten; const int w0=d.gegooid; double t=0.,lx=b.x,ly=b.y; for(;t<16. && d.gegeten==g0;t+=F) { g.Step(none,F); d.Show(g,F); if(d.gegeten>g0 && d.laatst!=i) { std::printf("  (%d was there first, he takes another one)\n",d.laatst); g0=d.gegeten; d.appel=1.; } ruk=std::max(ruk,std::hypot(b.x-lx,b.y-ly)); lx=b.x; ly=b.y; if(loud && i==Dieren::Lang && int(t*60.)%30==0) { const auto mi=b.body.In(b.body.Mouth()),hi=b.body.In(d.Hand()); std::printf("      %.1f s: mouth %.2f %.2f %.2f, hand %.2f %.2f %.2f, top %.2f %.2f %.2f, bites %d\n",t,mi.x,mi.y,mi.z,hi.x,hi.y,hi.z,b.top.x,b.top.y,b.top.z,d.hapt); } } const auto m=b.body.Mouth(); const auto h=d.Hand(); const double off=std::sqrt((m.x-h.x)*(m.x-h.x)+(m.y-h.y)*(m.y-h.y)+(m.z-h.z)*(m.z-h.z));
            const bool goed=d.gegeten>g0; komt+=goed; lang=std::max(lang,t); std::printf("  %-12s %s after %4.1f s, its mouth %.2f m from his hand%s, knows him %d, left %.2f\n",Dieren::Van(i).name,goed?"bites":"NOTHING",t,off,d.gegooid>w0?" (a little toss)":"",d.Kent(i),d.appel); if(loud && off>.8) { const auto mi=b.body.In(m),hi=b.body.In(h); std::printf("    he stands at %.2f, his hand at %.2f, it stands at %.2f (land %.2f under him, %.2f under it), its mouth at %.2f, air %d\n",p.z,h.z,b.z,Terrain(p.x,p.y),Terrain(b.x,b.y),m.z,b.air); if(loud && off>.8) std::printf("    in its own eyes: mouth %.2f %.2f %.2f, hand %.2f %.2f %.2f, top %.2f %.2f %.2f, reach %.2f\n",mi.x,mi.y,mi.z,hi.x,hi.y,hi.z,b.top.x,b.top.y,b.top.z,b.at.reach); } Goed(!goed || ((off<.8 || d.gegooid>w0) && d.Kent(i)),std::string(Dieren::Van(i).name)+" takes it neatly"); stil(1.);
        }
        std::printf("fed: %d of %d of his own, at most %.1f s, biggest step %.2f m\n",komt,n,lang,ruk); Goed(komt==n,"every one of his own takes it"); Goed(ruk<.5,"nobody jumps to him");
        // Somebody stands in the way, with its belly full: the little one, all round him. Everybody gets the apple all the same.
        { int gaf=0,keren=0,worpen=0; double duur=0.; for(int i:{int(Dieren::Vlieg),int(Dieren::Drie),int(Dieren::Paard)}) for(int plek=0;plek<6;plek++) {
            weg(i); d.uit=true; auto& b=d.all[size_t(i)]; auto& k=d.all[size_t(Dieren::Klein)]; p.x=wx; p.y=wy; p.z=g.Floor(p.x,p.y,Surface(p.x,p.y)+1.); p.yaw=0.; p.speed=0.; const double ver=9.+Dieren::Van(i).front*b.scale,w=-1.25+.5*plek; b.x=wx+ver; b.y=wy+1.; b.z=Surface(b.x,b.y); b.yaw=2.8; b.speed=0.; b.air=b.swims=false; b.what=Dieren::Doet::Staat; b.wait=5.; b.zat=b.kauwt=b.trip=0.; b.gz=b.z; b.gv=b.vz=0.; b.body.Forget();
            k.x=wx+1.5*std::cos(w); k.y=wy+1.5*std::sin(w); k.z=Surface(k.x,k.y); k.yaw=w; k.speed=0.; k.what=Dieren::Doet::Volgt; k.trip=0.; k.zat=99.; k.kauwt=0.; k.air=k.swims=false; k.gz=k.z; k.body.Forget();
            d.appel=1.; const int g0=d.gegeten,w0=d.gegooid; double t=0.; for(;t<16. && d.gegeten==g0;t+=F) { g.Step(none,F); d.Show(g,F); } const auto m=b.body.Mouth(),h=d.Hand(); const double off=std::sqrt((m.x-h.x)*(m.x-h.x)+(m.y-h.y)*(m.y-h.y)+(m.z-h.z)*(m.z-h.z)); const bool gegooid=d.gegooid>w0,goed=d.gegeten>g0 && d.laatst==i; ++keren; gaf+=goed; worpen+=gegooid; duur=std::max(duur,t); if(loud || !goed) std::printf("    %s, the little one at %.2f: %s after %.1f s, %.2f m from his hand%s\n",Dieren::Van(i).name,w,goed?"has it":"NOTHING",t,off,gegooid?", a little toss":""); Goed(!goed || off<.8 || gegooid,"it does not bite in the air"); stil(1.); }
          std::printf("somebody in the way: %d of %d have it all the same, %d little tosses, at most %.1f s\n",gaf,keren,worpen,duur); Goed(gaf==keren,"it gets the apple, whoever stands in the way"); }
        // The wild ones: who has never seen him.
        int kwam=0,m2=0; for(int v=0;v<Wild::Volken;v++) {
            if(v==int(Wild::Volk::Zeehond) || v==int(Wild::Volk::Otter)) continue;
            ++m2; d.kent=0; W.kent2=0; weg(-1); d.uit=false; p.x=wx; p.y=wy+14.; p.z=g.Floor(p.x,p.y,Surface(p.x,p.y)+1.); p.speed=0.; if(!W.Zet(g,d,v,wx,wy+26.)) { std::printf("  %s: no place\n",Wild::Naam(v)); --m2; continue; }
            p.yaw=1.57; d.appel=1.; const int g0=d.gegeten; double t=0.; for(;t<30. && d.gegeten==g0;t+=F) { g.Step(none,F); d.Show(g,F); } const bool goed=d.gegeten>g0 && Wild::Kent(d,v); kwam+=goed; std::printf("  %-14s %s after %4.1f s (thrown %d), trust %.2f\n",Wild::Naam(v),goed?"bites":"NOTHING",t,d.gegooid,W.troepen[size_t(v)].vertrouwen); stil(.5);
        }
        std::printf("wild: %d of %d families\n",kwam,m2); Goed(kwam>=m2-1,"the wild ones come for it as well");
        // Thrown to one that looks, and past everybody.
        weg(Dieren::Drie); { auto& b=d.all[size_t(Dieren::Drie)]; b.x=p.x+12.; b.y=p.y; b.z=Surface(b.x,b.y); b.yaw=3.14; b.what=Dieren::Doet::Staat; b.wait=9.; b.zat=b.kauwt=0.; b.body.Forget(); } p.yaw=.2; d.appel=1.; { const int g0=d.gegeten; d.Gooi(g); double t=0.; for(;t<4. && d.gegeten==g0;t+=F) { g.Step(none,F); d.Show(g,F); } std::printf("thrown to the triceratops: caught %d after %.2f s\n",d.gegeten>g0,t); Goed(d.gegeten>g0 && t<1.6,"it catches it"); }
        weg(-1); d.appel=1.; { d.Gooi(g); stil(4.); std::printf("thrown at nobody: lies %d, %.1f m off, %.2f m over the ground\n",d.worp.ligt,std::hypot(d.worp.x-p.x,d.worp.y-p.y),d.worp.z-Surface(d.worp.x,d.worp.y)); Goed(d.worp.er && d.worp.ligt,"it lies in the grass"); auto& b=d.all[size_t(Dieren::Paard)]; b.x=d.worp.x+9.; b.y=d.worp.y+3.; b.z=Surface(b.x,b.y); b.what=Dieren::Doet::Staat; b.wait=9.; b.zat=b.kauwt=0.; b.body.Forget(); const int g0=d.gegeten; double t=0.; for(;t<14. && d.gegeten==g0;t+=F) { g.Step(none,F); d.Show(g,F); } std::printf("the horse finds it after %.1f s: %d\n",t,d.gegeten>g0); Goed(d.gegeten>g0,"somebody finds it"); }
    }
    // ---- The fountain of the whale: at the third call he goes up with it, once round, and down onto her back; and off in the middle of it.
    if(!deel || deel==12) for(int keer=0;keer<2;keer++) {
        const int who=Dieren::Walvis; if(d.Busy()) d.Drop(g); d.kent=1u<<who; d.wild->kent2=0; g.weather.hour=11.; g.SetActiveForTest(Foot); d.Settle(g); auto& b=d.all[size_t(who)]; Pose& p=g.fleet[Foot]; const double side=Dieren::Van(who).half*b.scale+1.2;
        p.x=b.x-side*std::sin(b.yaw); p.y=b.y+side*std::cos(b.yaw); p.z=-1.; p.yaw=b.yaw-1.57; p.speed=p.vz=0.; g.airborne=false; g.swim=true; for(int k=0;k<900 && !d.Rides();k++) { int near=-1; Control c; c.use=k%30==20 && !d.Busy() && d.Near(g,&near)==Dieren::Offer::Mount && near==who; g.Step(c,F); d.Show(g,F); }
        Goed(d.Rides(),"he sits on the whale"); if(!d.Rides()) continue;
        DierenView v; auto s=d.Sits(); v.x=s.x-9.*std::cos(b.yaw); v.y=s.y-9.*std::sin(b.yaw); v.z=s.z+3.; v.yaw=b.yaw; bool first=true; const int n0=b.voices; double high=0.,step=0.,whip=0.,round=0.,op=-1.,lens=0.,lx=s.x,ly=s.y,lz=s.z,cy=v.yaw,cz=v.z,lw=std::atan2(s.fy,s.fx),off=-1.,laag=1.e9; int calls=0; bool uit=false;
        for(double t=0.;t<14.;t+=F) {
            Control c; c.horn=!uit && t>1. && b.call<=0. && b.voices-n0<9 && op<0. && std::fmod(t,.2)<F; if(c.horn) ++calls; if(keer==1 && op>=0. && t>op+2.2 && !uit) { c.use=true; uit=true; }
            g.Step(c,F); d.Show(g,F); s=d.Busy()?d.Sits():Dieren::Seat{p.x,p.y,p.z+.85}; if(b.fontein>0. && op<0.) op=t; if(d.Busy()) { v.Step(g,d,0.,0.,F,first); if(!first) { whip=std::max(whip,std::abs(std::remainder(v.yaw-cy,6.2831853))/F*57.3); lens=std::max(lens,std::abs(v.z-cz)/F); } first=false; cy=v.yaw; cz=v.z; }
            const double w=std::atan2(s.fy,s.fx); if(b.fontein>0.) round+=std::remainder(w-lw,6.2831853); lw=w; step=std::max(step,std::hypot(std::hypot(s.x-lx,s.y-ly),s.z-lz)); lx=s.x; ly=s.y; lz=s.z; high=std::max(high,s.z-b.z); if(uit && !d.Busy() && off<0.) off=t-op; if(t>op+5. && op>=0. && d.Busy()) laag=std::min(laag,s.z-b.z);
            if(loud && op>=0. && t<op+5. && int(t*60.)%20==0) std::printf("    %.1f s: he %.1f over her, lens %.1f, yaw %.0f\n",t-op,s.z-b.z,v.z-b.z,w*57.3);
        }
        std::printf("fountain: after %d calls, he goes %.1f m up, once round %.0f degrees, %.2f m a picture at most, the picture turns %.0f a second and rises %.1f m/s; %s\n",calls,high,round*57.3,step,whip,lens,keer?(off>0.?"off in the middle of it":"HE CANNOT GET OFF"):laag<4.?"and he sits on her back again":"HE STAYS UP THERE");
        Goed(high>7.,"the fountain lifts him"); Goed(step<.45,"without a jerk"); Goed(whip<40. && lens<11.,"in a calm picture"); if(keer) Goed(off>0. && !d.Busy(),"he may jump off it"); else { Goed(std::abs(round)>6. && std::abs(round)<6.6,"once round"); Goed(laag<4.,"and down again"); }
    }
    // ---- He sits still on its back: it knows the way, goes by itself to something worth seeing, and stays where it is when he pulls it in.
    if(!deel || deel==13) {
        struct Van2 { int who; double x,y; }; const Waypoint huis=New(-700.,690.); Waypoint stad{wijk::Place("oud/Markt").x,wijk::Place("oud/Markt").y}; for(int k=0;k<400 && (g.Obstructed(stad.x,stad.y,Surface(stad.x,stad.y)+.4,3.,2.) || Surface(stad.x,stad.y)<1.);k++) { stad.x=wijk::Place("oud/Markt").x+2.*std::sqrt(double(k))*std::cos(k*2.4); stad.y=wijk::Place("oud/Markt").y+2.*std::sqrt(double(k))*std::sin(k*2.4); } const Van2 Wie[]={{Dieren::Paard,huis.x,huis.y},{Dieren::Drie,huis.x,huis.y},{Dieren::Lang,huis.x,huis.y},{Dieren::Paard,stad.x,stad.y},{Dieren::Lama,0.,0.},{Dieren::Olifant,0.,0.},{Dieren::Beer,0.,0.},{Dieren::Ren,300.,60.}};
        int gaan=0,weer=0,n=0; const char* welke=std::getenv("VAL_WIE"); for(const auto& w:Wie) {                 // VAL_WIE=03: only the first and the fourth of these
            if(welke && !std::strchr(welke,char('0'+(&w-Wie)))) continue;
            if(d.Busy()) d.Drop(g); d.kent=1u<<w.who; g.weather.hour=11.; Pose& p=g.fleet[Foot]; g.SetActiveForTest(Foot); g.swim=g.airborne=false; auto& b=d.all[size_t(w.who)]; d.Settle(g); if(w.x!=0. || w.y!=0.) d.PutForTest(w.who,w.x,w.y,.7*n,g); ++n;
            const double side=Dieren::Van(w.who).half*b.scale+1.; p.x=b.x-side*std::sin(b.yaw); p.y=b.y+side*std::cos(b.yaw); p.z=g.Floor(p.x,p.y,b.z+1.5); p.yaw=b.yaw-1.57; p.speed=p.vz=0.; b.wait=20.; b.what=Dieren::Doet::Staat;
            for(int k=0;k<900 && !d.Rides();k++) { int near=-1; Control c; c.use=k%30==20 && !d.Busy() && d.Near(g,&near)==Dieren::Offer::Mount && near==w.who; g.Step(c,F); d.Show(g,F); }
            if(!d.Rides()) { std::printf("  way %d: he cannot get on at %.0f %.0f\n",w.who,b.x,b.y); Goed(false,"he gets on"); continue; }
            DierenView v; auto s=d.Sits(); v.x=s.x-7.*std::cos(b.yaw); v.y=s.y-7.*std::sin(b.yaw); v.z=s.z+2.5; v.yaw=b.yaw; bool first=true; const double x0=b.x,y0=b.y; double cy=v.yaw,whip=0.,far=0.,len=0.,lx=b.x,ly=b.y,van=-1.,nat=0.,muur=0.,vast=0.,snel=0.; const int seen=d.pad.getoond; bool weg=false;
            for(double t=0.;t<200.;t+=F) {
                g.Step(none,F); d.Show(g,F); v.Step(g,d,0.,0.,F,first); if(!first) whip=std::max(whip,std::abs(std::remainder(v.yaw-cy,6.2831853))/F*57.3); first=false; cy=v.yaw; if(d.pad.gaat && van<0.) van=t; len+=std::hypot(b.x-lx,b.y-ly); lx=b.x; ly=b.y; far=std::max(far,std::hypot(b.x-x0,b.y-y0)); snel=std::max(snel,std::abs(b.speed));
                nat=std::max(nat,b.swims?1.:0.); if(d.pad.gaat && d.pad.rust<=0. && d.pad.bij<0 && std::abs(b.speed)<.15) vast+=F; if(g.Obstructed(b.x,b.y,b.z+1.2,.2,.6)) {
                    if(loud && int(muur*2.)!=int((muur+F)*2.)) { std::printf("    WALL at %.1f s, %.2f %.2f %.2f (land %.2f, floor %.2f), pace %.1f, stuck %.1f, other animal %d:",t,b.x,b.y,b.z,Terrain(b.x,b.y),g.Floor(b.x,b.y,b.z+.5),b.speed,b.stuck,int(d.Solid(b.x,b.y,b.z+1.2,.2,.6))); for(size_t k=0;k<g.walls.size();k++) if(const Block& q=g.walls[k];q.At(b.z+1.2,.6) && q.Touches(b.x,b.y,.2)) std::printf(" [%d: %.2f %.2f half %.2f %.2f low %.2f top %.2f deck %d firm %d turn %.2f %.2f]",int(k),q.x,q.y,q.halfX,q.halfY,q.low,q.top,q.deck,q.firm,q.turn.c,q.turn.s); std::printf("\n"); }
                    if(!d.Solid(b.x,b.y,b.z+1.2,.2,.6)) muur+=F; }            // (a friend that comes to stand against it, the triceratops for one, is no wall)
                if(!d.Rides()) weg=true;
                if(loud && int(t*60.)%600==0) std::printf("    %5.0f s at %.0f %.0f, pace %.1f, goes %d, to %.0f %.0f (%s), rest %.1f\n",t,b.x,b.y,b.speed,d.pad.gaat,d.pad.x,d.pad.y,d.pad.echt?"something":"away",d.pad.rust);
            }
            // Once more, and then he pulls it in.
            Control go; go.go=.6; for(int k=0;k<60;k++) { g.Step(go,F); d.Show(g,F); } for(double t=0.;t<16. && !d.pad.gaat;t+=F) { g.Step(none,F); d.Show(g,F); } for(int k=0;k<200;k++) { g.Step(none,F); d.Show(g,F); } const bool again=d.pad.gaat; Control stop; stop.brake=1.; for(int k=0;k<90;k++) { g.Step(stop,F); d.Show(g,F); } const double bx=b.x,by=b.y; for(int k=0;k<1500;k++) { g.Step(none,F); d.Show(g,F); } const double bleef=std::hypot(b.x-bx,b.y-by);
            std::printf("  way %d from %.0f %.0f: goes after %.1f s, walks %.0f m (%.0f away), shows him %d things, %.1f m/s at most, stands stuck %.1f s, wet %.0f, in a wall %.1f s, the picture turns %.0f a second; again %d, pulled in: moves %.1f m\n",w.who,x0,y0,van,len,far,d.pad.getoond-seen,snel,vast,nat,muur,whip,again,bleef);
            gaan+=van>0. && len>60.; Goed(!weg,"he stays on it"); Goed(nat<.5,"it does not walk into the water with him"); Goed(muur<1.5,"nor into a wall"); Goed(whip<75.,"in a calm picture"); weer+=again; Goed(!again || bleef<(w.who==Dieren::Lama?14.:2.),"pulled in it stays where it is");       /* the lama has its whims, and two of them fit in these 25 s; when it was not going yet there was nothing to pull in, and after a while it goes */ Goed(vast<12.,"it does not stand against something");
        }
        std::printf("goes by itself: %d of %d, and a second time %d\n",gaan,n,weer); Goed(gaan>=n-1,"it knows the way"); Goed(weer>=n-2,"and goes on after he rode a little");
    }
    // ---- The whales off the coast: from the beach he sees them blow; they answer; beside his boat they swim along.
    if(!deel || deel==14) {
        auto& W=*d.wild; auto& s=W.zwemt; if(d.Busy()) d.Drop(g); g.weather.hour=11.; int kust=0,ziet=0; double far=0.;
        // Along the whole coast: from how many beaches does he see them.
        for(int k=0;k<24;k++) { const double a=k*.2618; double r=6000.; while(r>200. && Terrain(r*std::cos(a),r*std::sin(a))<1.6) r-=8.; if(r<=200.) continue; const double x=r*std::cos(a),y=r*std::sin(a); g.SetActiveForTest(Foot); g.Teleport(x,y,a); g.swim=g.airborne=false; s.is=false; s.kijkt=0.; ++kust; for(int q=0;q<900 && !s.is;q++) g.Step(none,F); if(s.is) { ++ziet; far+=std::hypot(s.x-x,s.y-y); } }
        std::printf("whales: seen from %d of %d beaches, %.0f m out\n",ziet,kust,far/std::max(1,ziet)); Goed(ziet*2>=kust,"from most beaches he sees whales");
        // He honks: the calf, the sister, the mother, all three.
        if(!s.is) { std::printf("no whales here\n"); Goed(false,"whales"); }
        else {
            double ondiep=-99.,hoog=-99.,sprong=0.; const int p0=s.pluimen; for(int k=0;k<60*50;k++) { g.Step(none,F); d.Show(g,F); for(const auto& b:W.school) { ondiep=std::max(ondiep,Terrain(b.x,b.y)); hoog=std::max(hoog,b.z); } } std::printf("  50 s: %d plumes, %d jumps, shallowest %.1f, highest %.1f\n",s.pluimen-p0,s.sprongen,ondiep,hoog); Goed(s.pluimen-p0>=6,"they blow"); Goed(ondiep<-5.,"they stay in the deep");
            // In a boat, straight at them, and along with them.
            const int boot=int(Launch); g.SetActiveForTest(Vehicle(boot)); Pose& p=g.fleet[size_t(boot)]; int rondes=0;
            // From six sides, and from the second time on he honks now and then: their leaps are where it goes wrong.
            for(int keer=0;keer<18 && s.is;keer++) { const double hoek=s.way+.6+1.0472*keer+.35*(keer/6); if(Terrain(s.x-90.*std::cos(hoek),s.y-90.*std::sin(hoek))>-9.) continue; ++rondes;
            p.x=s.x-90.*std::cos(hoek); p.y=s.y-90.*std::sin(hoek); p.z=0.; p.yaw=s.way; p.speed=9.; double t=0.,naast=0.,raak=1.e9,diep=1.e9,ruk=0.; std::array<dino::V3,3> was; bool first=true; std::string wie; double ruimte=1.e9;
            const auto tussen=[&](const auto& b) { const auto& w=Dieren::Van(Dieren::Walvis); const double k=b.scale,cb=std::cos(b.yaw),sb=std::sin(b.yaw); double best=1.e9; for(double u:{-.42,0.,.42}) { const double L=g.Ride().length,qx=p.x+u*L*std::cos(p.yaw)-b.x,qy=p.y+u*L*std::sin(p.yaw)-b.y,m=std::clamp(qx*cb+qy*sb,.85*w.rear*k,.95*w.front*k); best=std::min(best,std::hypot(qx-m*cb,qy-m*sb)-1.5*k-.5*g.Ride().width); } return best; };
            for(;t<40.;t+=F) { Control c; c.go=.35; c.horn=keer>0 && int(t*60.)%420==200; if(Terrain(p.x+70.*std::cos(p.yaw),p.y+70.*std::sin(p.yaw))>-13.) c.steer=1.; g.Step(c,F); d.Show(g,F); double near=1.e9; for(int i=0;i<3;i++) { const auto& b=W.school[size_t(i)]; const double q=std::hypot(b.x-p.x,b.y-p.y); /* her back more than 1.2 m under the surface: she goes through under his keel */ const bool onder=!b.air && b.deep-.8*b.scale>1.2; if(t>5. && onder) diep=std::min(diep,q); if(onder) continue; if(t>5.) { const double q2=tussen(b); if(loud && q2<2.5) std::printf("      %.2f s: whale %d room %.2f, %.2f deep, air %d, %.1f m/s at %.0f degrees from his course, boat %.1f m/s steers %.0f\n",t,i,q2,b.deep,b.air,b.speed,57.3*std::remainder(b.yaw-p.yaw,6.2831853),p.speed,c.steer); ruimte=std::min(ruimte,q2); } if(t>5. && q<near && q<raak) wie=std::string(i==0?"mother":i==1?"sister":"calf")+(b.air?" in a leap":" swims")+", "+std::to_string(int(b.deep*10.)*.1).substr(0,3)+" m down, at "+std::to_string(int(t))+" s"; near=std::min(near,q); }
                for(int i=0;i<3;i++) { const auto& b=W.school[size_t(i)]; if(!first && s.is) ruk=std::max(ruk,std::hypot(b.x-was[size_t(i)].x,b.y-was[size_t(i)].y)/F); was[size_t(i)]={b.x,b.y,b.z}; } first=false; if(s.mee) naast+=F; if(t>5.) raak=std::min(raak,near); }
            std::printf("  beside his boat, side %d: %.0f of 40 s, nearest %.1f m (%s), room between them %.1f m, deep under him %.1f m, he goes %.1f m/s, they %.1f at most\n",keer+1,naast,raak,wie.c_str(),ruimte,std::min(diep,999.),p.speed,ruk); Goed(naast>25.,"they swim along with his boat"); Goed(raak>3. && ruimte>.3,"nobody bumps into it"); Goed(ruk<22.,"without a leap over the water"); }
            Goed(rondes>=3,"there is room for it from three sides"); Goed(s.is,"and they are still there");
            for(int k=0;k<60*5;k++) { Control q; q.go=.2; g.Step(q,F); d.Show(g,F); }      // the last honk of a moment ago has been answered by now
            // Sixteen times he honks. Every time somebody answers at once: a leap, or when there is no room for that her voice and a plume; and most times a leap as well.
            int stil4=0,sprong4=0,samen3=0; double na=0.; for(int n=0;n<16 && s.is;n++) { const int j=s.sprongen,q0=s.antwoorden; Control c; c.horn=true; g.Step(c,F); double u=0.,toen=-1.; for(;u<7.;u+=F) { Control q; q.go=.2; if(Terrain(p.x+70.*std::cos(p.yaw),p.y+70.*std::sin(p.yaw))>-13.) q.steer=1.; g.Step(q,F); if(toen<0. && s.antwoorden>q0) toen=u; } std::printf("  call %d: answer after %.2f s, %d jump\n",n+1,toen,s.sprongen-j); stil4+=toen<0.; na=std::max(na,toen); sprong4+=s.sprongen>j; samen3+=s.sprongen-j>=3; }
            std::printf("  answered %d of 16, at most after %.2f s; %d times with a leap within 7 s, %d times all three\n",16-stil4,na,sprong4,samen3); Goed(stil4==0,"every honk has an answer"); Goed(sprong4>=12,"most honks make one of them leap"); Goed(samen3>=2,"and now and then all three"); Goed(na<1.6,"soon");
        }
    }
    // ---- Four cars stand round him. Whoever he calls walks round them; the long-neck may step over them, but she comes to rest beside them.
    if(!deel || deel==15) {
        Pose& p=g.fleet[Foot]; double sx=120.,sy=-60.,mx=Dieren::WeiX,my=Dieren::WeiY; Dieren::WeiPlek(mx,my); mx-=14.; my-=14.; int n=0,komt=0;
        // Twice in the town, far from his meadow, where there is room for it; once on the meadow.
        for(int k=0;k<3000;k++) { const double x=120.+3.*std::sqrt(double(k))*std::cos(k*2.4),y=-60.+3.*std::sqrt(double(k))*std::sin(k*2.4),z=Surface(x,y); bool vlak=z>1. && !g.Obstructed(x,y,z+.5,13.,2.); for(int q=0;q<8 && vlak;q++) vlak=std::abs(Surface(x+13.*std::cos(q*.785),y+13.*std::sin(q*.785))-z)<.8; if(vlak) { sx=x; sy=y; break; } }
        std::printf("the place in the town: %.0f %.0f\n",sx,sy);
        for(int who:{int(Dieren::Lang),int(Dieren::Drie),int(Dieren::Paard),int(Dieren::Olifant),int(Dieren::Klein)}) for(int keer=0;keer<3;keer++) {
            const double wx=keer<2?sx:mx,wy=keer<2?sy:my; if(d.Busy()) d.Drop(g);
            d.kent=1u<<who; d.uit=who==Dieren::Klein; d.groei=.1; d.Settle(g); g.weather.hour=11.; g.SetActiveForTest(Foot); g.airborne=g.swim=false; ++n;
            p.x=wx; p.y=wy; p.z=g.Floor(wx,wy,Terrain(wx,wy)+1.); p.yaw=0.; p.speed=p.vz=0.;
            // The cars: his own, on a ring round him; for the long-neck so near that they stand where she would stop.
            std::vector<Vehicle> autos; for(int v=1;v<VehicleCount && autos.size()<4;v++) if(g.KindOf(Vehicle(v))==Kind::Car && g.Ride(Vehicle(v)).length<5.2) autos.push_back(Vehicle(v));
            const auto toen=g.fleet; const auto er=g.present; const auto& a=Dieren::Van(who); auto& b=d.all[size_t(who)]; const double ring=a.front*b.scale+3.2+1.4*keer,van=keer*2.1+.4;
            for(size_t k=0;k<autos.size();k++) { Pose& q=g.fleet[size_t(autos[k])]; const double w=van+(double(k)-1.5)*.95; q.x=wx+ring*std::cos(w); q.y=wy+ring*std::sin(w); q.z=g.Floor(q.x,q.y,Terrain(q.x,q.y)+1.); q.yaw=w+1.2; q.speed=q.vz=0.; g.present[size_t(autos[k])]=true; }
            g.Step(none,F); d.PutForTest(who,wx+26.*std::cos(van),wy+26.*std::sin(van),van+3.14,g); d.last=who; if(who==Dieren::Klein) b.what=Dieren::Doet::Volgt; else d.Haal(g,who); double vx=b.x,vy=b.y,sprong=0.; int hup=0; bool los=false;
            // How deep it stands in a car, seen from above; what it steps over with ease does not count while it walks.
            const auto diep=[&](bool loopt) { double in=0.; for(const Vehicle v:autos) { const Pose& q=g.fleet[size_t(v)]; const auto& m=g.Ride(v); const double cs=std::cos(q.yaw),sn=std::sin(q.yaw),r=.8*a.half*b.scale; if(loopt && who==Dieren::Lang) continue; for(double u=a.rear*b.scale*.75;u<=a.front*b.scale*.9;u+=.3) { const double dx=b.x+u*std::cos(b.yaw)-q.x,dy=b.y+u*std::sin(b.yaw)-q.y; in=std::max(in,std::min(m.length*.5+r-std::abs(dx*cs+dy*sn),m.width*.5+r-std::abs(dy*cs-dx*sn))); } } return in; };
            double loop=0.,rust=0.,af=0.,stil=0.; for(double t=0.;t<42.;t+=F) { g.Step(none,F); d.Show(g,F); if(d.Gezien(b)) sprong=std::max(sprong,std::hypot(b.x-vx,b.y-vy)); vx=b.x; vy=b.y; hup+=b.air && !los; los=b.air; if(!b.air) loop=std::max(loop,diep(true)); if(t>36.) { /* she comes round them in 25 s and then turns her ten metres round in 6 */ rust=std::max(rust,diep(false)); stil=std::max(stil,std::abs(b.speed)); } if(loud && int(t*60.)%90==0) std::printf("      %4.1f s: %.1f m from him at %.0f degrees, does %d, pace %.1f, in a car %.2f, stuck %.1f, way round %.1f back %.1f pieces %d looked %d\n",t,std::hypot(b.x-p.x,b.y-p.y),57.3*std::remainder(std::atan2(b.y-p.y,b.x-p.x)-van,6.2831853),int(b.what),b.speed,diep(false),b.stuck,b.omweg,b.achter,b.benen,b.poging); }
            af=std::hypot(b.x-p.x,b.y-p.y); const bool hier=af<a.front*b.scale+(who==Dieren::Lang?9.:3.5); /* it stops at 1.5 m; the long-neck looks for a place where no car stands under her */ komt+=hier;
            std::printf("  %-12s cars at %.1f m: %.1f m from him, on the way %.2f m into a car, at rest %.2f m (pace %.1f), %d hops, biggest step before his eyes %.2f m\n",a.name,ring,af,loop,rust,stil,hup,sprong); if(who==Dieren::Klein) Goed(sprong<.4,"the little one does not jump from place to place before his eyes"); Goed(loop<.35,std::string(a.name)+" walks round the cars"); Goed(rust<.35,std::string(a.name)+" does not rest over a car");
            g.fleet=toen; g.present=er;
        }
        std::printf("called between the cars: %d of %d came\n",komt,n); Goed(komt*6>=n*5,"they still come to him");
    }
    std::printf(slecht?"ISLAND_VAL_FAIL %d\n":"ISLAND_VAL_PASS\n",slecht); return slecht?1:0;
}
