// The island of blocks: the kinds, the light, pointing, and how what he changed is kept. IslandBlokIn.h says what is what.
#include "IslandBlokIn.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace island::blok
{
const Aard& Van(uint8_t soort)
{
    static const Aard alle[]={
#define SOORT(id,vorm,licht,boven,zij,onder,klank,kruimel,kies) {#id,Vorm::vorm,licht,T_##boven,T_##zij,T_##onder,Klank::klank,kruimel,kies},
#include "IslandBlokSoorten.inl"
#undef SOORT
    };
    return alle[soort<Soorten?soort:0];
}

uint32_t Grond::Merk() const
{
    uint32_t h=2166136261u;
    for(uint8_t c:cel_) { h^=c; h*=16777619u; }
    return h;
}

// ---- Light. First straight down from the sky, then from the brightest cells outwards, a step darker each metre. Every colour by itself, so
// a pink crystal beside a blue one gives something in between.
namespace
{
constexpr int Zij[6][3]={{0,0,1},{0,0,-1},{1,0,0},{-1,0,0},{0,1,0},{0,-1,0}};
constexpr int Wijd=15;
int Kost(const Aard& a) { return a.vorm==Vorm::Loof || a.vorm==Vorm::Nat?2:1; }
}

void Schijnsel::Vul(const Grond& g,int i0,int j0,int i1,int j1)
{
    i0=std::max(i0,0); j0=std::max(j0,0); i1=std::min(i1,Breed-1); j1=std::min(j1,Breed-1);
    const std::vector<uint8_t>& cel=g.Alles();
    const auto in=[&](int i,int j) { return i>=i0 && i<=i1 && j>=j0 && j<=j1; };
    for(int k=0;k<Hoog;k++) for(int j=j0;j<=j1;j++) std::fill_n(licht_.begin()+Plek(i0,j,k),i1-i0+1,uint16_t(0));
    for(int j=j0;j<=j1;j++) for(int i=i0;i<=i1;i++) {
        int sterk=15;
        for(int k=Hoog-1;k>=0 && sterk>0;k--) {
            const int p=Plek(i,j,k); const Aard& a=Van(cel[size_t(p)]);
            if(!a.Licht()) break;
            if(a.vorm==Vorm::Loof || a.vorm==Vorm::Nat) --sterk;      // also under a thick pine he sees where he walks
            licht_[size_t(p)]=uint16_t(std::max(0,sterk)<<12);
        }
    }
    const int stap[6]={Breed*Breed,-Breed*Breed,1,-1,Breed,-Breed};
    for(int laag=0;laag<4;laag++) {
        const int schuif=12-4*laag; const auto lees=[&](int p) { return licht_[size_t(p)]>>schuif&15; };
        const auto zet=[&](int p,int n) { uint16_t& l=licht_[size_t(p)]; l=uint16_t((l&~(15<<schuif))|n<<schuif); };
        for(auto& r:rij_) r.clear();
        if(laag==0) {
            // Only where the light has a darker place beside it.
            for(int k=0;k<Hoog;k++) for(int j=j0;j<=j1;j++) for(int i=i0;i<=i1;i++) {
                const int p=Plek(i,j,k),n=lees(p); if(n<2) continue;
                bool rand=false;
                for(int d=0;d<6 && !rand;d++) { const int a=i+Zij[d][0],b=j+Zij[d][1],c=k+Zij[d][2]; rand=in(a,b) && c>=0 && c<Hoog && lees(p+(c-k)*Breed*Breed+(b-j)*Breed+(a-i))<n-1; }
                if(rand) rij_[n].push_back(p);
            }
        } else for(int k=0;k<Hoog;k++) for(int j=j0;j<=j1;j++) for(int i=i0;i<=i1;i++) {
            const int p=Plek(i,j,k); if(const int n=Van(cel[size_t(p)]).licht>>(12-4*laag)&15) { zet(p,n); rij_[n].push_back(p); }
        }
        // What shines in from outside of the part that is done again.
        const auto rand=[&](int i,int j) { if(i<0 || j<0 || i>=Breed || j>=Breed) return; for(int k=0;k<Hoog;k++) { const int p=Plek(i,j,k),n=lees(p); if(n>1) rij_[n].push_back(p); } };
        for(int j=j0;j<=j1;j++) { rand(i0-1,j); rand(i1+1,j); }
        for(int i=i0;i<=i1;i++) { rand(i,j0-1); rand(i,j1+1); }
        for(int n=15;n>1;n--) for(size_t q=0;q<rij_[n].size();q++) {
            const int p=rij_[n][q]; if(lees(p)!=n) continue;
            const Cel c=Uit(p);
            for(int d=0;d<6;d++) {
                const int i=c.i+Zij[d][0],j=c.j+Zij[d][1],k=c.k+Zij[d][2];
                if(!in(i,j) || k<0 || k>=Hoog) continue;
                const int naar=p+stap[d==0?0:d==1?1:d==2?2:d==3?3:d==4?4:5]; const Aard& a=Van(cel[size_t(naar)]);
                if(!a.Licht()) continue;
                const int nieuw=n-Kost(a); if(nieuw>lees(naar)) { zet(naar,nieuw); rij_[nieuw].push_back(naar); }
            }
        }
    }
}

void Schijnsel::Alles(const Grond& g) { Vul(g,0,0,Breed-1,Breed-1); }

void Schijnsel::Rond(const Grond& g,const Cel& van,const Cel& tot,std::vector<bool>& vuil)
{
    vuil.resize(size_t(Stukken));
    const auto merk=[&](int i,int j,int k) { if(Binnen(i,j,k)) vuil[size_t((k/Stuk*StukB+j/Stuk)*StukB+i/Stuk)]=true; };
    for(int k=van.k-1;k<=tot.k+1;k++) for(int j=van.j-1;j<=tot.j+1;j++) for(int i=van.i-1;i<=tot.i+1;i++) merk(i,j,k);
    const int i0=std::max(0,van.i-Wijd),j0=std::max(0,van.j-Wijd),i1=std::min(Breed-1,tot.i+Wijd),j1=std::min(Breed-1,tot.j+Wijd),b=i1-i0+1,d=j1-j0+1;
    oud_.resize(size_t(b*d*Hoog));
    for(int k=0;k<Hoog;k++) for(int j=0;j<d;j++) std::copy_n(licht_.begin()+Plek(i0,j0+j,k),b,oud_.begin()+(k*d+j)*b);
    Vul(g,i0,j0,i1,j1);
    for(int k=0;k<Hoog;k++) for(int j=0;j<d;j++) for(int i=0;i<b;i++) if(oud_[size_t((k*d+j)*b+i)]!=licht_[size_t(Plek(i0+i,j0+j,k))]) {
        const int x=i0+i,y=j0+j;
        const int a=x%Stuk,e=y%Stuk,f=k%Stuk;
        if(a>0 && a<Stuk-1 && e>0 && e<Stuk-1 && f>0 && f<Stuk-1) merk(x,y,k);
        else for(int n=0;n<8;n++) merk(x+(n&1?1:-1),y+(n&2?1:-1),k+(n&4?1:-1));
    }
}

// ---- Pointing: from cell to cell along the line. A thin thing (a post, half a block, a flower) counts only where it really is.
namespace
{
struct Doos { double a[3],b[3]; };
bool DoosVan(uint8_t soort,Doos& d)
{
    const Aard& a=Van(soort);
    switch(a.vorm) {
    case Vorm::Vol: case Vorm::Loof: case Vorm::Ruit: d={{0.,0.,0.},{1.,1.,1.}}; return true;
    case Vorm::Half: d={{0.,0.,0.},{1.,1.,.5}}; return true;
    case Vorm::Paal: d={{.3,.3,0.},{.7,.7,1.}}; return true;
    case Vorm::Plat: d={{0.,0.,0.},{1.,1.,.12}}; return true;
    case Vorm::Kruis: d={{.2,.2,0.},{.8,.8,.8}}; return true;
    default: return false;
    }
}
}

Raak Straal(const Grond& g,double x,double y,double z,double dx,double dy,double dz,double ver,bool planten)
{
    Raak uit; const double lang=std::sqrt(dx*dx+dy*dy+dz*dz); if(lang<1.e-9) return uit;
    const double o[3]={x,y,z-Onder},d[3]={dx/lang,dy/lang,dz/lang};
    int c[3],stap[3]; double naar[3],deel[3];
    for(int a=0;a<3;a++) { c[a]=int(std::floor(o[a])); stap[a]=d[a]>0.?1:-1; deel[a]=std::abs(d[a])<1.e-9?1.e9:std::abs(1./d[a]); naar[a]=std::abs(d[a])<1.e-9?1.e9:(d[a]>0.?c[a]+1-o[a]:o[a]-c[a])*deel[a]; }
    for(double t=0.;t<=ver;) {
        const uint8_t s=g.At(c[0],c[1],c[2]); Doos b;
        if(s && (planten || Van(s).Vast()) && DoosVan(s,b)) {
            double in=0.,uitg=1.e9; int as=-1;
            for(int a=0;a<3;a++) {
                const double p0=c[a]+b.a[a]-o[a],p1=c[a]+b.b[a]-o[a];
                if(std::abs(d[a])<1.e-9) { if(p0>0. || p1<0.) in=1.e9; continue; }
                const double t0=std::min(p0/d[a],p1/d[a]),t1=std::max(p0/d[a],p1/d[a]);
                if(t0>in) { in=t0; as=a; }
                uitg=std::min(uitg,t1);
            }
            if(in<=uitg && in<=ver) {
                uit.is=true; uit.cel={c[0],c[1],c[2]}; uit.voor=uit.cel; uit.ver=in;
                if(as<0) { as=2; uit.kant=0; ++uit.voor.k; return uit; }        // he stands in it
                const int terug=d[as]>0.?-1:1;
                (as==0?uit.voor.i:as==1?uit.voor.j:uit.voor.k)+=terug;
                uit.kant=as==2?(terug>0?0:1):as==0?(terug>0?2:3):(terug>0?4:5);
                return uit;
            }
        }
        const int a=naar[0]<naar[1]?(naar[0]<naar[2]?0:2):(naar[1]<naar[2]?1:2);
        t=naar[a]; naar[a]+=deel[a]; c[a]+=stap[a];
        if(c[2]<0 && stap[2]<0) break;
    }
    return uit;
}

// A ball instead of a line: along the way it looks whether something solid is nearer than its radius. For the lens: calm, because it grows and shrinks without steps.
bool Slank(const Grond& g,int i,int j,int k)
{
    const auto lang=[&](int a,int b) { int n=1; for(int q=1;q<3 && g.Vast(i+a*q,j+b*q,k);q++) ++n; for(int q=1;q<3 && g.Vast(i-a*q,j-b*q,k);q++) ++n; return n; };
    return lang(1,0)<3 && lang(0,1)<3;
}

bool Luifel(const Grond& g,int i,int j,int k)
{
    int n=1; for(int q=1;q<3 && g.Vast(i,j,k+q);q++) ++n; for(int q=1;q<3 && g.Vast(i,j,k-q);q++) ++n; if(n>2) return false;
    const auto lang=[&](int a,int b) { int m=1; for(int q=1;q<7 && g.Vast(i+a*q,j+b*q,k);q++) ++m; for(int q=1;q<7 && g.Vast(i-a*q,j-b*q,k);q++) ++m; return m; };
    return lang(1,0)<7 || lang(0,1)<7;
}

double Vrij(const Grond& g,double x,double y,double z,double dx,double dy,double dz,double ver,double dik,int wat,double hoofd)
{
    const bool nat=wat>=8; wat&=7;
    const double lang=std::sqrt(dx*dx+dy*dy+dz*dz); if(lang<1.e-9) return ver;
    dx/=lang; dy/=lang; dz/=lang;
    const auto ruim=[&](double px,double py,double pz) {
        double best=dik+1.; const int r=int(std::ceil(dik));
        const int ci=int(std::floor(px)),cj=int(std::floor(py)),ck=int(std::floor(pz-Onder));
        for(int k=ck-r;k<=ck+r;k++) for(int j=cj-r;j<=cj+r;j++) for(int i=ci-r;i<=ci+r;i++) {
            const uint8_t s=g.At(i,j,k);
            if(nat && (!s || s==Water) && g.Nat(i,j,k)) {
                const double top=k<Vloed || g.Nat(i,j,k+1)?1.:.88,ax=std::max({i-px,px-i-1.,0.}),ay=std::max({j-py,py-j-1.,0.}),az=std::max({k+Onder-pz,pz-k-Onder-top,0.}); best=std::min(best,std::sqrt(ax*ax+ay*ay+az*az)); continue;
            }
            if(!s || !Van(s).Vast() || (wat && Van(s).vorm==Vorm::Paal) || (wat>1 && (Slank(g,i,j,k) || (Onder+k>hoofd && Luifel(g,i,j,k))))) continue;
            Doos b; if(!DoosVan(s,b)) continue;
            const double ax=std::max({i+b.a[0]-px,px-i-b.b[0],0.}),ay=std::max({j+b.a[1]-py,py-j-b.b[1],0.}),az=std::max({k+Onder+b.a[2]-pz,pz-k-Onder-b.b[2],0.});
            best=std::min(best,std::sqrt(ax*ax+ay*ay+az*az));
        }
        return best;
    };
    double t=0.;
    for(int n=0;n<200 && t<ver;n++) {
        const double over=ruim(x+dx*t,y+dy*t,z+dz*t)-dik;
        if(over<=.002) return t;
        t+=std::max(.01,over);
    }
    return std::min(t,ver);
}

// ---- What he changed. "BLOK", a version, the mark of the island it was made on, how many, then for each change how many cells further it lies and what is
// there now (runs of the same kind in one go), and a sum over everything at the end. A house of a thousand blocks takes a kilobyte or two.
namespace
{
void Getal(std::string& s,uint32_t n) { while(n>127) { s+=char((n&127)|128); n>>=7; } s+=char(n); }
bool Getal(const std::string& s,size_t& p,uint32_t& n) { n=0; for(int b=0;b<32;b+=7) { if(p>=s.size()) return false; const uint8_t c=uint8_t(s[p++]); n|=uint32_t(c&127)<<b; if(c<128) return true; } return false; }
uint32_t Som(const char* b,size_t n) { uint32_t h=2166136261u; for(size_t i=0;i<n;i++) { h^=uint8_t(b[i]); h*=16777619u; } return h; }
constexpr char Kop[]="BLOK1\n";
}

std::string Pak(const std::vector<uint8_t>& basis,const std::vector<uint8_t>& nu,uint32_t merk)
{
    std::string lijf; uint32_t stukken=0; size_t vorig=0;
    for(size_t p=0;p<nu.size() && p<basis.size();) {
        if(nu[p]==basis[p]) { ++p; continue; }
        size_t e=p+1; while(e<nu.size() && nu[e]==nu[p] && nu[e]!=basis[e]) ++e;
        Getal(lijf,uint32_t(p-vorig)); Getal(lijf,uint32_t(e-p)); lijf+=char(nu[p]); vorig=e; ++stukken; p=e;
    }
    std::string uit(Kop,sizeof(Kop)-1);
    for(int b=0;b<4;b++) uit+=char(merk>>(8*b)&255);
    Getal(uit,stukken); uit+=lijf;
    const uint32_t som=Som(uit.data(),uit.size());
    for(int b=0;b<4;b++) uit+=char(som>>(8*b)&255);
    return uit;
}

bool Lees(const std::string& s,std::vector<uint8_t>& nu,int* hoeveel,uint32_t* merk)
{
    const size_t kop=sizeof(Kop)-1; if(s.size()<kop+9 || std::memcmp(s.data(),Kop,kop)) return false;
    uint32_t som=0,m=0; for(int b=0;b<4;b++) { som|=uint32_t(uint8_t(s[s.size()-4+size_t(b)]))<<(8*b); m|=uint32_t(uint8_t(s[kop+size_t(b)]))<<(8*b); }
    if(Som(s.data(),s.size()-4)!=som) return false;
    const std::string lijf=s.substr(0,s.size()-4); size_t p=kop+4,plek=0; uint32_t stukken=0; int telt=0;
    if(!Getal(lijf,p,stukken)) return false;
    std::vector<uint8_t> proef=nu;                             // only when all of it is right
    for(uint32_t n=0;n<stukken;n++) {
        uint32_t ver=0,lang=0; if(!Getal(lijf,p,ver) || !Getal(lijf,p,lang) || p>=lijf.size()) return false;
        const uint8_t soort=uint8_t(lijf[p++]); plek+=ver;
        if(plek+lang>proef.size()) return false;
        std::fill_n(proef.begin()+std::ptrdiff_t(plek),lang,soort<Soorten?soort:uint8_t(Steen)); plek+=lang; telt+=int(lang);      // a kind of a later game: stone, so that his house still stands
    }
    if(p!=lijf.size()) return false;
    nu.swap(proef); if(hoeveel) *hoeveel=telt; if(merk) *merk=m;
    return true;
}
}
