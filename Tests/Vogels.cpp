// The owl and the storks (IslandDierenWild.cpp): the owl finds a lamp near him at night, looks at him, comes to his shoulder when he stands
// still and flies off when he runs; the storks stand on their nest, go out, come home and sleep at night; he can stand on the roof of the stable.
#include "IslandSim.h"
#include "IslandDierenWild.h"
#include "IslandShape.h"
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <string>
#define main ChildMain
#include "Child.cpp"
#undef main
using Wild=Dieren::Wild;
static int poorV=0; static void Need(bool good,const std::string& what) { if(!good) { ++poorV; std::printf("FAIL %s\n",what.c_str()); } }
int main()
{
    const bool loud=std::getenv("WILD_TRACE")!=nullptr; const char* part=std::getenv("WILD_PART"); const int only=part?std::atoi(part):-1; const char* stuk=std::getenv("WILD_DEEL"); const int deel=stuk?std::atoi(stuk):-1; constexpr double F=1./30.;
    static const char* Doet[]={"zit","vliegt","schouder","nest","wei","kring","samen","hand"};
    if(only<0 || only==0) {
        auto gp=std::make_unique<Game>(); Game& g=*gp; Load(g,"Tests/World.txt"); g.Restart(); g.dieren.kent=0; g.weather.hour=23.; int found=0,shoulder=0,fled=0,places=0; double first=0.,sit=0.,fast=0.,turn=0.;
        static const double At[6][2]={{-715.,470.},{-300.,60.},{-560.,300.},{-420.,200.},{90.,40.},{-700.,560.}};
        for(const auto& a:At) {
            ++places; g.SetActiveForTest(Foot); Pose& p=g.fleet[Foot]; p.x=a[0]; p.y=a[1]; bool put=false; for(int n=0;n<900 && !put;n++) { const double q=n*2.4,r=.6*n*.5; p.x=a[0]+r*std::cos(q); p.y=a[1]+r*std::sin(q); put=Terrain(p.x,p.y)>1. && !g.Obstructed(p.x,p.y,Terrain(p.x,p.y)+.1,.5,1.7); } p.z=g.Floor(p.x,p.y,Terrain(p.x,p.y)+1.); p.speed=0.; g.airborne=false; g.weather.hour=23.;
            Wild::Vogel& u=g.dieren.wild->vogels[0]; u=Wild::Vogel(); u.wait=.5; g.dieren.wild->opSchouder=true; double t=0.,seen=-1.,on=-1.; double lx=0.,ly=0.,lz=0.,lw=0.; bool was=false; Control c;
            for(;t<70. && on<0.;t+=F) { g.Step(c,F); g.dieren.Show(g,F); if(u.is) { if(seen<0. && u.doet==Wild::Vlucht::Zit) seen=t; if(was) { fast=std::max(fast,std::hypot(std::hypot(u.x-lx,u.y-ly),u.z-lz)/F); turn=std::max(turn,std::abs(Wrap(u.yaw-lw))/F); } lx=u.x; ly=u.y; lz=u.z; lw=u.yaw; was=true; if(u.doet==Wild::Vlucht::Schouder) on=t; Need(std::isfinite(u.x+u.y+u.z+u.yaw),"the owl is somewhere"); float bone[dino::MostBones*12]; u.body.Export(bone); float sum=0.f; for(float f:bone) sum+=f; Need(std::isfinite(sum),"its bones are numbers"); } }
            found+=seen>=0.; if(on>=0.) { ++shoulder; first+=on; const double t1=t; for(;t<t1+8. && u.doet==Wild::Vlucht::Schouder;t+=F) { g.Step(c,F); g.dieren.Show(g,F); sit+=F; } c.go=1.; c.boost=true; for(double t2=0.;t2<4.;t2+=F) { g.Step(c,F); g.dieren.Show(g,F); } fled+=!u.is || u.doet!=Wild::Vlucht::Schouder; }
            if(loud) std::printf("  put %d, land %.1f, his z %.1f, night %.2f, foot %d, Tak %s\n",put,Terrain(p.x,p.y),p.z,g.dieren.Nacht(),g.dieren.Hem().foot,[&]{ double x,y,z; int n=0; for(int i=0;i<20;i++) n+=g.dieren.wild->Tak(g,p.x,p.y,9.,34.,x,y,z); static char b[40]; std::snprintf(b,40,"%d/20",n); return b; }());
            if(loud) std::printf("  owl by %.0f %.0f: sits after %.1f s, on his shoulder after %.1f s, now %s\n",p.x,p.y,seen,on,u.is?Doet[int(u.doet)]:"gone");
        }
        std::printf("owl: %d places, sits near him %d, on his shoulder %d (after %.0f s, %.0f s in all), gone when he runs %d; fastest %.1f m/s, turns %.1f rad/s\n",places,found,shoulder,shoulder?first/shoulder:0.,sit,fled,fast,turn);
        Need(found>=5,"the owl finds a place near him"); Need(shoulder>=4,"it comes to his shoulder"); Need(fled==shoulder,"it leaves when he runs"); Need(fast<22.,"it does not leap"); Need(turn<14.,"it does not twist"); Need((g.dieren.kent>>Wild::UilBit&1u)!=0u,"it knows him"); const std::string s=g.dieren.Pack(); auto h=std::make_unique<Game>(); h->Restart(); h->dieren.Unpack(s); Need((h->dieren.kent>>Wild::UilBit&1u)!=0u,"it still knows him after a night in the save");
    }
    if(only<0 || only==1) {
        auto gp=std::make_unique<Game>(); Game& g=*gp; Load(g,"Tests/World.txt"); g.Restart(); g.dieren.kent=0; g.weather.hour=11.; Wild& w=*g.dieren.wild; Control c; g.Step(c,F); w.Bouw(g);
        g.SetActiveForTest(Foot); Pose& p=g.fleet[Foot]; double hx=Dieren::WeiX,hy=Dieren::WeiY-20.; p.x=hx; p.y=hy; p.z=g.Floor(p.x,p.y,Terrain(p.x,p.y)+1.); double in[8]={},fast=0.,turn=0.,lx[3]={},ly[3]={},lz[3]={},lw[3]={}; bool was[3]={}; int home=0,claps=0; bool out=false;
        for(double t=0.;t<240.;t+=F) { g.Step(c,F); g.dieren.Show(g,F); claps+=w.klept>0.; if(t>120. && t<120.+F*1.5) w.Hoort(p.x,p.y);
            for(int i=1;i<Wild::Toekan;i++) { const auto& o=w.vogels[size_t(i)]; if(!o.is) continue; in[int(o.doet)]+=F; if(i==2) { if(o.doet!=Wild::Vlucht::Nest) out=true; else if(out) { ++home; out=false; } } if(was[i]) { fast=std::max(fast,std::hypot(std::hypot(o.x-lx[i],o.y-ly[i]),o.z-lz[i])/F); turn=std::max(turn,std::abs(Wrap(o.yaw-lw[i]))/F); } lx[i]=o.x; ly[i]=o.y; lz[i]=o.z; lw[i]=o.yaw; was[i]=true; Need(o.z>Terrain(o.x,o.y)-.4,"a stork is above ground"); if(loud && int(t*30)%150==0) std::printf("  %3.0f s stork %d %s at %.1f %.1f %.1f\n",t,i,Doet[int(o.doet)],o.x-w.paalX,o.y-w.paalY,o.z-w.paalZ); } }
        g.weather.hour=23.; for(double t=0.;t<60.;t+=F) { g.Step(c,F); g.dieren.Show(g,F); } int asleep=0; for(int i=1;i<Wild::Toekan;i++) asleep+=w.vogels[size_t(i)].is && w.vogels[size_t(i)].doet==Wild::Vlucht::Nest;
        std::printf("storks: nest %.0f s, on the wing %.0f s, in the grass %.0f s, circling %.0f s; came home %d times, clapping %.0f s, asleep on the nest at night %d; fastest %.1f m/s, turns %.1f rad/s\n",in[3],in[1],in[4],in[5],home,claps*F,asleep,fast,turn);
        Need(in[4]>15.,"a stork goes into the grass"); Need(in[5]>10.,"a stork circles"); Need(home>=2,"it comes home"); Need(claps*F>4.,"they clap"); Need(asleep==2,"both sleep on the nest"); Need(fast<16.,"they do not leap"); Need(turn<9.,"they do not twist");
        // The roof of the stable carries him, its open side lets him in, its back wall does not.
        g.weather.hour=11.; const double top=g.Floor(w.stalX,w.stalY,w.stalZ+6.),in0=g.Floor(w.stalX,w.stalY,w.stalZ+1.); std::printf("stable at %.0f %.0f %.1f: the ridge at %.2f, inside %.2f, front free %d, back closed %d\n",w.stalX,w.stalY,w.stalZ,top-w.stalZ,in0-w.stalZ,!g.Obstructed(w.stalX+1.,w.stalY-2.6,in0+.1,.3,1.6),g.Obstructed(w.stalX,w.stalY+2.4,in0+.1,.3,1.6));
        Need(top-w.stalZ>4. && top-w.stalZ<5.2,"he can stand on the ridge"); Need(in0-w.stalZ<1.6,"he can stand inside"); Need(!g.Obstructed(w.stalX+1.,w.stalY-2.6,in0+.1,.3,1.6),"the front is open"); Need(g.Obstructed(w.stalX,w.stalY+2.4,in0+.1,.3,1.6),"the back is closed");
    }
    // ---- He is in the old town: then the same two storks live on the ridge of the church, circle above it and come home there.
    if(only<0 || only==1) {
        auto gp=std::make_unique<Game>(); Game& g=*gp; Load(g,"Tests/World.txt"); g.Restart(); g.dieren.kent=0; g.weather.hour=11.; Wild& w=*g.dieren.wild; Control c; g.Step(c,F); w.Bouw(g);
        double kx=0.,ky=0.,kz=0.; Need(Wild::Kerk(kx,ky,kz),"the old town has a church"); g.SetActiveForTest(Foot); Pose& p=g.fleet[Foot]; bool plek=false;
        for(double r=55.;r<90. && !plek;r+=5.) for(int i=0;i<24 && !plek;i++) { const double q=i*.2617994,x=kx+r*std::cos(q),y=ky+r*std::sin(q),z=g.Floor(x,y,Terrain(x,y)+1.); if(Terrain(x,y)<1. || g.Obstructed(x,y,z+.1,.5,1.6)) continue; p.x=x; p.y=y; p.z=z; p.speed=0.; plek=true; }
        Need(plek,"there is room to look up at the church"); int both=0,ring=0,home=0; double fast=0.,far=0.,lx[2]={},ly[2]={},lz[2]={}; bool was[2]={},out[2]={};
        for(double t=0.;t<150.;t+=F) { g.Step(c,F); g.dieren.Show(g,F); int on=0;
            for(int i=0;i<2;i++) { const auto& o=w.vogels[size_t(Wild::Ooievaar+i)]; if(!o.is) { was[i]=false; continue; } const bool nest=o.doet==Wild::Vlucht::Nest; on+=nest; ring+=o.doet==Wild::Vlucht::Kring; if(!nest) out[i]=true; else if(out[i]) { ++home; out[i]=false; }
                Need(o.doet!=Wild::Vlucht::Wei,"no stork walks in the street"); far=std::max(far,std::hypot(o.x-kx,o.y-ky)); if(was[i]) fast=std::max(fast,std::hypot(std::hypot(o.x-lx[i],o.y-ly[i]),o.z-lz[i])/F); lx[i]=o.x; ly[i]=o.y; lz[i]=o.z; was[i]=true; Need(o.z>kz-.6,"a stork stays above the ridge"); }
            both+=on==2; }
        const auto& o=w.vogels[size_t(Wild::Ooievaar)];
        std::printf("storks on the church at %.1f %.1f %.2f (his spot %.0f %.0f %.1f): both on the nest %.0f s, circling %.0f s, came home %d times, at most %.0f m away, fastest %.1f m/s; feet %.2f above the ridge\n",kx,ky,kz,p.x,p.y,p.z,both*F,ring*F,home,far,fast,o.z-kz);
        Need(both*F>20.,"the storks live on the church"); Need(ring*F>8.,"one circles above the church"); Need(home>=1,"it comes home to the church"); Need(fast<16.,"they do not leap at the church");
    }
    // ---- His pond: it lies flat, holds water to his knees, he can step into it and out again, and the ducks, and another day the flamingos, live in it.
    if(only<0 || only==2) {
        auto gp=std::make_unique<Game>(); Game& g=*gp; Load(g,"Tests/World.txt"); g.Restart(); g.dieren.kent=0; g.weather.hour=11.; Wild& w=*g.dieren.wild; Control c; g.Step(c,F); w.Bouw(g); const double X=w.vijverX,Y=w.vijverY,Z=w.vijverZ;
        double low=1.e9,high=-1.e9; int inweg=0,weg=0; for(double x=-6.;x<=6.;x+=.5) for(double y=-5.;y<=5.;y+=.5) { const double z=Terrain(X+x,Y+y); low=std::min(low,z); high=std::max(high,z); const double dx=std::abs(x),dy=std::abs(y); weg+=Reserved(X+x,Y+y); if(dx<4. && dy<2.8 && !(std::abs(x+1.75)<.9 && std::abs(y+.55)<.9)) inweg+=g.Obstructed(X+x,Y+y,Z+.1,.2,1.2); }
        std::printf("pond at %.0f %.0f %.2f: the land under it from %.2f to %.2f, on a road %d, something in it %d, water %.2f, floor %.2f\n",X,Y,Z,low,high,weg,inweg,g.Water(X+2.5,Y,Z+.1)-Z,g.Floor(X+2.5,Y,Z+.6)-Z);
        Need(high-low<.8,"the pond lies flat"); Need(weg==0,"no road runs through it"); Need(inweg==0,"nothing stands in it"); Need(std::abs(g.Water(X+2.5,Y,Z+.1)-Z-.4)<.01,"there is water in it");
        // He walks through it.
        g.SetActiveForTest(Foot); Pose& p=g.fleet[Foot]; p.x=X+8.; p.y=Y+.6; p.z=g.Floor(p.x,p.y,Terrain(p.x,p.y)+1.); p.yaw=3.14159; double deep=0.; for(double t=0.;t<9.;t+=F) { Control k; k.go=1.; k.viewYaw=3.14159; k.jump=std::fmod(t,1.4)<F; g.Step(k,F); if(w.Vijver(p.x,p.y,-.6)) deep+=F; } std::printf("he waded %.1f s and stands %.1f m past the middle\n",deep,X-p.x); Need(deep>.6,"he can step into it"); Need(p.x<X-5.,"and out again");
        for(int v:{int(Wild::Volk::Eend),int(Wild::Volk::Flamingo)}) {
            for(int k=0;k<Wild::Volken;k++) { w.Weg(k); w.troepen[size_t(k)].rust=k==v?0.:1.e9; } g.dieren.kent=0; w.kent2=0; if(v<Wild::Oude) g.dieren.kent=1u<<(16+v); else w.kent2=1u<<(v-Wild::Oude);
            p.x=X-26.; p.y=Y-9.; p.z=g.Floor(p.x,p.y,Terrain(p.x,p.y)+1.); p.speed=0.; p.yaw=3.1; double inside=0.,all=0.,step=0.,hop=0.; double lx[8]={},ly[8]={},lz[8]={}; bool was[8]={};
            for(double t=0.;t<70.;t+=F) { Control k; k.viewYaw=3.14159; g.Step(k,F); g.dieren.Show(g,F); for(int i=Wild::Eerste[v];i<Wild::Eerste[v+1];i++) { const auto& o=w.alle[size_t(i)]; const int n=i-Wild::Eerste[v]; if(!o.is) { was[n]=false; continue; } if(was[n] && t>1.) { step=std::max(step,std::hypot(o.x-lx[n],o.y-ly[n])/F); hop=std::max(hop,std::abs(o.z-lz[n])/F); if(loud && std::abs(o.z-lz[n])/F>2.5) std::printf("    %.2f s: %d goes %.1f m/s, z %.2f from %.2f, floor %.2f water %.2f, air %d swims %d hop %.2f deep %.2f\n",t,n,(o.z-lz[n])/F,o.z,lz[n],g.Floor(o.x,o.y,o.z+.5),g.Water(o.x,o.y,o.z+.5),o.air,o.swims,o.hop,o.deep); } lx[n]=o.x; ly[n]=o.y; lz[n]=o.z; was[n]=true; if(t>5.) { all+=F; if(w.Vijver(o.x,o.y,-.1) && (v!=int(Wild::Volk::Eend) || o.swims)) inside+=F; } } }
            std::printf("%s: %.0f%% of the time in his pond (%.0f s seen), fastest %.1f m/s, up and down %.1f m/s\n",Wild::Naam(v),100.*inside/std::max(.1,all),all,step,hop); Need(all>150.,std::string(Wild::Naam(v))+" live at his pond"); Need(inside>.9*all,std::string(Wild::Naam(v))+" are in the water"); Need(step<4.,"nobody leaps in the pond"); Need(hop<3.,"nobody bobs up and down");       // 2.8 is what a duck does that slides off the back of an elephant
        }
    }
    // ---- The toucans: three of them come and sit near him in the jungle, they answer him, one takes a bite off his hand and throws it up, one after the other sits
    // on his shoulders, and they fly along with whoever drives through their wood.
    if(only<0 || only==3) {
        auto gp=std::make_unique<Game>(); Game& g=*gp; Load(g,"Tests/World.txt"); g.Restart(); g.dieren.kent=0; g.weather.hour=11.; Wild& w=*g.dieren.wild; int places=0,klapten=0,sat=0,ate=0,left=0,right=0,rode=0; double vlieg=0.,door=0.,mee0=0.,begin=0.,fast=0.,turn=0.,under=0.,beside=0.,first=0.,zitten=0.,lang=0.;
        const auto tik=[&](const Control& c,bool rijdt) { static double lx[3],ly[3],lz[3],lw[3]; static bool was[3]; g.Step(c,F); g.dieren.Show(g,F);
            int op=0; for(int n=0;n<3;n++) op+=w.vogels[size_t(Wild::Toekan+n)].doet==Wild::Vlucht::Schouder; zitten=op?zitten+F:0.; lang=std::max(lang,zitten); if(op>1) lang=99.;
            for(int n=0;n<3;n++) { const auto& o=w.vogels[size_t(Wild::Toekan+n)]; if(!o.is) { was[n]=false; continue; }
                if(was[n] && !rijdt && o.doet!=Wild::Vlucht::Schouder && o.doet!=Wild::Vlucht::Hand) { const double v=std::hypot(std::hypot(o.x-lx[n],o.y-ly[n]),o.z-lz[n])/F; if(v>16. && loud) std::printf("    %d leaps %.0f m/s, %s\n",n,v,Doet[int(o.doet)]); fast=std::max(fast,v); }
                if(was[n]) turn=std::max(turn,std::abs(Wrap(o.yaw-lw[n]))/F); under=std::max(under,Terrain(o.x,o.y)-o.z); if(o.doet==Wild::Vlucht::Vliegt || o.doet==Wild::Vlucht::Samen) { vlieg+=F; if(g.Obstructed(o.x,o.y,o.z+.2,.05,.2)) { door+=F; if(o.doet==Wild::Vlucht::Samen) mee0+=F; else if(o.clock<1. || std::hypot(o.tx-o.x,o.ty-o.y)<2.5) begin+=F; if(loud && door<1.) std::printf("    bird %d %s flies through something at %.1f %.1f %.2f, land %.2f, %.1f m/s up %.1f, to %.1f %.1f %.2f\n",n,Doet[int(o.doet)],o.x,o.y,o.z,Terrain(o.x,o.y),o.speed,o.vz,o.tx,o.ty,o.tz); } } lx[n]=o.x; ly[n]=o.y; lz[n]=o.z; lw[n]=o.yaw; was[n]=true; } };
        for(double q=0.;q<900. && places<5;q+=1.) {
            const double a=q*2.39996,r=120.*std::sqrt(q),X=r*std::cos(a)*1.4,Y=r*std::sin(a); const double z=Terrain(X,Y); if(z<2. || z>90. || shape::Part(shape::Biome::Jungle,X,Y)<.8 || Reserved(X,Y) || SiteAt(X,Y,20.) || g.Obstructed(X,Y,z+.1,1.2,1.8) || std::abs(Terrain(X+3.,Y)-z)>.9 || std::abs(Terrain(X,Y+3.)-z)>.9) continue;
            static double px[5],py[5]; bool near=false; for(int i=0;i<places;i++) near|=std::hypot(px[i]-X,py[i]-Y)<400.; if(near) continue; px[places]=X; py[places]=Y; ++places; if(deel>=0 && deel!=places-1) continue;
            g.SetActiveForTest(Foot); Pose& p=g.fleet[Foot]; p.x=X; p.y=Y; p.z=g.Floor(X,Y,z+1.); p.speed=0.; g.airborne=false; for(auto& o:w.vogels) { o=Wild::Vogel(); o.wait=.2; } g.dieren.appel=0.; Control c; double t=0.; int zit=0;
            for(;t<30. && zit<3;t+=F) { tik(c,false); zit=0; for(int n=0;n<3;n++) { const auto& o=w.vogels[size_t(Wild::Toekan+n)]; zit+=o.is && o.doet!=Wild::Vlucht::Vliegt; } } sat+=zit==3; first+=t; int claps=0; w.Hoort(p.x,p.y); for(double s=0.;s<4.;s+=F) { tik(c,false); for(int n=0;n<3;n++) if(w.vogels[size_t(Wild::Toekan+n)].call>1.2) claps|=1<<n; }
            g.dieren.appel=1.; double s=0.,hoog=0.; bool at=false; int nam=0; for(;s<30.;s+=F) { tik(c,false); if(w.hapje.maat>0. && w.hapje.wie>=0) { at=true; hoog=std::max(hoog,w.hapje.z-w.vogels[size_t(Wild::Toekan+w.hapje.wie)].z); } else if(at) break; else if(g.dieren.appel<=0. && nam++<4) g.dieren.appel=1.; } bool voor=false; for(const auto& q:w.alle) voor|=q.is && q.zat<=0. && std::hypot(q.x-p.x,q.y-p.y)<24.;      // a family that smells it goes first
            ate+=at || voor; const double tAt=s; if(loud && (!at || claps!=7)) { const auto& h=g.dieren.Hem(); std::printf("    turn %d, quiet %.1f, speed %.2f, something in his hand %d\n",w.toekWie,h.quiet,h.speed,int(g.dieren.Lekkers(g)));
                for(int n=0;n<3;n++) { const auto& o=w.vogels[size_t(Wild::Toekan+n)]; std::printf("    bird %d %s at %.1f m, turn %d, waits %.1f, called %.2f\n",n,Doet[int(o.doet)],std::hypot(o.x-p.x,o.y-p.y),o.beurt,o.wait,o.call); } for(const auto& q:w.alle) if(q.is && q.zat<=0. && std::hypot(q.x-p.x,q.y-p.y)<24.) std::printf("    %s at %.0f m goes first\n",Wild::Naam(q.volk),std::hypot(q.x-p.x,q.y-p.y)); } g.dieren.appel=0.;
            bool l=false,ri=false; double terug=0.; w.opSchouder=true; w.schouderRust=0.; w.schouderWie=places%2; for(s=0.;s<60. && !(l && ri);s+=F) { tik(c,false); if(ri!=l && w.vogels[Wild::Toekan+(ri?0:1)].doet!=Wild::Vlucht::Schouder) { if(terug<=0.) terug=s; w.schouderRust=std::min(w.schouderRust,1.); } ri|=w.vogels[Wild::Toekan].doet==Wild::Vlucht::Schouder; l|=w.vogels[Wild::Toekan+1].doet==Wild::Vlucht::Schouder; } left+=l; right+=ri;
            if(loud) std::printf("  jungle at %.0f %.0f %.1f: %d sit after %.1f s, answered %d, took the bite %d after %.1f s and threw it %.2f m up, shoulders %d %d after %.0f s\n",X,Y,z,zit,t,claps,at,tAt,hoog,ri,l,s); klapten+=claps==7; Need(claps==7 || klapten+1>=places,"all three clap when he whistles"); Need(!at || hoog>.6,"the bite goes up in the air");
        }
        // Beside a car: the pose is moved along a road through the jungle, as fast as cars go there.
        for(const CountryRoad& way:CountryRoads()) if((deel<0 || deel==5) && way.rank<3 && rode<3 && std::strcmp(way.id,"sportring")) { double run=0.,from=0.; for(double s=0.;s<RoadLength(way);s+=20.) { const Waypoint q=RoadAt(way,s); if(shape::Part(shape::Biome::Jungle,q.x,q.y)+.7*shape::Part(shape::Biome::Palms,q.x,q.y)>.7) { if(run==0.) from=s; run+=20.; } else { if(run>330.) break; run=0.; } } if(run<330.) continue; for(int keer=0;keer<3;keer++) { ++rode;       // three times: who is just calling, and who sits where, is another one every time
            g.SetActiveForTest(Garage); Pose& p=g.fleet[Garage]; for(auto& o:w.vogels) { o=Wild::Vogel(); o.wait=.2; } double s=from+10.,mee=0.,al=0.; Control c; const Waypoint q0=RoadAt(way,s); p.x=q0.x; p.y=q0.y; p.z=q0.z; p.speed=0.; for(double t=0.;t<14.;t+=F) tik(c,true);
            for(;s<from+run-20.;) { s+=14.*F; double yaw=0.; const Waypoint q=RoadAt(way,s,&yaw); p.x=q.x; p.y=q.y; p.z=q.z; p.yaw=yaw; p.speed=14.; tik(c,true); p.speed=14.; al+=F; for(int n=0;n<3;n++) { const auto& o=w.vogels[size_t(Wild::Toekan+n)]; if(o.is && o.doet==Wild::Vlucht::Samen && std::hypot(o.x-p.x,o.y-p.y)<9.) mee+=F/3.; } }
            if(loud) std::printf("  along %s: %.0f s of %.0f they fly beside him\n",way.id,mee,al); beside+=mee/std::min(al,24.); } }
        std::printf("toucans: %d jungles, sat down %d (after %.0f s), ate %d, on his right shoulder %d, left %d; beside a car %.0f%% of the time on %d drives; fastest %.1f m/s, turns %.1f rad/s, deepest in the ground %.2f, longest on his shoulder %.0f s; flew %.0f s, of which %.2f s through something solid (%.2f s beside the car, %.2f s in the first second or the last 2.5 m)\n",places,sat,places?first/places:0.,ate,right,left,rode?100.*beside/rode:0.,rode,fast,turn,under,lang,vlieg,door,mee0,begin);
        const int gedaan=deel<0?places-1:deel<places?1:0; Need(places>=3,"there is jungle"); Need(sat>=gedaan+(deel<0),"three toucans come"); Need(ate>=gedaan,"one eats from his hand"); Need(right>=gedaan && left>=gedaan,"one on each shoulder, by turns"); Need(lang<12.,"one at a time, and not for long"); Need(rode==0 || beside/rode>.45,"they fly beside him"); Need(fast<16.,"they do not leap"); Need(turn<14.,"they do not twist"); Need(under<.5,"they stay above the ground"); Need(door<.02*vlieg,"they fly round a trunk and over a wall")       /* 23 Dec: 1.7 % is what they do now, before they looked ahead it was 3.2 % */;
    }
    // ---- The line from the lens to him: nothing that flies comes within two metres of it, whatever he and the camera do; and yet there are birds round him.
    if(only<0 || only==4) {
        auto gp=std::make_unique<Game>(); Game& g=*gp; Load(g,"Tests/World.txt"); g.Restart(); g.dieren.kent=0; Wild& w=*g.dieren.wild; Dieren& d=g.dieren; Control none; g.Step(none,F);
        // The rule itself: always outside, and what lies close together stays close together.
        { const auto& h=d.Hem(); unsigned seed=7u; const auto dob=[&]() { seed=seed*1664525u+1013904223u; return double(seed>>8)/16777216.; }; double kort=1.e9,ruk=0.; int over=0;
          for(int n=0;n<200000;n++) { const double way=dob()*6.2832,up=dob()*1.5-.2,len=1.+8.*dob(); d.Kijkt(h.x+len*std::cos(way)*std::cos(up),h.y+len*std::sin(way)*std::cos(up),h.z+.8+len*std::sin(up));
              double x=h.x+(dob()-.5)*16.,y=h.y+(dob()-.5)*16.,z=h.z+.8+(dob()-.5)*12.,x2=x+(dob()-.5)*.002,y2=y+(dob()-.5)*.002,z2=z+(dob()-.5)*.002; const double was=d.Lijn(x,y,z),stap=std::hypot(std::hypot(x2-x,y2-y),z2-z); const double ox=x,oy=y,oz=z; d.Ruimt(x,y,z); d.Ruimt(x2,y2,z2);
              kort=std::min(kort,d.Lijn(x,y,z)); if(was>=2.6 && std::hypot(std::hypot(x-ox,y-oy),z-oz)>1.e-9) ++over; if(was>.05) ruk=std::max(ruk,std::hypot(std::hypot(x2-x,y2-y),z2-z)/std::max(1.e-9,stap)); }
          std::printf("the line: nearest %.4f m of 200000, moved without need %d, stretches at most %.0f times\n",kort,over,ruk); Need(kort>1.98,"nothing comes within two metres of the line"); Need(over==0,"far from the line nothing moves"); }
        double vlieg=0.,door=0.,kort=1.e9,sprong=0.,zit=0.,er=0.,tijd=0.,opgegeten=0.; int dichtbij=0,beelden=0,plaatsen=0; std::string wie;
        const auto kijk=[&](double X,double Y,double uur,int soort) {
            ++plaatsen; g.weather.hour=uur; g.SetActiveForTest(Foot); Pose& p=g.fleet[Foot]; p.x=X; p.y=Y; p.z=g.Floor(X,Y,Terrain(X,Y)+1.); p.speed=0.; g.airborne=false; for(auto& o:w.vogels) { o=Wild::Vogel(); o.wait=.2; } d.appel=0.; double oog=1.; dino::V3 was[Wild::Vogels]; bool had[Wild::Vogels]={}; const int gegeten=d.gegeten;
            for(double t=0.;t<110.;t+=F) {
                oog+=(t<30.?.25:t<45.?2.6:.4)*F*(std::fmod(t,14.)<7.?1.:-1.); Control c; if(t>45. && t<72.) { c.go=.5; c.steer=std::fmod(t,9.)<2.?.6:0.; } if(t>80. && soort==2 && d.appel<=0. && d.gegeten==gegeten) d.appel=1.;
                const auto& h=d.Hem(); d.Kijkt(h.x-4.6*std::cos(oog),h.y-4.6*std::sin(oog),h.z+2.2); g.Step(c,F); d.Show(g,F); ++beelden; bool een=false; tijd+=F;
                for(int i=0;i<Wild::Vogels;i++) { const auto& o=w.vogels[size_t(i)]; if(!o.is) { had[i]=false; continue; } const auto& at=o.body.Where(); const bool hand=o.doet==Wild::Vlucht::Hand || (o.doet==Wild::Vlucht::Vliegt && o.straks==Wild::Vlucht::Hand); Need(o.doet!=Wild::Vlucht::Schouder,"nobody sits on his shoulder unasked"); een|=std::hypot(at.x-h.x,at.y-h.y)<34.; zit+=o.doet==Wild::Vlucht::Zit?F:0.; if(o.doet==Wild::Vlucht::Vliegt || o.doet==Wild::Vlucht::Kring) { vlieg+=F; if(g.Obstructed(o.x,o.y,o.z+.2,.05,.2)) { door+=F; if(loud && door<.5) std::printf("    bird %d %s flies through something at %.1f %.1f %.2f, to %.1f %.1f %.2f\n",i,Doet[int(o.doet)],o.x,o.y,o.z,o.tx,o.ty,o.tz); } }
                    if(!hand && o.clock>.05) { const double q=d.Lijn(at.x,at.y,at.z+.1); if(q<1.85) { ++dichtbij; if(loud && dichtbij<9) std::printf("    %.1f s: bird %d %s, %.2f m from the line\n",t,i,Doet[int(o.doet)],q); } if(q<kort) { kort=q; wie=std::string(Doet[int(o.doet)])+" "+std::to_string(i); } }
                    const dino::V3 nu{at.x,at.y,at.z}; if(had[i]) sprong=std::max(sprong,std::hypot(std::hypot(nu.x-was[i].x,nu.y-was[i].y),nu.z-was[i].z)/F); was[i]=nu; had[i]=true; }
                er+=een?F:0.; }
            opgegeten+=d.gegeten>gegeten; if(loud) std::printf("  at %.0f %.0f: birds near him %.0f%% of the time\n",X,Y,100.*er/tijd); };
        if(deel<0 || deel==0) kijk(-107.,284.,11.,2); if(deel<0 || deel==1) kijk(45.,873.,11.,2); if(deel<0 || deel==2) kijk(-715.,470.,23.,0); if(deel<0 || deel==3) kijk(Dieren::WeiX,Dieren::WeiY-20.,11.,1);
        std::printf("birds and the lens: %d places, nearest to the line %.2f m (%s), %d of %d pictures within it, somebody near him %.0f%% of the time, sat %.0f s; fastest in the picture %.0f m/s; ate from his hand %.0f of 2; flew %.0f s, %.2f s through something solid\n",plaatsen,kort,wie.c_str(),dichtbij,beelden,100.*er/tijd,zit,sprong,opgegeten,vlieg,door);
        Need(dichtbij*1000<beelden,"no bird between the lens and him"); Need(door<.03*vlieg,"round a trunk, over a wall"); Need(er>.5*tijd,"and still there are birds round him"); Need(opgegeten>=1. || deel>1,"one comes for the bite he holds out");
    }
    std::printf(poorV?"ISLAND_VOGELS_FAIL %d\n":"ISLAND_VOGELS_PASS\n",poorV); return poorV?1:0;
}
