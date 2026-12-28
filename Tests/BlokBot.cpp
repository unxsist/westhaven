// Bouwbot on the island of blocks (IslandBlokBot.cpp, IslandBlokPlan.cpp): what he builds can be walked into and up to its top, it finds a good place anywhere, it is there as it was
// drawn, it goes away again without a trace, he never builds into somebody, never over something that was made by hand, and he comes along everywhere.      BlokBot [plaats | weg | mee]
#include "IslandSim.h"
#include "IslandBlokWereld.h"
#include <array>
#include <cstdio>
#include <ctime>
#include <cstring>
#include <map>
#include <memory>
#include <queue>
#include <random>
#include <string>
using namespace island;
using namespace island::blok;
namespace
{
int slecht=0; void Must(bool goed,const std::string& wat,const std::string& hoe="") { std::printf("  %s %s%s%s\n",goed?"ok   ":"FAIL ",wat.c_str(),hoe.empty()?"":": ",hoe.c_str()); slecht+=!goed; }
template<class... A> std::string S(const char* f,A... a) { char b[500]; std::snprintf(b,sizeof b,f,double(a)...); return b; }
constexpr double Dt=1./60.,Pi=3.14159265358979; const char* Naam[Bouwsels]={"house","castle","lighthouse","bridge","ship","rocket","hen","slide"};
int Vl(double v) { return int(std::floor(v)); }
const Pose& Hij(const Game& g) { return g.fleet[size_t(Foot)]; }
void Zet(Game& g,double x,double y,double z,double yaw) { g.SetActiveForTest(Foot); Pose& p=g.fleet[size_t(Foot)]; p={}; p.x=HoekX+x; p.y=HoekY+y; p.z=z; p.yaw=yaw; g.airborne=g.chute=g.skydive=g.swim=false; g.blokken.Echt().vers=true; }
void Op(Game& g,const char* oord,double dx=0.,double dy=0.,double yaw=9.) { const Oord& o=Waar(oord); const auto& w=g.blokken.Echt(); Zet(g,o.x+dx,o.y+dy,Stahoogte(w.g,o.x+dx,o.y+dy,o.z+.4),yaw<9.?yaw:o.yaw); for(int n=0;n<6;n++) g.Step(Control{},Dt); }
Control Kijk(const Game& g,double yaw,double pitch) { Control c; c.viewYaw=yaw; const Pose& p=Hij(g); auto& h=c.blok; h.richt=true; h.lijn[0]=std::cos(yaw)*std::cos(pitch); h.lijn[1]=std::sin(yaw)*std::cos(pitch); h.lijn[2]=std::sin(pitch); h.oog[0]=p.x-4.4*h.lijn[0]; h.oog[1]=p.y-4.4*h.lijn[1]; h.oog[2]=p.z+1.7-4.4*h.lijn[2]; return c; }

// Where his feet can go, cell by cell: up one block, down as far as three.
using Q=std::array<int,3>;
std::vector<Q> Pad(const Grond& g,Q van,int naar,int i0,int j0,int i1,int j1)
{
    const auto vast=[&](int i,int j,int k) { return g.Vast(i,j,k); }; std::map<Q,Q> komt; std::queue<Q> rij; komt[van]=van; rij.push(van); Q hoogst=van;
    while(!rij.empty()) { const Q c=rij.front(); rij.pop(); if(c[2]>hoogst[2]) hoogst=c; if(c[2]>=naar) break;
        for(int n=0;n<4;n++) { const int i=c[0]+(n==0)-(n==1),j=c[1]+(n==2)-(n==3); int k=c[2]; if(i<i0 || j<j0 || i>i1 || j>j1) continue;
            if(vast(i,j,k)) { if(vast(c[0],c[1],k+2) || Van(g.At(i,j,k)).vorm==Vorm::Paal) continue; ++k; if(vast(i,j,k)) continue; }
            if(vast(i,j,k) || vast(i,j,k+1)) continue;
            int diep=0; while(k>1 && !vast(i,j,k-1)) { --k; ++diep; } if(diep>3) continue; const Q z{i,j,k}; if(!komt.count(z)) { komt[z]=c; rij.push(z); } } }
    std::vector<Q> uit; for(Q c=hoogst;;c=komt[c]) { uit.insert(uit.begin(),c); if(komt[c]==c) break; } return uit;
}
// And with his own legs along it.
double Loopt(const Grond& g,const std::vector<Q>& pad,double& tijd)
{
    Voeten v; v.x=pad[0][0]+.5; v.y=pad[0][1]+.5; v.z=v.grond=Onder+pad[0][2]; size_t n=1; tijd=0.; double vast=0.;
    while(n<pad.size() && tijd<240.) { const double dx=pad[n][0]+.5-v.x,dy=pad[n][1]+.5-v.y,d=std::hypot(dx,dy); if(d<.16) { ++n; vast=0.; continue; } Wil w; const double s=std::min(4.2,d*9.); w.vx=dx/d*s; w.vy=dy/d*s; Loop(g,v,w,Dt); tijd+=Dt; if((vast+=Dt)>3.) break; }
    return double(n)/double(pad.size());
}

void Tekeningen()
{
    static constexpr int hoogte[Bouwsels]={6,10,21,3,8,11,5,10};                  // the floor he has to be able to come to, in layers above the ground
    for(int b=0;b<Bouwsels;b++) {
        auto g=std::make_unique<Grond>(); for(int j=0;j<64;j++) for(int i=0;i<64;i++) { for(int k=0;k<8;k++) g->Zet(i,j,k,k==7?Gras:blok::Aarde); } const Tekening& t=TekeningVan(b); const Plaats p{8,30,7,0}; std::vector<Ruil> l; Lijst(*g,b,p,l); for(const Ruil& r:l) g->Alles()[size_t(r.plek)]=r.nieuw;
        const auto pad=Pad(*g,{5,30,8},8+hoogte[b],0,8,63,56); double duur=0.; const double af=Loopt(*g,pad,duur); Must(pad.back()[2]>=7+hoogte[b] && af>=1.,std::string("up into the ")+Naam[b],S("to layer %.0f of %.0f, walked %.0f%% of the way in %.0f s, %.0f blocks",pad.back()[2]-7,t.hoog,af*100.,duur,l.size()));
    }
    // Down the slide by itself.
    { auto g=std::make_unique<Grond>(); for(int j=0;j<64;j++) for(int i=0;i<64;i++) for(int k=0;k<8;k++) g->Zet(i,j,k,k==7?Gras:blok::Aarde); const Tekening& t=TekeningVan(int(Bouwsel::Glijbaan)); const Plaats p{8,30,7,0}; std::vector<Ruil> l; Lijst(*g,int(Bouwsel::Glijbaan),p,l); for(const Ruil& r:l) g->Alles()[size_t(r.plek)]=r.nieuw;
      const Cel c=Van(t,p,8,t.diep-5,10); Voeten v; v.x=c.i+.5; v.y=c.j+.5; v.z=v.grond=Onder+c.k; double duur=0.,snelst=0.; for(;duur<12.;duur+=Dt) { Wil w; if(duur<.8) w.vx=-3.; Loop(*g,v,w,Dt); snelst=std::max(snelst,std::hypot(v.vx,v.vy)); if(v.x<8.5 && std::hypot(v.vx,v.vy)<.5) break; } Must(v.x<9. && v.z<Onder+9.2 && duur<9. && snelst>4.,"down the slide without doing anything",S("in %.1f s, %.1f m/s at most, ends %.1f m before it, z %.1f above the ground",duur,snelst,8.-v.x,v.z-Onder-8.)); }
    // The pictures in his book.
    int leeg=0; for(int b=0;b<Bouwsels;b++) { std::vector<uint32_t> p; Teken(b,p); int n=0; for(uint32_t c:p) n+=(c>>24)>128; leeg+=n<Prent*Prent/8; } Must(!leeg,"every building has its picture");
}

// All over the island: there is always a place near by, and nothing that counts stands in it.
void Plaatsen()
{
    std::mt19937 lot(3); const Grond& g=Basis(); int n=0,geen=0,fout=0,ver=0; double som=0.; const Doorgang& d=Hier(); double traag=0.;
    for(int m=0;m<480;m++) { const int b=m%Bouwsels; const double x=8.+double(lot()%176),y=8.+double(lot()%176),z=Stahoogte(g,x,y,40.); Plaats p; ++n; const auto t0=std::clock(); const bool is=Zoek(g,b,x,y,z<-50.?.5:z,int(lot()%4),{{60.,60.,4.}},p); traag=std::max(traag,double(std::clock()-t0)/CLOCKS_PER_SEC*1000.); if(!is) { ++geen; continue; }
        const double af=std::hypot(p.i-x,p.j-y); som+=af; ver+=af>16.; std::vector<Ruil> l; Lijst(g,b,p,l); for(const Ruil& r:l) { const Cel c=Uit(r.plek); fout+=r.oud==Kist || r.oud==Bodem || (std::abs(c.i-(d.x-HoekX))<5. && std::abs(c.j-(d.y-HoekY))<4.) || !Binnen(c.i,c.j,c.k); } }
    Must(!fout && geen<n/20,"a place for it anywhere on the island",S("%.0f asked, %.0f without, %.1f m aside on average, %.0f more than 16 m, the slowest %.1f ms",n,geen,som/std::max(1,n-geen),ver,traag));
}

double Kies(Game& g,int wat,double yaw,double pitch)      // through the book, as he does it
{
    auto& b=g.blokken.Echt().bot; Control c=Kijk(g,yaw,pitch); c.blok.boek=true; g.Step(c,Dt); for(int n=0;n<10;n++) g.Step(Kijk(g,yaw,pitch),Dt); c=Kijk(g,yaw,pitch); c.blok.bouw=wat; g.Step(c,Dt); for(int n=0;n<8;n++) g.Step(Kijk(g,yaw,pitch),Dt);
    if(b.kiest!=wat || !b.kan) return -1.;
    c=Kijk(g,yaw,pitch); c.blok.zet=true; g.Step(c,Dt); g.Step(Kijk(g,yaw,pitch),Dt); return 0.;
}

void Bouwen()
{
    static const char* plek[Bouwsels]={"weide","weide","baan","steiger","steiger","piramide","weide","weide"};
    for(int wat=0;wat<Bouwsels;wat++) {
        auto g_=std::make_unique<Game>(); Game& g=*g_; Op(g,plek[wat]); Wereld& w=g.blokken.Echt(); Bot& b=w.bot; for(double t=0.;t<2.;t+=Dt) g.Step(Kijk(g,0.,-.2),Dt); const std::vector<uint8_t> eerst=w.g.Alles(); const double yaw=wat==4 || wat==3?Pi:Hij(g).yaw;
        const bool ging=Kies(g,wat,yaw,-.12)>=0. && b.werk.size()==1; if(!ging) { Must(false,std::string("he builds the ")+Naam[wat],S("not begun: is %.0f, kiest %.0f, kan %.0f",b.is,b.kiest,b.kan)); continue; }
        const size_t veel=b.werk[0].ruil.size(); double t=0.,sprong=0.; double vx=b.x,vy=b.y,vz=b.z; for(;t<80. && b.Bezig();t+=Dt) { g.Step(Kijk(g,yaw,-.12),Dt); sprong=std::max(sprong,std::sqrt((b.x-vx)*(b.x-vx)+(b.y-vy)*(b.y-vy)+(b.z-vz)*(b.z-vz))/Dt); vx=b.x; vy=b.y; vz=b.z; }
        const Tekening& dr=TekeningVan(wat); int anders=0; if(!b.werk.empty()) for(int k=0;k<dr.hoog;k++) for(int j=0;j<dr.diep;j++) for(int i=0;i<dr.breed;i++) { const uint8_t s=dr.At(i,j,k); if(s==Laat) continue; const Cel c=Van(dr,b.werk[0].waar,i,j,k); if(w.g.At(c)!=s) ++anders; }
        const bool in=!Past(w.g,Hij(g).x-HoekX,Hij(g).y-HoekY,Hij(g).z+.02); const double bouwtijd=t;
        // And with the broom it is gone again.
        for(double u=0.;u<3.;u+=Dt) g.Step(Kijk(g,yaw,-.12),Dt);
        const bool bezem=Kies(g,Bot::Weghalen,yaw,-.05)>=0.; for(t=0.;t<60. && b.Bezig();t+=Dt) g.Step(Kijk(g,yaw,-.12),Dt); int rest=0; for(size_t q=0;q<eerst.size();q++) rest+=eerst[q]!=w.g.Alles()[q];
        Must(anders<(wat==3?90:wat==4?60:1) && !in && bouwtijd>8. && bouwtijd<45. && sprong<40. && bezem && !rest && b.werk.empty(),std::string("he builds the ")+Naam[wat]+" and takes it away",S("%.0f blocks in %.0f s, %.0f not as drawn, he flies %.0f m/s at most; gone in %.0f s, %.0f left over",veel,bouwtijd,anders,sprong,t,rest));
    }
}

void Lastig()
{
    // He walks right into it while it is being built, digs in it and builds in it: he is never inside a block for long, and what is his stays his.
    auto g_=std::make_unique<Game>(); Game& g=*g_; Op(g,"weide"); Wereld& w=g.blokken.Echt(); Bot& b=w.bot; std::mt19937 lot(12); for(double t=0.;t<1.5;t+=Dt) g.Step(Kijk(g,0.,-.2),Dt); const std::vector<uint8_t> eerst=w.g.Alles();
    int in=0,langst=0,nu=0; const bool ging=Kies(g,int(Bouwsel::Kasteel),0.,-.15)>=0.; double doel[2]={0.,0.}; const auto midden=[&] { Cel p,q; Kader(TekeningVan(b.werk[0].wat),b.werk[0].waar,p,q); doel[0]=HoekX+p.i+double(lot()%unsigned(q.i-p.i+1)); doel[1]=HoekY+p.j+double(lot()%unsigned(q.j-p.j+1)); }; if(ging) midden(); double t=0.,wissel=0.; Control c;
    for(;t<70. && b.Bezig() && ging;t+=Dt) { if((wissel-=Dt)<0.) { wissel=1.+double(lot()%30)*.1; midden(); } const Pose& p=Hij(g); const double yaw=std::atan2(doel[1]-p.y,doel[0]-p.x); c=Kijk(g,yaw,-.2); c.go=1.; c.jump=lot()%90==0; c.blok.weg=int(t/3.)%3==1; c.blok.zet=int(t/3.)%3==2; g.Step(c,Dt); const bool vast=!Past(w.g,p.x-HoekX,p.y-HoekY,p.z+.05); in+=vast; nu=vast?nu+1:0; langst=std::max(langst,nu); }
    Must(ging && !b.Bezig() && langst<25,"he walks about in it while it is being built",S("ready after %.0f s, in a block %.0f pictures, at most %.0f in a row",t,in,langst));
    // Something of his own in the middle of it, then the broom: that stays, and all the rest is as it was.
    Cel van,tot; Kader(TekeningVan(b.werk[0].wat),b.werk[0].waar,van,tot); const Cel mijn{(van.i+tot.i)/2,van.j+6,van.k+3}; w.Zet(Plek(mijn.i,mijn.j,mijn.k),Goud,nullptr); std::vector<uint8_t> zijn=w.g.Alles(); std::vector<bool> van_bot(size_t(Cellen),false); for(const Ruil& r:b.werk[0].ruil) if(zijn[size_t(r.plek)]==r.nieuw) van_bot[size_t(r.plek)]=true;
    Op(g,"weide"); const bool bezem=Kies(g,Bot::Weghalen,0.,-.05)>=0.; for(t=0.;t<60. && b.Bezig();t+=Dt) g.Step(Kijk(g,Pi,-.1),Dt); int rest=0; for(size_t q=0;q<size_t(Cellen);q++) rest+=w.g.Alles()[q]!=(van_bot[q]?eerst[q]:zijn[q]); Must(bezem && w.g.At(mijn)==Goud && rest==0,"with the broom what he made himself stays",S("%.0f blocks not as they should be",rest));

    // Not over what he built, not into his car: it moves aside.
    { const Oord& o=Waar("weide"); const double z=Stahoogte(w.g,o.x+9.,o.y,o.z+2.); for(int k=0;k<3;k++) w.Zet(Plek(Vl(o.x+9.),Vl(o.y),Vl(z-Onder)+k),WolPaars,nullptr); Plaats p; const bool is=Zoek(w.g,0,o.x+6.,o.y,z,0,{},p); std::vector<Ruil> l; Lijst(w.g,0,p,l); bool raak=false; for(const Ruil& r:l) raak|=r.oud==WolPaars; Must(is && !raak,"a house does not come over what he built",S("%.0f, %.0f from where he pointed",p.i-Vl(o.x+6.),p.j-Vl(o.y))); }

    // Kept in the middle of it, and on it goes the next day.
    { auto h_=std::make_unique<Game>(); Game& h=*h_; Op(h,"weide"); Wereld& a=h.blokken.Echt(); for(double u=0.;u<1.;u+=Dt) h.Step(Kijk(h,0.,-.2),Dt); const std::vector<uint8_t> voor=a.g.Alles(); Kies(h,int(Bouwsel::Raket),0.,-.15); for(double u=0.;u<9.;u+=Dt) h.Step(Kijk(h,0.,-.2),Dt); const double deel=a.bot.Deel(); const std::string e=a.Bewaar(),s=a.bot.Bewaar();
      auto k_=std::make_unique<Game>(); Game& k=*k_; Wereld& c2=k.blokken.Echt(); const bool leest=c2.Lees(e) && c2.bot.Lees(s); Op(k,"weide"); double u=0.; for(;u<60. && c2.bot.Bezig();u+=Dt) k.Step(Kijk(k,0.,-.2),Dt); const Tekening& t1=TekeningVan(int(Bouwsel::Raket)); int anders=0; for(int q=0;q<int(t1.cel.size());q++) if(t1.cel[size_t(q)]!=Laat && !c2.bot.werk.empty()) anders+=c2.g.At(Van(t1,c2.bot.werk[0].waar,q%t1.breed,q/t1.breed%t1.diep,q/(t1.breed*t1.diep)))!=t1.cel[size_t(q)];
      Kies(k,Bot::Weghalen,0.,-.05); for(u=0.;u<60. && c2.bot.Bezig();u+=Dt) k.Step(Kijk(k,0.,-.2),Dt); int rest1=0; for(size_t q=0;q<voor.size();q++) rest1+=voor[q]!=c2.g.Alles()[q];
      Must(leest && deel>.1 && deel<.9 && !anders && !rest1,"kept half built: the next day he goes on, and knows how it was",S("%.0f%% ready, %.0f bytes, %.0f not as drawn, %.0f left over",deel*100.,s.size(),anders,rest1));
      std::string kapot=s; kapot[s.size()/2]=char(kapot[s.size()/2]^9); Bot los; Must(!los.Lees(kapot) && !los.Lees("") && !los.Lees(s.substr(0,s.size()-7)),"a file that is not right is not read"); }
}

// He comes along: over hills, through water, up a tower, down a hole and through the gate. And he brings a flower.
void Mee()
{
    auto g_=std::make_unique<Game>(); Game& g=*g_; Op(g,"poort"); Wereld& w=g.blokken.Echt(); Bot& b=w.bot; std::mt19937 lot(5); double yaw=0.,t=0.; int beeld=0,ver=0,erin=0,sprongen=0,bloemen=0,dicht=0; double vx=0.,vy=0.,vz=0.,som=0.,hard=0.,draai=0.,wijaw=0.; bool was=false; size_t gezien=w.gebeurd.size()+w.gebeurdEerder;
    for(;t<600.;t+=Dt) {
        const int doet=int(t/12.)%5; if(lot()%240==0) yaw=double(lot()%628)*.01; if(!Eiland::Boven(Hij(g).x,Hij(g).y,-9.)) yaw=std::atan2(HoekY+90.-Hij(g).y,HoekX+90.-Hij(g).x); Control c=Kijk(g,yaw,doet==3?-1.35:-.2); c.go=doet<2?1.:0.; c.jump=doet<2 && lot()%150==0; c.blok.zet=doet==3 && int(t/60.)%2==0; c.blok.weg=doet==3 && int(t/60.)%2==1; if(doet==2) c.reset=std::fmod(t,60.)<Dt*1.5; g.Step(c,Dt); const Pose& p=Hij(g);
        if(!b.is) { was=false; continue; } ++beeld; const double af=std::hypot(b.x+HoekX-p.x,b.y+HoekY-p.y); som+=af; ver+=af>16.; dicht+=af<.55; erin+=b.maat>.5 && Dicht(w.g,b.x,b.y,b.z+.25,.12,.5); if(was) { const double s=std::sqrt((b.x-vx)*(b.x-vx)+(b.y-vy)*(b.y-vy)+(b.z-vz)*(b.z-vz)); if(s>.5) { ++sprongen; if(b.maat>.35) hard=std::max(hard,s); } else { hard=std::max(hard,s/Dt>20.?s:0.); draai=std::max(draai,std::abs(std::remainder(b.yaw-wijaw,2.*Pi))/Dt); } } was=true; vx=b.x; vy=b.y; vz=b.z; wijaw=b.yaw;
        for(;gezien<w.gebeurd.size()+w.gebeurdEerder;gezien++) if(gezien>=w.gebeurdEerder) bloemen+=w.gebeurd[gezien-w.gebeurdEerder].wat==Wat::BotBloem;
    }
    Must(beeld>30000 && ver<beeld/20 && erin<beeld/40 && dicht<beeld/20,"ten minutes along with a wild child",S("%.1f m from him on average, %.1f%% far behind, %.2f%% inside something, %.1f%% on his toes, %.0f times a plop",som/std::max(1,beeld),100.*ver/beeld,100.*erin/beeld,100.*dicht/beeld,sprongen)); Must(hard<=.36,"he only jumps when nobody sees him",S("%.2f m in one picture, turns %.0f rad/s",hard,draai)); Must(bloemen>=1 && bloemen<=6,"now and then he brings a flower",S("%.0f in ten minutes",bloemen));
}

// Somebody becomes a figure of blocks as soon as he stands there, and never flickers.
void Gedaante()
{
    Eiland e; const Doorgang& d=Hier(); Must(!e.Blokmens(false,d.x-90.,d.y,1.) && !e.Blokmens(false,HomeX,HomeY,HomeZ) && e.Blokmens(false,d.x+2.,d.y,d.z) && !e.Blokmens(false,d.x+2.,d.y,d.z+20.) && e.Blokmens(true,d.x+2.,d.y,d.z+20.),"made of blocks: on the island, and not beside it or high above it");
    auto g_=std::make_unique<Game>(); Game& g=*g_; const Oord& o=Waar("steiger"); Zet(g,-14.,o.y+5.,-1.,0.); g.swim=true; bool is=false; int keer=0; double t=0.; for(;t<40.;t+=Dt) { const Pose& p=Hij(g); Control c=Kijk(g,t<20.?0.:Pi,-.1); c.go=1.; c.jump=int(t*2.)%3==0; g.Step(c,Dt); const bool nu=g.blokken.Blokmens(is,p.x,p.y,p.z); keer+=nu!=is; is=nu; } Must(keer==2 && !is,"out of the sea and back into it: once there and once back",S("%.0f times",keer));
}
}
int main(int argc,char** argv)
{
    const std::string wat=argc>1?argv[1]:""; const auto doe=[&](const char* n) { return wat.empty() || wat==n; };
    if(doe("tekening")) Tekeningen();
    if(doe("plaats")) Plaatsen();
    if(doe("gedaante")) Gedaante();
    if(doe("bouwen")) Bouwen();
    if(doe("lastig")) Lastig();
    if(doe("mee")) Mee();
    std::printf(slecht?"BlokBot: %d WRONG\n":"BlokBot: good\n",slecht); return slecht?1:0;
}
