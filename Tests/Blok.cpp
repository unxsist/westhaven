// The island of blocks without the engine: is it always the same island, can he get everywhere, does the light come out the same after digging as when it
// is made anew, does what he built come back, and does a wild child of hours never get stuck?      Blok [licht|bewaar|straal|bereik|lopen|wild <hours> <seed>|net]
#include "IslandBlokIn.h"
#include "IslandBlokOog.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <random>
#include <string>
using namespace island::blok;
static int bad=0;
static void Say(bool ok,const char* what,const std::string& more="") { std::printf("  %s %s%s%s\n",ok?"ok   ":"WRONG",what,more.empty()?"":": ",more.c_str()); if(!ok) ++bad; }
static std::string S(const char* f,double a=0.,double b=0.,double c=0.,double d=0.) { char t[200]; std::snprintf(t,sizeof t,f,a,b,c,d); return t; }
static double Klok() { return std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
static const Grond& Eiland() { static const Grond g=[] { Grond n; Bouw(n); return n; }(); return g; }

static void Licht()
{
    Grond g=Eiland(); Schijnsel s; double t=Klok(); s.Alles(g); std::printf("light of the whole island %.0f ms\n",Klok()-t);
    std::mt19937 r(7); int anders=0; double som=0.,ergst=0.; const int n=240; std::vector<bool> vuil;
    for(int q=0;q<n;q++) {
        const int i=int(r()%unsigned(Breed)),j=int(r()%unsigned(Breed)); int k=int(r()%50u); if(q%3) { k=Hoog-2; while(k>1 && !g.At(i,j,k)) --k; }
        const uint8_t nu[]={Lucht,Lucht,Steen,Lamp,KristalRoze,Glas,Blad,Water}; g.Zet(i,j,k,nu[r()%8u]);
        t=Klok(); std::fill(vuil.begin(),vuil.end(),false); s.Rond(g,{i,j,k},{i,j,k},vuil); const double d=Klok()-t; som+=d; ergst=std::max(ergst,d);
    }
    Schijnsel alles; alles.Alles(g); for(int k=0;k<Hoog;k++) for(int j=0;j<Breed;j++) for(int i=0;i<Breed;i++) anders+=s.At(i,j,k)!=alles.At(i,j,k);
    Say(anders==0,"the light after 240 changes is the light of an island made that way",S("%.0f cells differ; %.2f ms a change, %.2f at most",anders,som/n,ergst));
}

static void Bewaar()
{
    const Grond& a=Eiland(); Grond g=a; std::mt19937 r(3); const uint32_t merk=a.Merk();
    // The island he builds on is his: from the first package on it only changes on purpose. Whoever changes it reads what happens to a house of his that stands there, and then writes the new number here.
    Say(merk==0xd79e4f69u,"the island is still the one he builds on",S("mark %.0f, meant %.0f",double(merk),double(0xd79e4f69u)));
    { const std::string leeg=Pak(a.Alles(),g.Alles(),merk); std::vector<uint8_t> t=a.Alles(); int n=-1; uint32_t m=0; Say(Lees(leeg,t,&n,&m) && n==0 && m==merk && t==a.Alles() && leeg.size()<20,"an island he never touched is nothing to keep",S("%.0f bytes",double(leeg.size()))); }
    for(int z=9;z<14;z++) for(int y=50;y<58;y++) for(int x=70;x<80;x++) if(z==9 || x==70 || x==79 || y==50 || y==57) g.Zet(x,y,z+3,Plank);
    { const std::string huis=Pak(a.Alles(),g.Alles(),merk); std::vector<uint8_t> t=a.Alles(); int n=0; const bool goed=Lees(huis,t,&n); Say(goed && t==g.Alles(),"a house comes back",S("%.0f blocks in %.0f bytes",n,double(huis.size()))); }
    for(int q=0;q<60000;q++) g.Zet(int(r()%192u),int(r()%192u),int(r()%64u),uint8_t(r()%unsigned(Soorten)));
    double t0=Klok(); const std::string veel=Pak(a.Alles(),g.Alles(),merk); const double pak=Klok()-t0; std::vector<uint8_t> t=a.Alles(); int n=0; t0=Klok(); const bool goed=Lees(veel,t,&n); 
    Say(goed && t==g.Alles(),"sixty thousand changes come back",S("%.0f kB, written in %.0f ms, read in %.0f ms",double(veel.size())/1024.,pak,Klok()-t0));
    int gemist=0,geraakt=0; for(int q=0;q<400;q++) { std::string kapot=veel; if(q%2) kapot.resize(r()%kapot.size()); else kapot[r()%kapot.size()]^=char(1+r()%255u); std::vector<uint8_t> u=a.Alles(); if(Lees(kapot,u)) ++gemist; geraakt+=u!=a.Alles(); }
    Say(!gemist && !geraakt,"a broken file is seen and changes nothing",S("400 tries, %.0f missed",gemist));
    { std::vector<uint8_t> u=a.Alles(); Say(!Lees("",u) && !Lees("BLOK1\n",u) && !Lees(std::string(4000,'\0'),u) && u==a.Alles(),"empty, cut off and full of zeros"); }
}

static void Stralen()
{
    const Grond& g=Eiland(); std::mt19937 r(5); std::uniform_real_distribution<double> d(-1.,1.); int fout=0,raak=0; double t=Klok();
    for(int q=0;q<20000;q++) {
        const double x=96.+90.*d(r),y=96.+90.*d(r),z=20.+20.*d(r); double a=d(r),b=d(r),c=d(r); const double l=std::sqrt(a*a+b*b+c*c)+1.e-9; a/=l; b/=l; c/=l;
        if(g.Vast(int(x),int(y),int(z+3.))) continue;
        const Raak h=Straal(g,x,y,z,a,b,c,30.,false); double eerst=99.; for(double s=0.;s<30.;s+=.01) { const int i=int(std::floor(x+a*s)),j=int(std::floor(y+b*s)),k=int(std::floor(z+c*s+3.)); if(k<0) break; const Aard& v=Van(g.At(i,j,k)); if(v.Vast() && v.vorm!=Vorm::Paal && !(v.vorm==Vorm::Half && z+c*s+3.-k>.5)) { eerst=s; break; } }
        if(h.is && Van(g.At(h.cel)).vorm==Vorm::Paal) continue;
        raak+=h.is; fout+=h.is?h.ver>eerst+.03 || !g.Vast(int(std::floor(x+a*(h.ver+1.e-6))),int(std::floor(y+b*(h.ver+1.e-6))),int(std::floor(z+c*(h.ver+1.e-6)+3.))):eerst<29.9;
        if(h.is && h.ver>0. && std::abs(h.voor.i-h.cel.i)+std::abs(h.voor.j-h.cel.j)+std::abs(h.voor.k-h.cel.k)!=1) ++fout;
    }
    Say(fout<4,"pointing finds the first block on the line",S("%.0f hits, %.0f wrong, %.1f us each",raak,fout,(Klok()-t)));
}

// Where can he get on foot from the gate, without a jump and without digging? Every place and every chest has to be in it.
static void Bereik()
{
    const Grond& g=Eiland(); std::vector<int> van(size_t(Cellen),-1); std::deque<int> rij; const Oord& p=Waar("poort");
    const auto sta=[&](int i,int j,int k) { return k>0 && !g.Vast(i,j,k) && !g.Vast(i,j,k+1) && (Van(g.At(i,j,k-1)).Vast() || Van(g.At(i,j,k)).vorm==Vorm::Half || g.Nat(i,j,k)); };      // k: the cell of his feet
    const auto vrij=[&](int i,int j,int k) { const Aard& a=Van(g.At(i,j,k)); return !a.Vast() || a.vorm==Vorm::Half; };
    const int s0=Plek(int(p.x),int(p.y),int(p.z+3.)); van[size_t(s0)]=s0; rij.push_back(s0);
    while(!rij.empty()) {
        const int q=rij.front(); rij.pop_front(); const Cel c=Uit(q);
        const auto ga=[&](int i,int j,int k) { if(!Binnen(i,j,k)) return; int& v=van[size_t(Plek(i,j,k))]; if(v<0) { v=q; rij.push_back(Plek(i,j,k)); } };
        if(g.Nat(c.i,c.j,c.k)) { if(g.Nat(c.i,c.j,c.k+1)) ga(c.i,c.j,c.k+1); if(g.Nat(c.i,c.j,c.k-1)) ga(c.i,c.j,c.k-1); }
        for(int d=0;d<4;d++) {
            const int i=c.i+(d==0)-(d==1),j=c.j+(d==2)-(d==3); if(i<0 || j<0 || i>=Breed || j>=Breed) continue;
            if(vrij(i,j,c.k) && vrij(i,j,c.k+1)) { int k=c.k; while(k>0 && !g.Nat(i,j,k) && !Van(g.At(i,j,k-1)).Vast() && Van(g.At(i,j,k)).vorm!=Vorm::Half) --k; ga(i,j,k); }
            else if(!vrij(i,j,c.k) && Van(g.At(i,j,c.k)).vorm!=Vorm::Paal && vrij(i,j,c.k+1) && vrij(i,j,c.k+2)) ga(i,j,c.k+1);
        }
        (void)sta;
    }
    const auto dicht=[&](double x,double y,double z,double r) { double best=99.; for(int k=0;k<Hoog;k++) for(int j=int(y-r);j<=int(y+r);j++) for(int i=int(x-r);i<=int(x+r);i++) if(Binnen(i,j,k) && van[size_t(Plek(i,j,k))]>=0) best=std::min(best,std::sqrt((i+.5-x)*(i+.5-x)+(j+.5-y)*(j+.5-y)+(k-3.-z)*(k-3.-z))); return best; };
    for(const Oord& o:Oorden()) { const double d=dicht(o.x,o.y,o.z,3.); int lang=0; if(d<1.5) { int q=Plek(int(o.x),int(o.y),int(std::lround(o.z))+3); for(;q>=0 && van[size_t(q)]>=0 && van[size_t(q)]!=q && lang<5000;q=van[size_t(q)]) ++lang; } Say(d<1.5,"on foot from the gate",std::string(o.id)+S(" (%.0f steps, %.1f m off)",lang,d)); }
    int kist=0,niet=0; std::string waar; for(int q=0;q<Cellen;q++) if(g.Alles()[size_t(q)]==Kist) { const Cel c=Uit(q); ++kist; if(dicht(c.i+.5,c.j+.5,c.k-3.,2.)>2.) { ++niet; waar+=S(" (%.0f,%.0f,%.0f)",c.i,c.j,c.k-3.); } }
    Say(!niet,"every chest can be reached",S("%.0f chests, %.0f not",kist,niet)+waar);
}

// A walk along points, with the keys only: does he get there, how smoothly, and is he never inside anything?
struct Wandel { double tijd=0.,op=0.,hap=0.; bool er=false; Voeten v; };
static Wandel Ga(const Grond& g,Voeten v,const std::vector<std::array<double,2>>& weg,double pas,double max_)
{
    Wandel u; double vorig=v.z,vs=0.; for(const auto& p:weg) { double t=0.; while(std::hypot(p[0]-v.x,p[1]-v.y)>.45) { const double d=std::hypot(p[0]-v.x,p[1]-v.y); Wil w; w.vx=(p[0]-v.x)/d*pas; w.vy=(p[1]-v.y)/d*pas; Loop(g,v,w,1./120.); t+=1./120.; const double s=(v.z-vorig)*120.; if(!v.los) { u.op=std::max(u.op,std::abs(s)); u.hap=std::max(u.hap,std::abs(s-vs)); } vs=s; vorig=v.z; if(t>max_) { u.v=v; u.tijd+=t; return u; } } u.tijd+=t; }
    u.er=true; u.v=v; return u;
}
static Voeten Zet(const Grond& g,double x,double y,double z) { Voeten v; v.x=x; v.y=y; v.z=z; v.z=v.grond=Stahoogte(g,x,y,z+.4); return v; }

// The faces that are drawn: exactly those between something solid and something he can look through, the right way out, and how many there are.
static void Naaien()
{
    const Grond& g=Eiland(); Schijnsel s; s.Alles(g); size_t vol=0,gaten=0,nat=0,meest=0,stukken=0; double langst=0.,som=0.,opp=0.; int om=0,buiten=0; Net n;
    for(int k=0;k<StukH;k++) for(int j=0;j<StukB;j++) for(int i=0;i<StukB;i++) {
        const double t=Klok(); Naai(g,s,i,j,k,n); const double d=Klok()-t; som+=d; langst=std::max(langst,d); vol+=n.vol.punt.size()/4; gaten+=n.gaten.punt.size()/4; nat+=n.nat.punt.size()/4; meest=std::max(meest,n.vol.punt.size()/4); stukken+=!n.vol.punt.empty() || !n.gaten.punt.empty() || !n.nat.punt.empty();
        for(const Laag* l:{&n.vol,&n.gaten,&n.nat}) for(size_t q=0;q+2<l->hoek.size();q+=3) {
            const Punt &a=l->punt[size_t(l->hoek[q])],&b=l->punt[size_t(l->hoek[q+1])],&c=l->punt[size_t(l->hoek[q+2])]; const double ux=b.x-a.x,uy=b.y-a.y,uz=b.z-a.z,vx=c.x-a.x,vy=c.y-a.y,vz=c.z-a.z,nx=uy*vz-uz*vy,ny=uz*vx-ux*vz,nz=ux*vy-uy*vx;
            if(l==&n.vol) opp+=std::sqrt(nx*nx+ny*ny+nz*nz)*.5;
            const double uit[7][3]={{0,0,1},{0,0,-1},{1,0,0},{-1,0,0},{0,1,0},{0,-1,0},{0,0,0}}; if(a.kant<6 && nx*uit[a.kant][0]+ny*uit[a.kant][1]+nz*uit[a.kant][2]<=0.) ++om;
            for(const Punt* p:{&a,&b,&c}) if(p->x<i*16-.3 || p->x>i*16+16.3 || p->y<j*16-.3 || p->y>j*16+16.3 || p->z<Onder+k*16-.01 || p->z>Onder+k*16+16.01) ++buiten;
        }
    }
    double moet=0.; for(int q=0;q<Cellen;q++) { const Cel c=Uit(q); const Aard& a=Van(g.At(c)); if(!a.Dicht()) continue; const int zij[6][3]={{0,0,1},{0,0,-1},{1,0,0},{-1,0,0},{0,1,0},{0,-1,0}}; for(const auto& z:zij) if(!Van(g.At(c.i+z[0],c.j+z[1],c.k+z[2])).Dicht()) moet+=1.; }
    double klein=0.; for(int q=0;q<Cellen;q++) { const Vorm v=Van(g.Alles()[size_t(q)]).vorm; klein+=v==Vorm::Half?3.:v==Vorm::Paal?2.5:g.Alles()[size_t(q)]==Lava?3.:0.; }
    Say(opp>=moet && opp<=moet+klein,"every face that shows is drawn, once",S("%.0f m2 of %.0f and small things",opp,moet)); Say(!om,"all of them look outwards",S("%.0f the wrong way",om)); Say(!buiten,"nothing reaches out of its piece",S("%.0f",buiten));
    Say(langst<8.,"drawing a piece anew",S("%.2f ms at most, %.2f on average, the whole island %.0f ms",langst,som/Stukken,som));
    std::printf("faces: %zu solid, %zu with holes, %zu wet, in %zu pieces; %zu in the fullest\n",vol,gaten,nat,stukken,meest);
}

// The lens: through the mine and up the rainbow, and beside a wild child: never in a block, and never a jerk that he sees.
static void Kijken()
{
    const Grond& g=Eiland(); const auto InRots=[&](const Oog& o) { const int i=int(std::floor(o.x)),j=int(std::floor(o.y)),k=int(std::floor(o.z-Onder)); return g.Vast(i,j,k) && Van(g.At(i,j,k)).vorm!=Vorm::Paal && Van(g.At(i,j,k)).vorm!=Vorm::Half && !Slank(g,i,j,k) && !Luifel(g,i,j,k); };
    const auto loop=[&](const char* naam,Voeten v,const std::vector<std::array<double,2>>& weg,double pas,double kijk) {
        Oog o; int sprong=0; double snelst=0.,draai=0.,yaw=0.,ergst=0.,binnen=0.,dichtst=99.,schok=0.,vx=0.,vy=0.,vz=0.,wx=0.,wy=0.,wz=0.,som=0.; int n=0,in=0; bool begin=true; const double dt=1./60.; std::string waar,daar;
        for(const auto& p:weg) { double t=0.; while(std::hypot(p[0]-v.x,p[1]-v.y)>.45 && t<30.) {
            const double d=std::hypot(p[0]-v.x,p[1]-v.y),doel=std::atan2(p[1]-v.y,p[0]-v.x); if(begin) yaw=doel; double af=doel-yaw; af-=6.283185307*std::floor(af/6.283185307+.5); draai+=(af*9.-6.*draai)*dt; yaw+=draai*dt;
            Wil w; w.vx=(p[0]-v.x)/d*pas; w.vy=(p[1]-v.y)/d*pas; Loop(g,v,w,dt*.5); Loop(g,v,w,dt*.5); t+=dt;
            const double ox=o.x,oy=o.y,oz=o.z,over=o.ver; o.Stap(g,v.x,v.y,v.z,yaw,kijk,1.,dt); ++n; in+=InRots(o); if(!begin) { sprong+=over-o.ver>.35; if(over-o.ver>.35 && std::getenv("BLOKOOG")) std::printf("      snap at %.2f %.2f %.2f yaw %.2f: %.2f to %.2f, lens %.2f %.2f %.2f zij %.2f hoog %.2f\n",v.x,v.y,v.z,yaw,over,o.ver,o.x,o.y,o.z,o.zij,o.hoog); if(over-o.ver>snelst) { snelst=over-o.ver; daar=S(" (closest step at %.1f %.1f %.1f)",v.x,v.y,v.z); } } dichtst=std::min(dichtst,o.ver); som+=o.ver;
            if(!begin) { const double nx=(o.x-ox)/dt,ny=(o.y-oy)/dt,nz=(o.z-oz)/dt; ergst=std::max(ergst,std::sqrt(nx*nx+ny*ny+nz*nz)); if(n>3) { const double sch=std::sqrt((nx-vx)*(nx-vx)+(ny-vy)*(ny-vy)+(nz-vz)*(nz-vz)); if(sch>schok) { schok=sch; waar=S(" at %.1f %.1f %.1f",v.x,v.y,v.z)+S(" ver %.2f zij %.2f hoog %.2f",o.ver,o.zij,o.hoog); } } vx=nx; vy=ny; vz=nz; } begin=false; (void)wx; (void)wy; (void)wz; (void)binnen; } }
        Say(!in && sprong<3 && snelst<.6,(std::string("the lens ")+naam).c_str(),S("%.1f m behind him, %.1f at the nearest, never faster than %.1f m/s",som/std::max(1,n),dichtst,ergst)+S(", %.1f m/s of a jerk at most",schok)+waar+S("; closer by %.2f m a picture at most, %.0f snaps",snelst,sprong)+daar); };
    loop("through the mine",Zet(g,97.,61.,10.),{{101.5,60.},{109.,58.5},{114.,52.5},{119.,46.5},{124.,47.5},{128.,51.}},4.,-.15);
    loop("up the rainbow",Zet(g,36.,111.,9.),{{42.,111.},{52.,107.},{62.,103.5},{75.,100.},{99.,98.5},{99.,93.}},5.,-.2);
    loop("over the square",Zet(g,Waar("poort").x,Waar("poort").y,Waar("poort").z),{{47.,79.},{57.,79.},{62.,84.5},{74.,82.}},5.,-.2);
    // Anywhere, whatever he does with the mouse: never in rock.
    std::mt19937 r(9); std::uniform_real_distribution<double> u(0.,1.); int in=0,n=0; double t=0.; for(int q=0;q<400;q++) { const double x=8.+176.*u(r),y=8.+176.*u(r); double z=Stahoogte(g,x,y,-2.+40.*u(r)); if(z<-3. || !Past(g,x,y,z+.02)) continue; Oog o; double yaw=6.28*u(r),pitch=0.; for(int k=0;k<200;k++) { yaw+=(u(r)-.5)*.3; pitch=std::max(-1.35,std::min(.9,pitch+(u(r)-.5)*.2)); const double t0=Klok(); o.Stap(g,x,y,z,yaw,pitch,1.,1./60.); t+=Klok()-t0; ++n; in+=InRots(o); } }
    Say(!in,"looking round anywhere the lens is never in a block",S("%.0f pictures, %.0f in rock, %.0f us each",n,in,t*1000./std::max(1,n)));
    // He stands still and so does the mouse: then the lens stands still as well, wherever he is.
    int plekken=0,zoekt=0,erin=0; std::string waar; for(int q=0;q<1600;q++) {
        const double x=q%4?8.+176.*u(r):60.+3.*u(r)+q%7,y=q%4?8.+176.*u(r):90.+8.*u(r); double z=Stahoogte(g,x,y,-2.+40.*u(r)); if(z<-3. || !Past(g,x,y,z+.02)) continue;
        Oog o; const double yaw=6.28*u(r),pitch=-1.1+1.5*u(r); double meest=0.; for(int k=0;k<420;k++) { const double ox=o.x,oy=o.y,oz=o.z; o.Stap(g,x,y,z,yaw+(k<40?.02*(40-k):0.),pitch,1.,1./60.); if(k>300) meest=std::max(meest,std::sqrt((o.x-ox)*(o.x-ox)+(o.y-oy)*(o.y-oy)+(o.z-oz)*(o.z-oz))); }
        ++plekken; if(meest>.002) { if(!zoekt++) waar=S(", for one at %.2f %.2f %.2f yaw %.2f",x,y,z,yaw)+S(" pitch %.2f: %.3f m",pitch,meest); } erin+=Vrij(g,o.x,o.y,o.z,0.,0.,1.,.01,.06,1)<=0.;
    }
    Say(!zoekt && erin<plekken/100,"when he stands still the lens stands still",S("%.0f places, %.0f times it kept on searching, %.0f times it rests in something",plekken,zoekt,erin)+waar);
    // With dry eyes the lens is dry as well: round the fountain, along the lake and on the beach, whichever way he looks.
    int nat=0,droog=0,ruk=0; double los=0.; std::string daarnat; for(int q=0;q<1500;q++) {
        const int wat=q%3; const double x=wat==0?38.+24.*u(r):wat==1?74.+46.*u(r):8.+176.*u(r),y=wat==0?74.+22.*u(r):wat==1?80.+36.*u(r):8.+176.*u(r); double z=Stahoogte(g,x,y,wat==2?1.:10.); if(z<-1. || !Past(g,x,y,z+.02)) continue;
        const double sp=Spiegel(g,x,y,z+.3); if(sp>z+.9) z=sp-1.;
        Oog o; double yaw=6.28*u(r),pitch=-.7+1.*u(r); for(int k=0;k<240;k++) { if(k<120) yaw+=.03; const double ov=o.ver; o.Stap(g,x,y,z,yaw,pitch,1.,1./60.); if(k && ov-o.ver>.35) { if(++ruk%20==1 && std::getenv("BLOKRUK")) std::printf("      jerk %.2f -> %.2f at %.2f %.2f %.2f yaw %.2f pitch %.2f\n",ov,o.ver,x,y,z,yaw,pitch); } if(k) los=std::max(los,ov-o.ver); if(k>=180 || k%10==0) { ++droog; if(g.Nat(int(std::floor(o.x)),int(std::floor(o.y)),int(std::floor(o.z-Onder)))) { if(!nat++) daarnat=S(", for one at %.2f %.2f %.2f yaw %.2f",x,y,z,yaw)+S(" pitch %.2f picture %.0f",pitch,k); } } }
    }
    Say(nat<droog/200,"with dry eyes the lens is dry",S("%.0f of %.0f pictures under water; closer by %.2f m a picture at most, %.0f times more than .35",nat,droog,los,ruk)+daarnat);
    // Under an awning, a branch or behind a trunk: when he stays there for two seconds the lens sees him, not the back of the cloth.
    int dakjes=0,kwijt=0; double kort=0.; std::string daarkwijt; for(int q=0;q<9000;q++) {
        const double x=q%3?8.+176.*u(r):40.+24.*u(r),y=q%3?8.+176.*u(r):72.+25.*u(r),z=Stahoogte(g,x,y,q%3?-1.+40.*u(r):9.4); if(z<0. || !Past(g,x,y,z+.02)) continue;
        const int i=int(std::floor(x)),j=int(std::floor(y)),k=int(std::floor(z-Onder)); bool dak=false; for(int h=2;h<5;h++) dak|=Luifel(g,i,j,k+h) && Van(g.At(i,j,k+h)).Vast(); if(!dak) continue;
        Oog o; const double yaw=6.28*u(r),pitch=-.5+.6*u(r); for(int n1=0;n1<200;n1++) o.Stap(g,x,y,z,yaw,pitch,1.,1./60.);
        // From the lens to his head and to his chest: one of the two has to be free.
        const auto ziet=[&](double h) { const double ex=o.x-x,ey=o.y-y,ez=o.z-z-h,l=std::sqrt(ex*ex+ey*ey+ez*ez); return l<.3 || Vrij(g,x,y,z+h,ex,ey,ez,l,.03,1)>=l-.06; };
        ++dakjes; kort+=o.ver; if(!ziet(1.35) && !ziet(1.) && !ziet(1.6)) { if(kwijt++<3) daarkwijt+=S(" (%.2f %.2f %.2f",x,y,z)+S(" yaw %.2f pitch %.2f: %.2f behind)",yaw,pitch,o.ver); }
    }
    Say(dakjes>200 && kwijt<=dakjes/50,"under an awning the lens sees him",S("%.0f places, %.0f times not, %.1f m behind him",dakjes,kwijt,kort/std::max(1,dakjes))+daarkwijt);
    // Nowhere on the island as it comes does he get, on foot, to where all he sees is a wall: every place where he can stand has a side to look from.
    int stand=0,blind=0; std::string daarblind; for(int j=6;j<186;j+=1) for(int i=6;i<186;i+=1) for(double top=44.;top>-2.;) {
        const double x=i+.5,y=j+.5,z=Stahoogte(g,x,y,top); if(z<0.) break; top=z-1.6; if(!Past(g,x,y,z+.02) || !(Past(g,x+1.,y,z+.02) || Past(g,x-1.,y,z+.02) || Past(g,x,y+1.,z+.02) || Past(g,x,y-1.,z+.02) || Past(g,x+1.,y,z+1.02) || Past(g,x-1.,y,z+1.02) || Past(g,x,y+1.,z+1.02) || Past(g,x,y-1.,z+1.02))) continue;
        double best=0.; for(int h=0;h<8 && best<1.;h++) { Oog o; for(int k=0;k<2;k++) o.Stap(g,x,y,z,h*.7853981634,-.2,1.,1./60.); best=std::max(best,o.ver); } ++stand; if(best<1.) { if(blind++<30) daarblind+=S(" (%.0f %.0f %.1f: %.1f)",i,j,z,best); }
    }
    Say(blind<30,"nowhere to stand with only a wall to see",S("%.0f of %.0f places",blind,stand)+daarblind);
}

static void Lopen()
{
    const Grond& g=Eiland(); const Oord& p=Waar("poort");
    { Wandel w=Ga(g,Zet(g,p.x,p.y,p.z),{{47.,79.},{57.,79.},{62.,84.5},{74.,82.}},5.,20.); Say(w.er,"from the gate over the square to the road",S("%.0f s, z %.1f, at %.0f, %.0f",w.tijd,w.v.z,w.v.x,w.v.y)); }
    { Wandel w=Ga(g,Zet(g,36.,111.,9.),{{42.,111.},{52.,107.},{62.,103.5},{75.,100.},{99.,98.5},{99.,93.}},5.,40.); Say(w.er && w.v.z>40.,"up the rainbow to the island in the sky",S("%.0f s, z %.1f at %.0f, %.0f",w.tijd,w.v.z,w.v.x,w.v.y)+S(", height changes %.1f m/s at most",w.op)); }
    { Wandel w=Ga(g,Zet(g,2.5,85.,1.),{{20.,85.},{40.,84.5}},8.2,40.); Say(w.er,"running from the jetty to the gate",S("%.0f s, height changes %.1f m/s at most, at %.0f, %.0f",w.tijd,w.op,w.v.x,w.v.y)); }
    { Wandel w=Ga(g,Zet(g,97.,61.,10.),{{101.5,60.},{109.,58.5},{114.,52.5},{119.,46.5},{124.,47.5},{128.,51.}},4.,30.); Say(w.er && w.v.z<4.5,"through the mine into the hall",S("%.0f s, z %.1f at %.0f, %.0f",w.tijd,w.v.z,w.v.x,w.v.y)); }
    // The slide of ice: he sits down at the top and comes out by the lake without pressing anything.
    { Voeten v=Zet(g,134.5,56.5,45.); double t=0.,snel=0.; Wil w; w.vx=3.; for(;t<90.;t+=1./120.) { Loop(g,v,w,1./120.); if(v.glij>.9) w=Wil{}; snel=std::max(snel,std::hypot(v.vx,v.vy)); if(v.zwemt) break; } Say(v.zwemt,"down the slide of ice",S("%.0f s, %.1f m/s at most, ends at %.0f, %.0f",t,snel,v.x,v.y)+S(" on %.1f",v.z)); }
    // Out of the lake by himself, and up the waterfall.
    { Voeten v; v.x=98.; v.y=98.; v.z=6.; Wil w; w.vx=-3.; double t=0.; for(;t<30. && !(v.x<79. && !v.zwemt);t+=1./120.) Loop(g,v,w,1./120.); Say(t<30.,"swims to the bank and climbs out",S("%.0f s",t)); }
    // Under water he goes on swimming, also over the steps of the bottom: not half a second on foot down there.
    { std::mt19937 r(5); std::uniform_real_distribution<double> u(0.,1.); int wissel=0,nat=0,kwam=0; for(int q=0;q<60;q++) { Voeten v; v.x=88.+22.*u(r); v.y=92.+20.*u(r); v.z=4.+3.*u(r); if(!Past(g,v.x,v.y,v.z+.02)) continue; double hoek=0.; Wil w; double z0=v.z;
        for(int n=0;n<2400;n++) { if(n%150==0) { hoek=6.28*u(r); w.op=u(r)<.6?-1.:u(r)<.5?0.:1.; z0=v.z; } w.vx=3.*std::cos(hoek); w.vy=3.*std::sin(hoek); const bool zwom=v.zwemt; Loop(g,v,w,1./120.); const bool diep=Spiegel(g,v.x,v.y,v.z+.3)-v.z>1.2; nat+=diep; wissel+=zwom && !v.zwemt && diep && v.water-v.grond>1.; if(n%150==149) kwam+=v.z>z0+.8; } }
      Say(nat>40000 && wissel<3,"over the bottom of the lake he keeps swimming",S("%.0f s under water, %.0f times on foot for a moment, up over a step %.0f times",nat/120.,wissel,kwam)); }
    // Lava: a hop, and dry land.
    { Voeten v; v.x=155.5; v.y=71.; v.z=6.; v.los=true; double t=0.; int hops=0; for(;t<6.;t+=1./120.) { Loop(g,v,Wil{},1./120.); hops+=(v.stoot&Heet)!=0; } Say(hops>0 && g.At(int(v.x),int(v.y),int(v.z+3.1))!=Lava && !v.los,"lava lifts him out",S("%.0f hops, stands on %.1f at %.0f, %.0f",hops,v.z,v.x,v.y)); }
    // Two high stops him, two high with a jump does not, three high always.
    for(int h=1;h<=3;h++) { Grond m=g; for(int y=50;y<60;y++) for(int q=0;q<h;q++) for(int x=84;x<88;x++) m.Zet(x,y,Waar("weide").z+3+q,Steen); for(int y=50;y<60;y++) for(int x=76;x<84;x++) for(int k=0;k<8;k++) m.Zet(x,y,int(Waar("weide").z)+3+k-1,k?uint8_t(Lucht):uint8_t(Gras));
        for(bool spring:{false,true}) { Voeten v=Zet(m,78.,55.,9.); Wil w; w.vx=5.; double t=0.; for(;t<4.;t+=1./120.) { w.spring=spring && !v.los && v.x>82.3; Loop(m,v,w,1./120.); } const bool er=v.x>85.; Say(er==(h==1 || (h==2 && spring)),h==1?"one block: up by himself":h==2?"two blocks: only with a jump":"three blocks: never",S(spring?"jumping, ends at %.1f, z %.1f":"walking, ends at %.1f, z %.1f",v.x,v.z)); } }
}

// A wild child: runs, jumps, digs and builds without looking, for hours. He may never sit inside a block, never fall out of the world, and when he pushes in
// every direction and does not get away, that has to be a hole he dug himself, from which he can dig himself out.
static int ci0(double q) { return int(std::floor(q)); }
static void Wild(double uren,unsigned zaad,bool bouwt=true)
{
    Grond g=Eiland(); std::mt19937 r(zaad); std::uniform_real_distribution<double> u(0.,1.); Voeten v=Zet(g,41.5,84.5,9.);
    double hoek=0.,pas=5.,tot=0.,binnen=0.,ergst=0.; int graaf=0,bouw=0,sprongen=0,vast=0,vrij=0,uit=0; double ax=v.x,ay=v.y,az=v.z,zat=0.,vorig=v.z,hapje=0.; long n=0; int praat=0; bool spring=false; double op=0.,duw=0.,hangt=0.; int hing=0;
    const long einde=long(uren*3600.*60.);
    for(;n<einde;n++) {
        // Without building he is somewhere else every half minute, on the island as it comes.
        if(!bouwt && n%1800==0) for(int q=0;q<50;q++) { const double x=6.+180.*u(r),y=6.+180.*u(r),z=Stahoogte(g,x,y,45.*u(r)); if(z>.5 && Past(g,x,y,z+.02)) { v=Zet(g,x,y,z); ax=x; ay=y; az=z; zat=duw=hangt=0.; break; } }
        if(tot<=0.) { tot=.3+3.*u(r)*u(r); hoek=6.2831853*u(r); pas=u(r)<.15?0.:u(r)<.5?8.2:4.; op=u(r)<.3?1.:u(r)<.2?-1.:0.; }
        tot-=1./60.; spring=u(r)<.02; sprongen+=spring;
        if(bouwt && u(r)<.05) { // digs or builds where he looks, or right where he stands
            const double a=hoek+(u(r)-.5)*2.,p=-1.4+2.*u(r); const Raak h=Straal(g,v.x,v.y,v.z+1.5,std::cos(a)*std::cos(p),std::sin(a)*std::cos(p),std::sin(p),5.);
            if(h.is) { if(u(r)<.55) { if(g.At(h.cel)!=Bodem) { g.Zet(h.cel.i,h.cel.j,h.cel.k,Lucht); ++graaf; } } else { const uint8_t s=uint8_t(1+r()%unsigned(Soorten-1)); if(Binnen(h.voor.i,h.voor.j,h.voor.k)) { g.Zet(h.voor.i,h.voor.j,h.voor.k,s==Bodem?uint8_t(Steen):s); ++bouw; } } }
        }
        Wil w; w.vx=std::cos(hoek)*pas; w.vy=std::sin(hoek)*pas; w.op=op; w.houdt=op>0.;
        int al=0; const double z0=v.z,hx=v.x,hy=v.y; const bool liep=!v.los && !v.zwemt; for(int q=0;q<2;q++) { w.spring=spring && !q; Loop(g,v,w,1./120.); al|=v.stoot; uit+=(v.stoot&Los)!=0; } (void)vorig;
        // (Not when a block was put right into his body: that takes a quarter of a second to get out of.)
        bool erin=false; for(int k=int(std::floor(v.z+.05-Onder));k<=int(std::floor(v.z+Lang-Onder));k++) erin|=Van(g.At(ci0(v.x),ci0(v.y),k)).Vast();
        if(v.los && !erin && std::abs(v.x-hx)+std::abs(v.y-hy)+std::abs(v.z-z0)<1.e-5) { hangt+=1./60.; if(hangt>.09 && hangt<.11) { if(++hing<400 && std::getenv("BLOKHANG")) std::printf("     hangs at %.3f %.3f %.3f after %.1f s, vz %.1f klem %.2f past %d in %s under %s\n",v.x,v.y,v.z,n/60.,v.vz,v.klem,Past(g,v.x,v.y,v.z+.02),Van(g.At(ci0(v.x),ci0(v.y),ci0(v.z+3.02))).id,Van(g.At(ci0(v.x),ci0(v.y),ci0(v.z+2.9))).id); } } else hangt=0.;
        if(liep && !v.los && !v.zwemt && !(al&(Los|Op))) { if(std::abs(v.z-z0)>.36 && ++praat<4) std::printf("     height %.2f -> %.2f at %.2f %.2f, level %.2f, what %d, in %s\n",z0,v.z,v.x,v.y,v.grond,al,Van(g.At(int(v.x),int(v.y),int(v.z+3.))).id); hapje=std::max(hapje,std::abs(v.z-z0)); }
        v.x=std::clamp(v.x,-3.,Breed+3.); v.y=std::clamp(v.y,-3.,Breed+3.); v.z=std::max(v.z,-25.);
        if(!std::isfinite(v.x+v.y+v.z) || v.z<-40. || v.z>90.) { Say(false,"stays in the world",S("at %.0f, %.0f, %.1f after %.0f s",v.x,v.y,v.z,n/60.)); return; }
        const int ci=int(std::floor(v.x)),cj=int(std::floor(v.y)); const Aard& in=Van(g.At(ci,cj,int(std::floor(v.z+1.-Onder)))); if(in.Vast() && in.vorm!=Vorm::Paal && in.vorm!=Vorm::Half) { binnen+=1./60.; ergst=std::max(ergst,binnen); if(binnen>.5 && ++praat<6) std::printf("     inside %s at %.2f %.2f %.2f level %.2f off the ground %d swims %d v %.1f\n",in.id,v.x,v.y,v.z,v.grond,v.los,v.zwemt,v.vz); } else binnen=0.;
        // Getting on?
        if(std::hypot(v.x-ax,v.y-ay)>1.2 || std::abs(v.z-az)>1.2) { ax=v.x; ay=v.y; az=v.z; zat=duw=0.; } else { zat+=1./60.; if(pas>0.) duw+=1./60.; }
        if(duw>25.) { // walled in? Two high on all four sides, or a lid.
            int open=0; for(int d=0;d<4;d++) { const int i=ci+(d==0)-(d==1),j=cj+(d==2)-(d==3),k=int(std::floor(v.z+.02-Onder)); const auto h=[&](int q) { return Van(g.At(i,j,q)).Vast(); }; open+=(!h(k) && !h(k+1)) || (!h(k+1) && !h(k+2) && !Van(g.At(ci,cj,k+2)).Vast()); }
            if(open) { ++vast; if(vast<4) std::printf("     stuck? at %.2f %.2f %.2f after %.0f s, %d ways open, seed %u\n",v.x,v.y,v.z,n/60.,open,zaad); }
            // He digs himself out, as a child would: what is before him, at the height of his feet and his head.
            for(int k=0;k<3;k++) { const int i=ci+(int(r()%3u)-1),j=cj+(int(r()%3u)-1),q=int(std::floor(v.z+.1-Onder))+k; if(g.At(i,j,q)!=Bodem) g.Zet(i,j,q,Lucht); } ++vrij; duw=15.; if(zat>240.) { Say(false,"gets away again",S("at %.1f, %.1f, %.1f",v.x,v.y,v.z)); return; }
        }
    }
    std::printf("wild child %u: %.1f h, dug %d, built %d, jumped %d, freed by itself %d, dug himself out %d\n",zaad,uren,graaf,bouw,sprongen,uit,vrij);
    Say(ergst<1.2,"never longer than a moment inside a block",S("%.2f s at most",ergst)); Say(vast==0,"never stuck where there is a way",S("%.0f times",vast)); Say(hing<=(bouwt?12.:2.)*uren,"he does not hang in the air",S("%.0f times",hing)); Say(hapje<.36,"his height never jumps on foot",S("%.2f m in a sixtieth at most",hapje));
}

int main(int n,char** v)
{
    const std::string w=n>1?v[1]:"";
    double t=Klok(); const Grond& g=Eiland(); std::printf("the island in %.0f ms, mark %08x\n",Klok()-t,g.Merk());
    if(w.empty()) { Grond h; Bouw(h); Say(h.Alles()==g.Alles(),"twice the same island"); }
    if(w.empty() || w=="licht") Licht();
    if(w.empty() || w=="bewaar") Bewaar();
    if(w.empty() || w=="straal") Stralen();
    if(w.empty() || w=="net") Naaien();
    if(w.empty() || w=="oog") Kijken();
    if(w.empty() || w=="bereik") Bereik();
    if(w.empty() || w=="lopen") Lopen();
    if(w=="wild" || w=="zwerf") Wild(n>2?std::atof(v[2]):1.,n>3?unsigned(std::atoi(v[3])):1u,w=="wild");
    if(w.empty()) { for(unsigned z=1;z<4;z++) Wild(.5,z); Wild(2.,9,false); }
    std::printf(bad?"%d WRONG\n":"all good\n",bad); return bad?1:0;
}
