// The track for his toy cars, laid by a wild child and driven by a hand that only holds the gas and a hand that does anything. Nobody may ever get stuck, off
// the world or through the furniture; whoever only holds the gas gets round; and the lens keeps to the rules of Camera.cpp, also past a loop and a corkscrew.
//   Racebaan                       all of it, with a thousand wild tracks
//   Racebaan wild <from> <many>    only wild tracks, by number: every one of them can be done again
//   Racebaan een <number> [-v]     one of them, and what happened
#include "RacebaanLens.h"
#include "RacebaanWereld.h"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <random>
using namespace island::racebaan;
namespace
{
constexpr double Pi=3.14159265358979; int fouten=0; bool veel=false; std::map<std::string,int> gezegd;
void Fout(const char* wat,long nr,const std::string& meer="") { ++fouten; if(gezegd[wat]++<(veel?99:3)) std::printf("  WRONG %-44s track %ld  %s\n",wat,nr,meer.c_str()); }
std::string Bij(const char* f,double a,double b=0.,double c=0.,double d=0.) { char t[160]; std::snprintf(t,sizeof t,f,a,b,c,d); return t; }
struct Dobbel { std::mt19937_64 g; explicit Dobbel(uint64_t s):g(s*0x9e3779b97f4a7c15ull+77) {} double R(double a,double b) { return a+(b-a)*double(g()>>11)*0x1p-53; } int N(int n) { return int(g()%uint64_t(n)); } bool Kans(double p) { return R(0.,1.)<p; } };
// The smallest ride that he has, the longest and the fastest (Tools/speelkamer/maten.cpp).
struct Rijder { const char* naam; Speelgoed m; }; const Rijder rijders[]={{"smallest",Verklein(.75,.62,.42,20.)},{"longest",Verklein(42.5,39.53,0.,96.)},{"fastest",Verklein(27.29,23.73,0.,118.)},{"dragster",Verklein(7.2,1.9,5.,104.)}};

struct Tel { long botst=0,banen=0,rond=0,stuks=0,klik=0,nee=0,rondgemaakt=0,rondniet=0,val=0,sprong=0,lus=0; double meters=0.,tijd=0.,samen=0.,gastijd=0.,gasver=0.,langval=0.,krapst=9.; std::map<int,long> soort,mis; racetest::Lensmaat gas,wild; } tel;

// One ride: what may never happen, whatever he does.
struct Uitslag { int ronden=0,viel=0; double ver=0.; };
Uitslag Rijden(const Racebaan& b,const Kamer& k,const Speelgoed& m,bool alleengas,double duur,double dt,Dobbel& d,long nr,racetest::Lensmaat* lens)
{
    Rit r; r.autos[0].maat=m; r.Zet(b,1); Kijker l; Hand h; h.gas=1.; double anders=0.,weg=0.,houdt=0.,vast=0.,stil=0.; V3 was=r.autos[0].at; const bool rond=b.Gesloten(); int viel=0,knip=0; double vanaf=0.; bool eerst=true; size_t heft=0; const char* wie=alleengas?"gas only":"wild hand";
    for(double t=0.;t<duur;t+=dt) {
        if(!alleengas && (anders-=dt)<=0.) { anders=d.R(.05,1.4); h.gas=d.Kans(.7)?1.:0.; h.rem=d.Kans(.25)?1.:0.; h.stuur=d.Kans(.45)?0.:d.R(-1.4,1.4); h.stuur=std::clamp(h.stuur,-1.,1.); h.snel=d.Kans(.3); if(d.Kans(.12)) { h=Hand{}; h.gas=1.; anders=3.6; } }
        h.hop=!alleengas && d.Kans(.02); r.Stap(b,k,h,dt); const Auto& a=r.autos[0]; if(lens) { l.Stap(b,k,a,dt,eerst); eerst=false; const double voor=lens->nu; lens->Maat(l,a,b,k,dt,b.Op(a.plek).soort); if(veel && !lens->hef.empty() && lens->hef.size()!=heft && lens->hef.back()>40.f) std::printf("    %s heaves %.0f at %.2f: %.2f %.2f %.2f stand %d piece %d, lens %.2f %.2f %.2f\n",wie,double(lens->hef.back()),t,a.at.x,a.at.y,a.at.z,a.stand,b.banen[size_t(a.plek.baan)].stuk,l.oog.x,l.oog.y,l.oog.z); heft=lens->hef.size(); if(lens->nu>.1 && voor<=.1 && veel) std::printf("    %s not seen since %.2f at %.2f %.2f %.2f, stand %d, piece %d, lens %.2f %.2f %.2f yaw %.0f pitch %.0f, across %.2f up %.2f\n",wie,t-.25,a.at.x,a.at.y,a.at.z,a.stand,b.banen[size_t(a.plek.baan)].stuk,l.oog.x,l.oog.y,l.oog.z,l.yaw*57.3,l.pitch*57.3,lens->lu,lens->lv); }
        const V3 p=a.at+a.op*.045; if(!std::isfinite(a.at.x+a.at.y+a.at.z+a.v+a.w+a.e+a.voor.x+a.op.z) || !std::isfinite(l.oog.x+l.yaw+l.pitch)) { Fout("a number that is no number",nr,wie); break; }
        if(!k.Binnen(p) || a.at.z<-.04) { Fout("off the world",nr,std::string(wie)+Bij(" at %.2f %.2f %.2f, %.1f s",a.at.x,a.at.y,a.at.z,t)); break; }
        const double sprong=Lang(a.at-was); if(a.knip!=knip) { knip=a.knip; if(alleengas && rond) Fout("a cut with only the gas",nr); } else if(sprong>.02+11.*std::max(dt,1./60.)) { Fout("he leaps",nr,std::string(wie)+Bij(" %.2f m at %.1f s",sprong,t)+Bij(" to %.2f %.2f %.2f, stand %.0f",a.at.x,a.at.y,a.at.z,a.stand)); if(!veel) break; } was=a.at;
        if(!k.Vrij(p) && a.stand!=Auto::Keert) { if((vast+=dt)>.05) { Fout("in the furniture",nr,std::string(wie)+Bij(" at %.2f %.2f %.2f, stand %.0f",p.x,p.y,p.z,a.stand)+Bij(", %.2f s, w %.2f hop %.2f",t,a.w,a.hop)+" "+Naam(b.stukken[size_t(b.banen[size_t(a.plek.baan)].stuk)].soort)+Bij(" %.0f, op z %.2f, middle free %.0f",b.banen[size_t(a.plek.baan)].stuk,a.op.z,k.Vrij(b.Op(a.plek).at+b.Op(a.plek).op*.045))); break; } } else vast=0.;
        // TRACE=<s>: everything round that moment
        if(veel && std::getenv("TRACE") && std::abs(t-std::atof(std::getenv("TRACE")))<.3) {
            std::printf("      %s %.3f s dt %.3f recht %d van %.2f doel %.2f stand %d at %.3f %.3f %.3f op %.2f %.2f %.2f v %.2f %.2f %.2f free %d w %.3f\n",wie,t,dt,a.recht,a.van.z,b.Op(a.plek).at.z,a.stand,a.at.x,a.at.y,a.at.z,a.op.x,a.op.y,a.op.z,a.vaart.x,a.vaart.y,a.vaart.z,k.Vrij(p),a.w);
            if(lens) std::printf("         lens %.2f %.2f %.2f yaw %.0f pitch %.0f lost %.2f\n",l.oog.x,l.oog.y,l.oog.z,l.yaw*57.3,l.pitch*57.3,lens->nu);
        }
        // Fallen off: back before he has thought about it.
        if(a.stand==Auto::Valt || a.stand==Auto::Keert) { weg+=dt; if(weg>4.2) { Fout("not back on the track",nr,std::string(wie)+Bij(" after 4.2 s, at %.2f %.2f %.2f, stand %.0f",a.at.x,a.at.y,a.at.z,a.stand)); break; } } else { tel.langval=std::max(tel.langval,weg); weg=0.; }
        if(a.viel!=viel) { viel=a.viel; if(alleengas && rond) { Fout("falls off with only the gas",nr,Bij("at %.2f %.2f %.2f, %.1f s",a.at.x,a.at.y,a.at.z,t)); break; } }
        if(a.stand==Auto::Rijdt) {
            const Punt q=b.Op(a.plek); // Upside down only as fast as it takes to stay there.
            if(q.op.z<-.3 && (q.soort&Rond)) { const double druk=a.v*a.v/Racebaan::Lusmaat(b.stukken[size_t(b.banen[size_t(a.plek.baan)].stuk)].maat)+Zwaar*q.op.z; tel.krapst=std::min(tel.krapst,druk); if(druk<0.) { Fout("hangs upside down",nr,std::string(wie)+Bij(" v %.2f",a.v)); break; } }
            stil=h.gas>0. && std::abs(a.v)<.25?stil+dt:0.; if(stil>.7) { Fout("stands still with the gas held",nr,std::string(wie)+Bij(" at %.2f %.2f %.2f",a.at.x,a.at.y,a.at.z)); break; }
        }
        if(h.gas>0. && a.stand<=Auto::Spant && !(h.stuur!=0. && !alleengas)) { if(houdt==0.) vanaf=a.ver; houdt+=dt; if(houdt>=3.) { if(a.ver-vanaf<1.) { Fout("three seconds of gas and hardly a metre",nr,std::string(wie)+Bij(" %.2f m at %.2f %.2f %.2f",a.ver-vanaf,a.at.x,a.at.y,a.at.z)); break; } houdt=0.; } } else houdt=0.;
    }
    const Auto& a=r.autos[0]; tel.tijd+=duur; tel.val+=a.viel; tel.sprong+=a.sprong; tel.lus+=a.lus; if(alleengas) { tel.gastijd+=duur; tel.gasver+=a.ver; } return {a.ronde,a.viel,a.ver};
}

// A room: an empty floor, a floor full of things, or a place in his own house.
struct Plaats { const Kamer* k; V3 mid; double ruim; }; racetest::Huis huis; thread_local racetest::Vloer1 vloer;
Plaats Kies(Dobbel& d)
{
    const double w=d.R(0.,1.); vloer=racetest::Vloer1{}; vloer.half=d.R(2.5,7.); vloer.hoog=d.R(2.3,4.5);
    if(w<.7) { if(w>.3) for(int n=4+d.N(22);n>0;n--) { const double x=d.R(-vloer.half,vloer.half),y=d.R(-vloer.half,vloer.half); if(std::hypot(x,y)<.9) continue; const int s=d.N(4);
            if(s==0) { const double a=d.R(.5,1.4),c=d.R(.4,.9),h=d.R(.45,.8); vloer.blokken.push_back({x,x+a,y,y+c,h-.04,h}); for(int q=0;q<4;q++) { const double px=x+(q&1?a-.05:0.),py=y+(q&2?c-.05:0.); vloer.blokken.push_back({px,px+.05,py,py+.05,0.,h}); } }
            else if(s==1) vloer.blokken.push_back({x,x+d.R(.2,1.1),y,y+d.R(.2,1.1),0.,d.R(.1,1.6)}); else if(s==2) vloer.blokken.push_back({x,x+d.R(.6,2.2),y,y+d.R(.6,1.6),0.,d.R(.01,.04)}); else { const double z=d.R(.5,1.8); vloer.blokken.push_back({x,x+d.R(.3,1.5),y,y+d.R(.05,.4),z,z+.04}); } }
        return {&vloer,{0.,0.,.02},vloer.half-.4}; }
    static const V3 plek[]={{8.,15.,5.05},{5.6,-9.,.03},{-8.,-.5,.03},{3.,2.,9.85},{6.4,-3.2,.03},{16.5,3.,.03},{-9.,15.,.03},{17.,-12.,.03},{3.5,9.6,5.05},{-3.,11.,5.05}}; return {&huis,plek[d.N(int(std::size(plek)))],3.5};
}
int Leggen(Racebaan& b,const Plaats& p,Dobbel& d,long nr)
{
    int stap=0; bool raar=false; const auto Kijk=[&](const char* wat) { ++stap; if(!veel || raar) return; if(std::getenv("STAP")) std::printf("    step %d %s: %d pieces\n",stap,wat,int(b.stukken.size())); for(size_t i=0;i<b.stukken.size();i++) if(!b.Past(*p.k,b.stukken[i],nullptr,int(i),.05)) { raar=true; std::printf("    after step %d (%s) piece %d %s does not fit any more:",stap,wat,int(i),Naam(b.stukken[i].soort)); for(size_t j=0;j<b.stukken.size();j++) if(j!=i) { Racebaan e; e.Bij(b.stukken[j]); e.Reken(); if(!e.Past(*p.k,b.stukken[i],nullptr,-1,.05)) std::printf(" with %d",int(j)); } Mis m; b.Past(*p.k,b.stukken[0],&m,0,.05); (void)m; std::printf("  waste: "); for(const Stuk& q:b.stukken) std::printf("%s%d%s %.2f %.2f %.2f %.0f > %.2f %.2f %.2f %.0f; ",Naam(q.soort),q.maat,q.links?"L":"R",q.van.at.x,q.van.at.y,q.van.at.z,q.van.yaw*57.3,q.naar.at.x,q.naar.at.y,q.naar.at.z,q.naar.yaw*57.3); std::puts(""); } };
    b.Leeg(); V3 bij=p.mid; double yaw=d.R(-Pi,Pi); const int drukken=3+d.N(26); if(d.Kans(.75)) b.Klik(*p.k,{Soort::Lanceer,0,false,d.N(4)},p.mid,yaw); int kwam=0;
    for(int i=0;i<drukken;i++) {
        const double w=d.R(0.,1.); std::string voor; const size_t n=b.stukken.size();
        if(w<.04 && n) { b.Terug(*p.k); Kijk("back"); continue; } if(w<.07 && n) { b.Haal(*p.k,d.N(int(n))); Kijk("take"); continue; }
        // Mostly he goes on where he was; now and then he points anywhere, also through a table.
        std::vector<Eind> open; for(const Stuk& s:b.stukken) for(const Eind& e:Racebaan::Uit(s)) if(b.Los(e,true)) open.push_back(e); V3 waar; if(!open.empty() && d.Kans(.86)) { const Eind& e=open[size_t(d.N(int(open.size())))]; waar=e.at+Heen(e.yaw)*d.R(-.1,.9)+Rechts(e.yaw)*d.R(-.5,.5); } else waar=bij+V3{d.R(-p.ruim,p.ruim),d.R(-p.ruim,p.ruim),0.}; waar.z=std::max(waar.z,p.mid.z);
        Keus q; q.soort=Soort(d.N(Aangeboden)); if(d.Kans(.4)) q.soort=d.Kans(.6)?Soort::Bocht:d.Kans(.5)?Soort::Recht:Soort::Helling; q.maat=d.N(3); q.links=d.Kans(.5); q.kleur=d.N(4); yaw+=d.R(-1.,1.);
        const bool kijk=d.Kans(.1); if(kijk) voor=b.Tekst(); ++tel.klik; const Voorstel v=b.Proef(*p.k,q,waar,yaw); if(v.goed && !b.Past(*p.k,v.stuk,nullptr,v.wijkt)) Fout("he may lay what does not fit",nr,Naam(q.soort)); const int er=b.Leg(*p.k,v); kwam+=er; Kijk(v.wijkt>=0?"lay, one makes room":v.tussen?"lay with a bend before it":v.sluit?"lay, closes":"lay"); if(!er) { ++tel.nee; ++tel.mis[int(v.mis)*100+int(q.soort)]; }
        if(kijk && er) { b.Terug(*p.k); if(b.Tekst()!=voor) Fout("one press back is not what it was",nr); b.Leg(*p.k,v); }
    }
    if(d.Kans(.75) && !b.Gesloten()) { if(b.Rondmaken(*p.k)) { ++tel.rondgemaakt; if(!b.Gesloten()) Fout("made round and it is not",nr); } else ++tel.rondniet; Kijk("made round"); }
    if(b.start<0) b.Klik(*p.k,{Soort::Recht,1,false,0},p.mid,yaw);
    return kwam;
}
// Four at once: they jostle, but nobody is kept from driving, nobody ends in the furniture, and he comes as far as when he is alone.
void Vier(const Racebaan& b,const Kamer& k,long nr,double duur,bool rond)
{
    double alleen=0.; for(const int hoeveel:{1,4}) {
        Rit r; for(int i=0;i<4;i++) r.autos[size_t(i)].maat=rijders[(i+std::abs(nr))%4].m; r.Zet(b,hoeveel); Hand h; h.gas=1.; double stil[4]{},ver[4]{},vast[4]{}; int klem=0; bool ziek=false;
        for(double t=0.;t<duur && !ziek;t+=1./60.) { r.Stap(b,k,h,1./60.); for(int i=0;i<hoeveel;i++) { const Auto& a=r.autos[size_t(i)]; const V3 p=a.at+a.op*.045; if(!std::isfinite(p.x+p.y+p.z)) { Fout("a number that is no number",nr,"with four"); ziek=true; }
            if(a.ver>ver[i]+.05 || a.stand==Auto::Valt || a.stand==Auto::Keert) { ver[i]=a.ver; stil[i]=0.; } else if((stil[i]+=1./60.)>2.5 && t>6.) { Fout("one of the four stands still",nr,Bij("car %.0f at %.2f %.2f %.2f",i,a.at.x,a.at.y,a.at.z)); ziek=true; }
            if(!k.Vrij(p) && a.stand!=Auto::Keert) { if((vast[i]+=1./60.)>.05) { Fout("in the furniture",nr,Bij("one of four, car %.0f at %.2f %.2f %.2f",i,p.x,p.y,p.z)); ziek=true; } } else vast[i]=0.; } }
        const Auto& a=r.autos[0]; if(hoeveel==1) alleen=a.ver; else { for(int i=0;i<4;i++) klem+=r.autos[size_t(i)].botst; tel.samen+=duur; tel.botst+=klem; if(rond && a.viel) Fout("pushed off the track with only the gas",nr); if(!ziek && a.ver<.8*alleen) Fout("four cars keep him back",nr,Bij("%.1f m instead of %.1f",a.ver,alleen)); }
    }
}
void Een(long nr)
{
    Dobbel d{uint64_t(nr)}; const Plaats p=Kies(d); Racebaan b; Leggen(b,p,d,nr); if(b.start<0) return;
    ++tel.banen; tel.rond+=b.Gesloten(); tel.stuks+=long(b.stukken.size()); tel.meters+=b.Lengte(); for(const Stuk& s:b.stukken) ++tel.soort[int(s.soort)];
    if(veel) for(size_t i=0;i<b.stukken.size();i++) { const Stuk& s=b.stukken[i]; std::printf("    %2d %-8s %d%s  %.2f %.2f %.2f %4.0f  ->  %.2f %.2f %.2f %4.0f\n",int(i),Naam(s.soort),s.maat,s.links?"L":"R",s.van.at.x,s.van.at.y,s.van.at.z,s.van.yaw*180./Pi,s.naar.at.x,s.naar.at.y,s.naar.at.z,s.naar.yaw*180./Pi); }
    if(veel && p.k==&vloer) for(const auto& q:vloer.blokken) std::printf("    block %.2f..%.2f %.2f..%.2f %.2f..%.2f\n",q.x0,q.x1,q.y0,q.y1,q.z0,q.z1);
    // The road itself: whole, and nothing in it.
    for(size_t i=0;i<b.stukken.size();i++) if(Mis m;!b.Past(*p.k,b.stukken[i],&m,int(i),.05)) Fout("a piece lies where it does not fit",nr,std::string(Naam(b.stukken[i].soort))+Bij(" why %.0f at %.2f %.2f %.2f",double(m),b.stukken[i].van.at.x,b.stukken[i].van.at.y,b.stukken[i].van.at.z));
    // Every centimetre of it, up to half a centimetre from its edge: nothing stands there, however thin. One single point is the corner of a leg that touches it by a few millimetres; two is a thing in the road.
    for(size_t i=0;i<b.banen.size();i++) { const Baanvak& v=b.banen[i]; int raak=0; for(double q=0.;q<=v.lang && raak<2;q+=.01) { const Punt e=b.Op({int(i),q}); const V3 r=Kruis(e.op,e.voor); for(double w=-e.half+.005;w<e.half && raak<2;w+=.01) if(!p.k->Vrij(e.at+r*w+e.op*.045) && ++raak==2) Fout("the road goes through something",nr,std::string(Naam(b.stukken[size_t(v.stuk)].soort))+Bij(" %.0f at %.2f of %.2f m, %.2f beside the middle",v.stuk,q,v.lang,w)+Bij(": %.3f %.3f %.3f",(e.at+r*w).x,(e.at+r*w).y,(e.at+r*w).z)); } }
    for(size_t i=0;i<b.banen.size();i++) { const Baanvak& v=b.banen[i]; for(const int q:v.na) { const Punt& e=v.p.back(); const Punt& s=b.banen[size_t(q)].p.front(); if(Lang(e.at-s.at)>.03 || Dot(e.voor,s.voor)<.985 || Dot(e.op,s.op)<.96) Fout("a step in the road",nr,Bij("%.3f m, %.3f, %.3f after piece %.0f",Lang(e.at-s.at),Dot(e.voor,s.voor),Dot(e.op,s.op),v.stuk)); } }
    { Racebaan c; const std::string t=b.Tekst(); if(!c.Lees(t) || c.Tekst()!=t || c.stukken.size()!=b.stukken.size()) Fout("saved and read again it is another track",nr,veel?t+"\n"+c.Tekst():std::string()); }
    const double een=std::min(45.,b.omloop/1.4+12.); const double dts[]={1./60.,1./60.,1./30.,1./144.,1./17.}; const Rijder* wie[]={&rijders[0],&rijders[1],&rijders[2+nr%2]};
    for(int i=0;i<3;i++) for(const bool gas:{true,false}) {
        const double dt=dts[d.N(5)]; racetest::Lensmaat m; const Uitslag u=Rijden(b,*p.k,wie[i]->m,gas,gas?een:20.,dt,d,nr,dt<.02?&m:nullptr); if(dt<.02) { if(veel) { char t[60]; std::snprintf(t,sizeof t,"track %ld %s %s",nr,wie[i]->naam,gas?"gas":"wild"); m.Zeg(t); } else if(m.langst>1.) std::printf("  UNSEEN %.2f s: track %ld %s %s\n",m.langst,nr,wie[i]->naam,gas?"gas":"wild"); (gas?tel.gas:tel.wild).Bij(m); }
        if(gas && b.Gesloten() && u.ronden<1 && u.ver<b.omloop) Fout("holds the gas and does not get round",nr,Bij("%.1f of %.1f m",u.ver,b.omloop));
        if(veel) std::printf("    %s %s: %d rounds, %d falls, %.1f m\n",wie[i]->naam,gas?"gas":"wild",u.ronden,u.viel,u.ver);
    }
    if(nr%8==0) Vier(b,*p.k,nr,30.,b.Gesloten());
}
void Klaren()
{
    for(int w=0;w<3;w++) { Racebaan b; Klaar(b,w,{{6.7,15.1,5.1},0.}); b.Reken(&huis); for(size_t i=0;i<b.stukken.size();i++) { Mis m; if(!b.Past(huis,b.stukken[i],&m,int(i))) Fout("a piece of a ready track does not fit",w,Bij("piece %.0f, why %.0f",double(i),double(m))); } if(w<2 && !b.Gesloten()) Fout("a ready track is not round",w);
        if(w<2) Vier(b,huis,-1-w,w?170.:60.,true);
        for(const Rijder& r:rijders) for(const bool gas:{true,false}) { Dobbel d{uint64_t(900+w)}; racetest::Lensmaat m; const Uitslag u=Rijden(b,huis,r.m,gas,w==1?170.:60.,1./60.,d,-1-w,&m); if(gas && w<2 && u.ronden<(w?2:8)) Fout("a ready track takes too long",w,Bij("%.0f rounds",u.ronden)); if(gas) { char t[40]; std::snprintf(t,sizeof t,"ready %d, %s",w,r.naam); fouten+=m.Zeg(t); } } }
}
}
int main(int argc,char** argv)
{
    const auto t0=std::chrono::steady_clock::now(); const char* wat=argc>1?argv[1]:"alles"; veel=!std::strcmp(argv[argc-1],"-v");
    if(!std::strcmp(wat,"een")) { Een(std::atol(argv[2])); }
    else {
        const bool wild=!std::strcmp(wat,"wild"); const long van=wild?std::atol(argv[2]):1,hoeveel=wild?std::atol(argv[3]):40; if(!wild) Klaren(); for(long i=van;i<van+hoeveel;i++) Een(i);
        std::printf("%ld wild tracks (%ld round), %.1f pieces and %.1f m each; of %ld presses %ld could not be laid; made round with one press %ld, not possible %ld\n",tel.banen,tel.rond,double(tel.stuks)/double(tel.banen),tel.meters/double(tel.banen),tel.klik,tel.nee,tel.rondgemaakt,tel.rondniet);
        std::printf("  pieces:"); for(const auto& [s,n]:tel.soort) std::printf(" %s %ld",Naam(Soort(s)),n); std::printf("\n  refused (why-kind):"); std::vector<std::pair<long,int>> v; for(const auto& [s,n]:tel.mis) v.push_back({n,s}); std::sort(v.rbegin(),v.rend()); static const char* const mn[]={"-","crooked","steep","blocked","road","full"}; for(size_t i=0;i<v.size() && i<8;i++) std::printf(" %s-%s %ld",mn[v[i].second/100],Naam(Soort(v[i].second%100)),v[i].first);
        std::printf("\n  %.1f hours driven: %ld falls (the longest %.2f s until he drives again), %ld jumps, %ld loops (at the top pressed on with at least %.2f m/s2); with only the gas %.2f m/s on average\n",tel.tijd/3600.,tel.val,tel.langval,tel.sprong,tel.lus,tel.krapst,tel.gasver/std::max(1.,tel.gastijd));
        if(tel.samen>0.) std::printf("  four at once: %.1f hours, %.1f bumps a minute\n",tel.samen/3600.,tel.botst*60./tel.samen);
        if(tel.gas.tijd>0.) { fouten+=tel.gas.Zeg("lens, gas only",true,1); fouten+=tel.wild.Zeg("lens, wild hand",true,2); }
    }
    for(const auto& [w,n]:gezegd) std::printf("  %d x %s\n",n,w.c_str());
    std::printf("%s (%d wrong) in %.1f s\n",fouten?"FAILED":"PASS",fouten,std::chrono::duration<double>(std::chrono::steady_clock::now()-t0).count()); return fouten?1:0;
}
