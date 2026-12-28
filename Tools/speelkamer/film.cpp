// The ride as he sees it, without the engine: his real house out of the baked map, the track and the toy cars, through the lens of the game.
//   film <0|1|2> <from s> <to s> <pictures a second> <width> <height> [cars] [buiten]  > out.rgb      (raw pictures, for ffmpeg)
//   "buiten": from a fixed place beside the track instead, to judge how a car moves.   FILMFOUT=1: a hand that steers him over the edge, and again four seconds later
#include "../../Tests/RacebaanWereld.h"
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <thread>
using namespace island::racebaan;
static racetest::Huis huis;
constexpr double Cel=.25; constexpr int CX=320,CY=320,CZ=60;
static std::vector<std::atomic<uint8_t>> grof(size_t(CX*CY*CZ));                 // 0 not looked yet, 1 empty, 2 something
static bool Leeg(int i,int j,int k)
{
    if(i<0||j<0||k<0||i>=CX||j>=CY||k>=CZ) return k>=0;
    auto& c=grof[size_t((k*CY+j)*CX+i)]; uint8_t v=c.load(std::memory_order_relaxed); if(v) return v==1;
    const double z0=k*Cel-.02,z1=z0+Cel+.04; bool leeg=true; for(int a=0;a<16 && leeg;a++) for(int d=0;d<16 && leeg;d++) { int n; const auto* g=huis.Kolom(racetest::kaart::MapX+i*Cel+(a+.5)/64.,racetest::kaart::MapY+j*Cel+(d+.5)/64.,n); if(!g) { leeg=z0>0.; break; } bool vrij=false; for(int q=0;q<n;q++) vrij|=huis.Laag(g[q])<=std::max(z0,0.) && huis.Hoog(g[q])>=z1; leeg=vrij && z0>=-.03 && !(k==0); }
    c.store(leeg?1:2,std::memory_order_relaxed); return leeg;
}
struct Kl { double r,g,b; }; static Kl operator*(const Kl& a,double k) { return {a.r*k,a.g*k,a.b*k}; }
// A ray into the house: how far, and which side of what it meets.
static double Straal(const V3& o,const V3& d,double ver,V3& n)
{
    double t=0.; const double klein=1./64.; V3 was=o; while(t<ver) {
        const V3 p=o+d*t; const double gx=(p.x-racetest::kaart::MapX)/Cel,gy=(p.y-racetest::kaart::MapY)/Cel,gz=p.z/Cel; const int i=int(std::floor(gx)),j=int(std::floor(gy)),k=int(std::floor(gz));
        if(p.z<0.) { n={0.,0.,1.}; return t; } if(p.z>CZ*Cel && d.z>0.) return ver;
        if(Leeg(i,j,k)) { double s=1.e9; const auto as=[&](double g,double dd,int c) { if(std::abs(dd)>1.e-9) s=std::min(s,((dd>0.?c+1:c)-g)*Cel/dd); }; as(gx,d.x,i); as(gy,d.y,j); as(gz,d.z,k); t+=std::max(s,0.)+.0015; was=p; continue; }
        if(!huis.Vrij(p)) { // back to the skin
            double a=std::max(0.,t-klein*1.2),b=t; for(int q=0;q<5;q++) { const double m=(a+b)*.5; (huis.Vrij(o+d*m)?a:b)=m; } const V3 r=o+d*a; (void)was;
            const double e=.012; const bool boven=huis.Vrij(r+V3{0.,0.,e}) && !huis.Vrij(r-V3{0.,0.,e*1.5}),onder=!huis.Vrij(r+V3{0.,0.,e*1.5}); if(boven && d.z<0.) n={0.,0.,1.}; else if(onder && d.z>0.) n={0.,0.,-1.}; else { const bool x=!huis.Vrij(r+V3{d.x>0.?e*1.6:-e*1.6,0.,0.}); n=x?V3{d.x>0.?-1.:1.,0.,0.}:V3{0.,d.y>0.?-1.:1.,0.}; } return a; }
        t+=klein*std::max(1.,t*.12);
    } return ver;
}
struct Doek
{
    int W,H; std::vector<float> diep; std::vector<Kl> kl; V3 oog,kijk,rec,bov; double f=1.; std::vector<V3> hoekp;
    Doek(int w,int h):W(w),H(h),diep(size_t(w*h)),kl(size_t(w*h)) {}
    void Lens(const V3& o,const V3& k,const V3& b,double fov) { oog=o; kijk=k; bov=b; rec=Kruis(b,k); f=W*.5/std::tan(fov*.5*3.14159265/180.); }
    V3 Naar(const V3& p) const { const V3 d=p-oog; const double z=Dot(d,kijk); return {W*.5+Dot(d,rec)*f/z,H*.5-Dot(d,bov)*f/z,z}; }
    void Huis1() { std::atomic<int> rij{0}; std::vector<std::thread> t; for(int q=0;q<6;q++) t.emplace_back([&] { for(int j;(j=rij++)<H;) for(int i=0;i<W;i++) { const V3 d=Een(kijk*f+rec*(i+.5-W*.5)-bov*(j+.5-H*.5)); V3 n; const double s=Straal(oog,d,26.,n); const size_t at=size_t(j*W+i); diep[at]=float(s*Dot(d,kijk)); if(s>=26.) { kl[at]=Kl{170,205,235}; continue; } const V3 p=oog+d*s; Kl c; if(n.z>.5) { const bool tegel=(int(std::floor(p.x*2.))+int(std::floor(p.y*2.)))&1; c=p.z<.02 && (p.x>13. || p.y<-21.)?Kl{120,165,90}:Kl{205,178,140}; c=c*(tegel?.93:1.); const double v=p.z-std::floor(p.z/.35)*.35; c=c*(.94+.12*v/.35); } else if(n.z<-.5) c={150,150,158}; else c=std::abs(n.x)>.5?Kl{196,190,186}:Kl{172,170,176}; const double m=1./(1.+s*.045); kl[at]=Kl{c.r*m+170*(1-m),c.g*m+190*(1-m),c.b*m+210*(1-m)}; } }); for(auto& x:t) x.join(); }
    void Drie(const V3& a,const V3& b,const V3& c,const Kl& k) {
        const V3 v[3]={a,b,c}; double z[3]; for(int q=0;q<3;q++) z[q]=Dot(v[q]-oog,kijk); const double dicht=.03; std::vector<V3>& u=hoekp; u.clear(); for(int q=0;q<3;q++) { const int w=(q+1)%3; if(z[q]>=dicht) u.push_back(v[q]); if((z[q]>=dicht)!=(z[w]>=dicht)) u.push_back(v[q]+(v[w]-v[q])*((dicht-z[q])/(z[w]-z[q]))); } if(u.size()<3) return;
        const V3 n=Een(Kruis(b-a,c-a)); const double licht=.62+.38*std::abs(Dot(n,Een(V3{.35,.25,.9}))); const Kl kk=k*licht; for(size_t q=1;q+1<u.size();q++) { const V3 A=Naar(u[0]),B=Naar(u[q]),C=Naar(u[q+1]); const double opp=(B.x-A.x)*(C.y-A.y)-(B.y-A.y)*(C.x-A.x); if(std::abs(opp)<1.e-6) continue; const int x0=std::max(0,int(std::min({A.x,B.x,C.x}))),x1=std::min(W-1,int(std::max({A.x,B.x,C.x}))+1),y0=std::max(0,int(std::min({A.y,B.y,C.y}))),y1=std::min(H-1,int(std::max({A.y,B.y,C.y}))+1);
            for(int y=y0;y<=y1;y++) for(int x=x0;x<=x1;x++) { const double px=x+.5,py=y+.5,wb=((px-A.x)*(C.y-A.y)-(py-A.y)*(C.x-A.x))/opp,wc=((B.x-A.x)*(py-A.y)-(B.y-A.y)*(px-A.x))/opp,wa=1.-wb-wc; if(wa<-1.e-6||wb<-1.e-6||wc<-1.e-6) continue; const double zz=1./(wa/A.z+wb/B.z+wc/C.z); const size_t at=size_t(y*W+x); if(zz<diep[at]) { diep[at]=float(zz); kl[at]=kk; } } } }
    void Vier(const V3& a,const V3& b,const V3& c,const V3& d,const Kl& k) { Drie(a,b,c,k); Drie(a,c,d,k); }
    void Kist(const V3& m,const V3& v,const V3& r,const V3& o,double l,double w,double h,const Kl& k) { const V3 a=v*(l*.5),b=r*(w*.5),c=o*(h*.5); const auto P=[&](int i,int j,int q) { return m+a*double(i)+b*double(j)+c*double(q); }; Vier(P(-1,-1,1),P(1,-1,1),P(1,1,1),P(-1,1,1),k); Vier(P(-1,-1,-1),P(1,-1,-1),P(1,1,-1),P(-1,1,-1),k*.5); Vier(P(1,-1,-1),P(1,1,-1),P(1,1,1),P(1,-1,1),k*.9); Vier(P(-1,-1,-1),P(-1,1,-1),P(-1,1,1),P(-1,-1,1),k*.8); for(int s:{-1,1}) Vier(P(-1,s,-1),P(1,s,-1),P(1,s,1),P(-1,s,1),k*.85); }
};
static const Kl Kleur[4]={{235,70,90},{40,170,190},{250,190,50},{130,90,210}};
static void Weg(Doek& d,const Racebaan& b)
{
    for(const Baanvak& v:b.banen) { const Kl k=Kleur[b.stukken[size_t(v.stuk)].kleur&3]; for(size_t i=0;i+1<v.p.size();i++) { const Punt& p=v.p[i]; const Punt& q=v.p[i+1]; if(Lang(p.at-d.oog)>22. || Dot(p.at-d.oog,d.kijk)<-.3) continue; if(p.soort&Vlucht) continue; if((p.soort&Heft)) { if(i%4) continue; }
        const V3 r=Kruis(p.op,p.voor),s=Kruis(q.op,q.voor); const bool sport=(p.soort&Rond)!=0; if(!sport || i%3==0) { const Kl g=(i/4)%2 && !sport?k*.86:k; d.Vier(p.at-r*p.half,p.at+r*p.half,q.at+s*q.half,q.at-s*q.half,(p.soort&Duwt) && i%4<2?Kl{255,255,255}:g); }
        for(int w:{-1,1}) { const V3 a=p.at+r*(p.half*w),c=q.at+s*(q.half*w); d.Vier(a-p.op*Dik,a+p.op*RandHoog,c+q.op*RandHoog,c-q.op*Dik,k*1.12); d.Vier(a+p.op*RandHoog,a+p.op*RandHoog+r*(.018*w),c+q.op*RandHoog+s*(.018*w),c+q.op*RandHoog,Kl{250,245,235}); }
        if(!sport && !(p.soort&(Draait|Heft)) && i%40==20 && p.op.z>.8) { const double z=huis.Vloer(p.at-V3{0.,0.,.05}); if(p.at.z-z>.08 && p.at.z-z<3.) for(int w:{-1,1}) { const V3 a=p.at+r*(.17*w)-p.op*.02,e{a.x,a.y,z}; d.Kist((a+e)*.5,{1.,0.,0.},{0.,1.,0.},{0.,0.,1.},.02,.02,a.z-e.z,{225,222,215}); } }
    } }
}
static void Wagen(Doek& d,const Auto& a,int nr)
{
    static const Kl ck[4]={{225,40,40},{50,110,235},{60,190,80},{245,150,30}}; const V3 v=a.voor,o=a.op,r=Kruis(o,v); const double l=a.maat.lang,b=a.maat.breed; const V3 m=a.at+o*.02; const Kl k=ck[nr];
    d.Kist(m+o*.045,v,r,o,l,b,.055,k); d.Kist(m+o*.09-v*(l*.06),v,r,o,l*.45,b*.8,.05,{70,85,105}); d.Kist(m+o*.117-v*(l*.06),v,r,o,l*.4,b*.76,.008,k); d.Kist(m+o*.085-v*(l*.46),v,r,o,l*.08,b*1.02,.014,{250,240,230});
    for(int i:{-1,1}) for(int j:{-1,1}) { const V3 w=m+v*(a.maat.as*.5*i)+r*(b*.46*j)+o*.026; for(int q=0;q<2;q++) { const double c=std::cos(a.wiel+q*.785),s=std::sin(a.wiel+q*.785); d.Kist(w,v*c+o*s,r,o*c-v*s,.05,.03,.05,q?Kl{35,35,38}:Kl{60,60,66}); } }
}
int main(int argc,char** argv)
{
    if(argc<7) return 2;
    const int welke=std::atoi(argv[1]); const double van=std::atof(argv[2]),tot=std::atof(argv[3]),per=std::atof(argv[4]); const int W=std::atoi(argv[5]),H=std::atoi(argv[6]),hoeveel=argc>7?std::atoi(argv[7]):1; const bool buiten=argc>8 && !std::strcmp(argv[8],"buiten"),fout=std::getenv("FILMFOUT")!=nullptr;
    Racebaan b; Klaar(b,welke,{{6.7,15.1,5.1},0.}); b.Reken(&huis); Rit r; r.Zet(b,hoeveel); Kijker lens; Hand h; h.gas=1.; Doek d(W,H); double volgende=van; std::vector<unsigned char> uit(size_t(W*H*3)); V3 vast; bool er=false;
    double rust=0.; for(int i=0;i/60.<tot;i++) { const double t=i/60.; if(fout) { if(r.autos[0].stand==Auto::Valt) rust=4.; rust-=1./60.; h.stuur=rust<=0. && t>2.?1.:0.; } r.Stap(b,huis,h,1./60.); lens.Stap(b,huis,r.autos[0],1./60.,i==0); if(t+1.e-9<volgende) continue; volgende+=1./per;
        if(buiten) { const V3 p=r.autos[0].at; if(!er || Lang(p-vast)>2.6) { const Punt q=b.Op(Rit::Verder(b,r.autos[0].plek,1.6,r.autos[0])); const V3 z=Een(V3{q.voor.y,-q.voor.x,0.}); vast=q.at+z*1.5+V3{0.,0.,.7}; for(double s=1.5;s>.4 && !huis.Vrij(vast);s-=.1) vast=q.at+z*s+V3{0.,0.,.7}; er=true; } const V3 k=Een(p-vast); d.Lens(vast,k,Een(Kruis(k,Een(Kruis(V3{0.,0.,1.},k)))),70.); }
        else d.Lens(lens.oog,lens.kijk,lens.boven,lens.fov);
        d.Huis1(); Weg(d,b); for(int q=0;q<hoeveel;q++) Wagen(d,r.autos[size_t(q)],q); for(size_t q=0;q<d.kl.size();q++) { uit[q*3]=(unsigned char)std::clamp(d.kl[q].r,0.,255.); uit[q*3+1]=(unsigned char)std::clamp(d.kl[q].g,0.,255.); uit[q*3+2]=(unsigned char)std::clamp(d.kl[q].b,0.,255.); } std::fwrite(uit.data(),1,uit.size(),stdout); }
    return 0;
}
