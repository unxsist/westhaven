#include "IslandSpeelkamerBouw.h"
#include <algorithm>
#include <cmath>

// The shapes of the track. See IslandSpeelkamerBouw.h.
namespace island::speelkamer
{
using namespace racebaan;
namespace
{
constexpr double Pi=3.14159265358979323846;
constexpr uint32_t Room=0xfbf4e4,Donker=0x2c3140,Warm=0xffd98a;
double Zacht(double u) { u=std::clamp(u,0.,1.); return u*u*(3.-2.*u); }
uint32_t Meng(uint32_t a,uint32_t b,double t) { uint32_t r=0; for(int s=0;s<24;s+=8) { const double x=double(a>>s&255u),y=double(b>>s&255u); r|=uint32_t(std::clamp(x+(y-x)*t,0.,255.)+.5)<<s; } return r; }

struct Maker
{
    Deel& d;
    uint32_t Punt1(Stof s,const V3& p,const V3& n,double u,double v,uint32_t kleur)
    {
        Net& t=d.net[size_t(s)]; for(double x:{p.x,p.y,p.z}) t.p.push_back(float(x)); for(double x:{n.x,n.y,n.z}) t.n.push_back(float(x)); t.u.push_back(float(u)); t.u.push_back(float(v)); t.k.push_back(kleur);
        d.laag={std::min(d.laag.x,p.x),std::min(d.laag.y,p.y),std::min(d.laag.z,p.z)}; d.hoog={std::max(d.hoog.x,p.x),std::max(d.hoog.y,p.y),std::max(d.hoog.z,p.z)}; return uint32_t(t.k.size()-1);
    }
    V3 P(const Net& t,uint32_t i) const { return {t.p[i*3],t.p[i*3+1],t.p[i*3+2]}; } V3 N(const Net& t,uint32_t i) const { return {t.n[i*3],t.n[i*3+1],t.n[i*3+2]}; }
    // The front is always the side its normal points to.
    void Drie(Stof s,uint32_t a,uint32_t b,uint32_t c) { Net& t=d.net[size_t(s)]; const V3 k=Kruis(P(t,b)-P(t,a),P(t,c)-P(t,a)); if(Lang(k)<1.e-12) return; if(Dot(k,N(t,a)+N(t,b)+N(t,c))>0.) std::swap(b,c); t.h.insert(t.h.end(),{a,b,c}); }
    void Vier(Stof s,const V3& a,const V3& b,const V3& c,const V3& e,const V3& n,uint32_t kleur) { const uint32_t i=Punt1(s,a,n,0,0,kleur),j=Punt1(s,b,n,Lang(b-a),0,kleur),k=Punt1(s,c,n,Lang(b-a),Lang(c-b),kleur),l=Punt1(s,e,n,0,Lang(c-b),kleur); Drie(s,i,j,k); Drie(s,i,k,l); }
    // A bar with its edges taken off a little: half sizes along three ways.
    void Blok(Stof s,const V3& m,const V3& vx,const V3& vy,const V3& vz,double x,double y,double z,uint32_t kleur,double rond=.0016)
    {
        rond=std::min({rond,x*.45,y*.45,z*.45}); const V3 as[3]={vx,vy,vz}; const double h[3]={x,y,z};
        for(int i=0;i<3;i++) for(double t:{-1.,1.}) { const int a=(i+1)%3,b=(i+2)%3; const V3 n=as[i]*t,c=m+n*h[i],u=as[a]*(h[a]-rond),v=as[b]*(h[b]-rond); Vier(s,c-u-v,c+u-v,c+u+v,c-u+v,n,kleur); }
        for(int i=0;i<3;i++) for(double t:{-1.,1.}) for(double q:{-1.,1.}) { const int a=(i+1)%3,b=(i+2)%3; const V3 n=Een(as[a]*t+as[b]*q),l=as[i]*(h[i]-rond),p=m+as[a]*(t*h[a])+as[b]*(q*(h[b]-rond)),r=m+as[a]*(t*(h[a]-rond))+as[b]*(q*h[b]); Vier(s,p-l,p+l,r+l,r-l,n,kleur); }
        for(double i:{-1.,1.}) for(double j:{-1.,1.}) for(double k:{-1.,1.}) { const V3 n=Een(vx*i+vy*j+vz*k),b=m+vx*(i*(x-rond))+vy*(j*(y-rond))+vz*(k*(z-rond)); const uint32_t p=Punt1(s,b+vx*(i*rond),n,0,0,kleur),q=Punt1(s,b+vy*(j*rond),n,0,0,kleur),o=Punt1(s,b+vz*(k*rond),n,0,0,kleur); Drie(s,p,q,o); }
    }
    // Something turned on a lathe: rings of a height along `as` and a radius. hard: every band has its own flat light.
    struct Ring { double z,r; uint32_t kleur; bool knik=false; };
    void Draaien(Stof s,const V3& voet,const V3& as,const std::vector<Ring>& ringen,int kanten)
    {
        const V3 ref=std::abs(as.z)<.9?V3{0.,0.,1.}:V3{1.,0.,0.},x=Een(Kruis(as,ref)),y=Kruis(as,x);
        for(size_t i=0;i+1<ringen.size();i++) {
            const Ring &a=ringen[i],&b=ringen[i+1]; const double dz=b.z-a.z,dr=b.r-a.r,l=std::hypot(dz,dr); if(l<1.e-9) continue; std::vector<uint32_t> v;
            const auto helling=[&](size_t q,double& nr,double& nz) { nr=dz/l; nz=-dr/l; const size_t o=q==i?i-1:i+1; if((q==i && i==0) || o+1>=ringen.size() || ringen[q].knik) return; const double z2=ringen[o+1].z-ringen[o].z,r2=ringen[o+1].r-ringen[o].r,l2=std::hypot(z2,r2); if(l2<1.e-9) return; nr+=z2/l2; nz-=r2/l2; const double k=std::hypot(nr,nz); nr/=k; nz/=k; };
            double ar,az,br,bz; helling(i,ar,az); helling(i+1,br,bz);
            for(int k=0;k<=kanten;k++) { const double h=2.*Pi*k/kanten; const V3 w=x*std::cos(h)+y*std::sin(h); v.push_back(Punt1(s,voet+as*a.z+w*a.r,w*ar+as*az,h*a.r,a.z,b.kleur)); v.push_back(Punt1(s,voet+as*b.z+w*b.r,w*br+as*bz,h*b.r,b.z,b.kleur)); }
            for(int k=0;k<kanten;k++) { const size_t q=size_t(k)*2; Drie(s,v[q],v[q+1],v[q+3]); Drie(s,v[q],v[q+3],v[q+2]); }
        }
    }
};

struct Snee { V3 at,op,r,heen; double half,s; };            // one cut through the road
Snee Bij(const Punt& p,double s,double half) { return {p.at,p.op,Kruis(p.op,p.voor),p.gang,half,s}; }

// One line of the profile that is drawn along the road: points beside the middle and up, with the side it looks to. y counts from the edge of the road, so that a wide road keeps its edges.
struct Lijnpunt { double y,z,ny,nz; };
struct Baanlijn { std::vector<Lijnpunt> p; bool rand; int kleur; };      // rand: y counts from the edge outward; kleur 0 that of the piece, 1 cream, 2 the piece but darker
const std::vector<Baanlijn>& Profiel(bool dek)
{
    static const auto maak=[](bool vol) {
        std::vector<Baanlijn> al; const auto rond=[](std::vector<std::pair<double,double>> q,bool toe) {
            std::vector<Lijnpunt> uit; for(size_t i=0;i<q.size();i++) { const auto a=q[i?i-1:0],b=q[std::min(q.size()-1,i+1)]; double y=b.second-a.second,z=-(b.first-a.first); const double l=std::hypot(y,z); y/=l; z/=l; if(toe) { y=-y; z=-z; } uit.push_back({q[i].first,q[i].second,y,z}); } return uit; };
        // The edge: up out of the road, round as a finger, and down along the outside.
        al.push_back({rond({{-.0290,.0000},{-.0262,.0018},{-.0240,.0062},{-.0226,.0140},{-.0208,.0215},{-.0172,.0272},{-.0120,.0300},{-.0066,.0288},{-.0026,.0246},{-.0006,.0184},{0.,.0100},{0.,.0010}},true),true,1});
        al.push_back({rond({{0.,.0010},{0.,-.0110},{-.0014,-.0164},{-.0050,-.0196},{-.0100,-.0206}},true),true,0});
        if(vol) al.push_back({{{-.0100,-.0206,0.,-1.},{-.0700,-.0206,0.,-1.}},true,2}); else { al.push_back({{{-.0100,-.0206,0.,-1.},{-.0290,-.0206,0.,-1.}},true,2}); al.push_back({{{-.0290,-.0206,-1.,0.},{-.0290,0.,-1.,0.}},true,2}); }
        return al;
    };
    static const std::vector<Baanlijn> vol=maak(true),open=maak(false); return dek?vol:open;
}

// A stretch of road through these cuts. dek: a closed floor; else only the two edges, and slats come in between.
void Weg(Maker& m,const std::vector<Snee>& q,bool dek,uint32_t kleur,double maat,bool kopvoor,bool kopachter)
{
    if(q.size()<2) return;
    const uint32_t onder=Meng(kleur,0x000000,.22);
    for(double kant:{-1.,1.}) for(const Baanlijn& l:Profiel(dek)) {
        const uint32_t c=l.kleur==1?Room:l.kleur==2?onder:kleur; std::vector<uint32_t> vorig;
        for(const Snee& s:q) { std::vector<uint32_t> nu; for(const Lijnpunt& p:l.p) nu.push_back(m.Punt1(Glans,s.at+s.r*(kant*(s.half+p.y*maat))+s.op*(p.z*maat),Een(s.r*(kant*p.ny)+s.op*p.nz),s.s,p.y,c)); for(size_t i=0;!vorig.empty() && i+1<nu.size();i++) { m.Drie(Glans,vorig[i],nu[i],nu[i+1]); m.Drie(Glans,vorig[i],nu[i+1],vorig[i+1]); } vorig=nu; }
    }
    if(dek) for(bool boven:{true,false}) {
        std::vector<uint32_t> vorig; for(const Snee& s:q) { std::vector<uint32_t> nu; const double y=s.half-(boven?.029:.070)*maat; for(double f:{-1.,1.}) nu.push_back(m.Punt1(boven?Mat:Glans,s.at+s.r*(f*y)+s.op*(boven?0.:-.0206*maat),s.op*(boven?1.:-1.),s.s,f*y,boven?kleur:onder)); if(!vorig.empty()) { m.Drie(boven?Mat:Glans,vorig[0],nu[0],nu[1]); m.Drie(boven?Mat:Glans,vorig[0],nu[1],vorig[1]); } vorig=nu; }
    }
    // Two ribs under it, that keep it stiff.
    if(maat>.5) for(double kant:{-1.,1.}) for(int vlak=0;vlak<3;vlak++) { std::vector<uint32_t> vorig; for(const Snee& s:q) { const double y0=kant*(s.half-.076),y1=kant*(s.half-.062),z0=-.0204,z1=-.036; const V3 a=s.at+s.r*(vlak==0?y0:vlak==1?y0:y1)+s.op*(vlak==1?z1:z0),b=s.at+s.r*(vlak==0?y0:y1)+s.op*z1,n=vlak==0?s.r*-kant:vlak==1?s.op*-1.:s.r*kant; const std::vector<uint32_t> nu{m.Punt1(Glans,a,n,0,0,onder),m.Punt1(Glans,b,n,0,0,onder)}; if(!vorig.empty()) { m.Drie(Glans,vorig[0],nu[0],nu[1]); m.Drie(Glans,vorig[0],nu[1],vorig[1]); } vorig=nu; } }
    // The two ends are shut.
    for(int e=0;e<2;e++) if(e?kopachter:kopvoor) { const Snee& s=e?q.back():q.front(); const V3 n=s.heen*(e?1.:-1.); if(dek) m.Vier(Glans,s.at+s.r*-(s.half-.01*maat),s.at+s.r*(s.half-.01*maat),s.at+s.r*(s.half-.01*maat)+s.op*(-.0206*maat),s.at+s.r*-(s.half-.01*maat)+s.op*(-.0206*maat),n,onder);
        for(double kant:{-1.,1.}) { const auto& l=Profiel(dek)[0].p; const uint32_t mid=m.Punt1(Glans,s.at+s.r*(kant*(s.half-.0125*maat))+s.op*(.008*maat),n,0,0,Room); uint32_t was=0; for(size_t i=0;i<l.size();i++) { const uint32_t nu=m.Punt1(Glans,s.at+s.r*(kant*(s.half+l[i].y*maat))+s.op*(l[i].z*maat),n,0,0,Room); if(i) m.Drie(Glans,mid,was,nu); was=nu; } } }
}

// A flat picture on the road: corners as metres ahead and beside, laid on it a hair above the plastic.
void Plak(Maker& m,const Racebaan& b,int baan,double s,const std::vector<std::pair<double,double>>& hoek,Stof stof,uint32_t kleur,double hoog)
{
    std::vector<uint32_t> v; V3 mid,mop; const double lang=b.banen[size_t(baan)].lang; for(const auto& [x,y]:hoek) { const Punt p=b.Op({baan,std::clamp(s+x,0.,lang)}); const V3 q=p.at+Kruis(p.op,p.voor)*y+p.op*hoog; mid=mid+q; mop=mop+p.op; v.push_back(m.Punt1(stof,q,p.op,x,y,kleur)); }
    const uint32_t c=m.Punt1(stof,mid*(1./double(hoek.size())),Een(mop),0,0,kleur); for(size_t i=0;i<v.size();i++) m.Drie(stof,c,v[i],v[(i+1)%v.size()]);
}
void Pijl(Maker& m,const Racebaan& b,int baan,double s,double breed,double dik,double punt,Stof stof,uint32_t kleur,double hoog)
{
    for(double k:{-1.,1.}) { Plak(m,b,baan,s,{{punt,0.},{punt*.5,k*breed*.5},{0.,k*breed},{-dik,k*breed},{punt*.5-dik,k*breed*.5},{punt-dik,0.}},stof,kleur,hoog); }
}

// The way to stand: from the floor up to under the road, in lengths that fit on each other.
void Poot(Maker& m,const V3& voet,double hoog,uint32_t kleur,bool dubbel,const V3& r)
{
    const V3 op{0.,0.,1.}; const auto paal=[&](const V3& p) {
        std::vector<Maker::Ring> q{{0.,0.,kleur,true},{0.,.042,kleur,true},{.004,.045,kleur},{.009,.043,kleur},{.014,.024,kleur},{.022,.0125,kleur,true}};
        for(double z=.5;z<hoog-.08;z+=.5) for(const auto& [dz,dr]:{std::pair{-.012,.0105},{-.010,.0145},{.010,.0145},{.012,.0110}}) q.push_back({z+dz,dr,dz>-.012 && dz<.012?kleur:Room,true});
        q.push_back({hoog-.010,.0105,Room,true}); q.push_back({hoog-.004,.019,kleur}); q.push_back({hoog,.021,kleur,true}); m.Draaien(Glans,p,op,q,14); };
    if(!dubbel) { paal(voet); return; }
    const double w=.135; for(double k:{-1.,1.}) paal(voet+r*(k*w));
    // Between two tall ones a cross at every storey.
    for(double z=.04;z+.42<hoog;z+=.5) for(double k:{-1.,1.}) { const V3 a=voet+r*(-k*w)+op*z,c=voet+r*(k*w)+op*(z+.42),d=Een(c-a); m.Draaien(Glans,a,d,{{0.,.005,Room,true},{Lang(c-a),.005,Room,true}},6); }
}
}

std::vector<Deel> Bouw(const Racebaan& b,const Kamer& k)
{
    std::vector<Deel> al; const V3 op{0.,0.,1.}; double totaal=0.; for(const Baanvak& v:b.banen) totaal+=v.lang; totaal=std::max(totaal,.1);
    // In the order in which he drives over them they come out of the box.
    std::vector<double> begin(b.banen.size(),1.); { double ver=0.; int nu=b.start; std::vector<char> was(b.banen.size(),0); for(size_t n=0;nu>=0 && n<=b.banen.size() && !was[size_t(nu)];n++) { was[size_t(nu)]=1; begin[size_t(nu)]=ver/totaal; ver+=b.banen[size_t(nu)].lang; nu=b.banen[size_t(nu)].na.empty()?-1:b.banen[size_t(nu)].na[0]; } }
    const auto ergens=[&](const V3& p,double hoog,int baan,double s) {      // does another stretch of road pass here under this one?
        for(size_t w=0;w<b.banen.size();w++) for(size_t i=0;i<b.banen[w].p.size();i+=3) { const V3& q=b.banen[w].p[i].at; if(q.z<p.z-.05 || q.z>p.z+hoog-.03) continue; if(int(w)==baan && std::abs(double(i)*b.banen[w].stap-s)<.6) continue; if(std::hypot(q.x-p.x,q.y-p.y)<Half+.10) return true; }
        return false; };
    double poot=.35;
    for(size_t w=0;w<b.banen.size();w++) {
        const Baanvak& v=b.banen[w]; const Stuk& st=b.stukken[size_t(v.stuk)]; const uint32_t kleur=Tinten[st.kleur&3]; const int delen=std::max(1,int(std::ceil(v.lang/2.4)));
        for(int deel=0;deel<delen;deel++) {
            const double s0=v.lang*deel/delen,s1=v.lang*(deel+1)/delen; Deel d; d.stuk=v.stuk; d.op=begin[w]+s0/totaal; Maker m{d};
            // ---- The road itself, in stretches of one kind: closed, slats, or nothing at all.
            const auto soort=[&](double s) { const uint16_t q=b.Op({int(w),s}).soort; return q&(Vlucht|Heft)?2:q&(Rond|Draait)?1:0; };
            for(double s=s0;s<s1-1.e-6;) {
                const int hoe=soort(s+.004); double e=s; while(e<s1-1.e-6 && soort(std::min(e+.004,v.lang))==hoe) e+=.03; e=std::min(e,s1);
                if(hoe<2) {
                    std::vector<Snee> q; const double van=s<1.e-6?.0008:s,tot=e>v.lang-1.e-6?v.lang-.0008:e; double laatst=-1.; Punt was;
                    for(double t=van;;t=std::min(tot,t+.03)) { const Punt p=b.Op({int(w),t}); const bool eind=t>=tot-1.e-9; if(laatst<0. || eind || Dot(p.gang,was.gang)<.9988 || Dot(p.op,was.op)<.9988 || std::abs(p.half-was.half)>.004 || t-laatst>=.27) { q.push_back(Bij(p,t,p.half)); laatst=t; was=p; } if(eind) break; }
                    Weg(m,q,hoe==0,kleur,1.,s<1.e-6 || soort(std::max(0.,s-.004))!=hoe,e>v.lang-1.e-6 || soort(std::min(v.lang,e+.004))!=hoe);
                    if(hoe==1) for(double t=std::ceil(van/.052)*.052+.014;t<tot-.014;t+=.052) { const Punt p=b.Op({int(w),t}); m.Blok(Glans,p.at-p.op*.0075,p.gang,Kruis(p.op,p.voor),p.op,.0135,p.half-.024,.0072,(int(t/.052+.5)%6)==0?Room:kleur,.002); }
                }
                s=e+(e>=s1-1.e-6?1.:0.);
            }
            // ---- What is on it.
            for(double s=std::ceil((s0+.02)/.24)*.24;s<s1-.02;s+=.24) {
                const Punt p=b.Op({int(w),s}); if(p.soort&(Vlucht|Heft|Rond|Draait) || s<.10 || s>v.lang-.14) continue; const int nr=int(s/.24+.5);
                if(p.soort&(Duwt|Lanceert)) { Pijl(m,b,int(w),s,.105,.045,.075,Stof(Licht0+nr%3),p.soort&Duwt?0xffb347:0x7dfff0,.0012); if(p.soort&Duwt) Pijl(m,b,int(w),s+.12,.105,.045,.075,Stof(Licht0+(nr+1)%3),0xffb347,.0012); }
                else if(std::abs(p.bocht)>.55) { if(nr%2==0) Pijl(m,b,int(w),s,.055,.022,.045,Mat,Meng(Room,kleur,.12),.0010); }
                else Plak(m,b,int(w),s,{{-.052,-.006},{0.,-.0068},{.052,-.006},{.052,.006},{0.,.0068},{-.052,.006}},Mat,Meng(Room,kleur,.12),.0010);
            }
            // The edge of a jump: a warning in two colours, and wings that catch him on the other side.
            for(double s=s0;s<s1;s+=.03) { const bool nu=b.Op({int(w),s}).soort&Vlucht,straks=b.Op({int(w),std::min(v.lang,s+.03)}).soort&Vlucht; if(nu==straks) continue; for(int i=-4;i<4;i++) { const double y=i*.041,x=nu?.075:-.045; Plak(m,b,int(w),s,{{x-.030,y+.004},{x+.022,y+.004},{x+.030,y+.037},{x-.022,y+.037}},Mat,i&1?Room:0xee4035,.0014); } }
            // ---- The key in the joint: a butterfly, half in this piece and half in the next.
            const auto sleutel=[&](int x,int y) { for(int q:{1,2,0,3}) if(q!=(x&3) && q!=(y&3)) return Tinten[q]; return Room; }; const auto buur=[&](const std::vector<int>& q) { return q.empty()?-1:int(b.stukken[size_t(b.banen[size_t(q[0])].stuk)].kleur); };
            if(deel==0 && soort(.01)==0) Plak(m,b,int(w),0.,{{0.,-.017},{.034,-.036},{.034,.036},{0.,.017}},Mat,sleutel(st.kleur,buur(v.voor)<0?st.kleur:buur(v.voor)),.0016);
            if(deel==delen-1 && soort(v.lang-.01)==0) Plak(m,b,int(w),v.lang,{{0.,-.017},{0.,.017},{-.034,.036},{-.034,-.036}},Mat,sleutel(st.kleur,buur(v.na)<0?st.kleur:buur(v.na)),.0016);
            // ---- The push: a violet shell on both sides with a light in it.
            for(double s=s0;s<s1;s+=.03) { const Punt p=b.Op({int(w),s}); if(!(p.soort&Duwt) || std::abs(s-v.lang*.5)>.0151) continue; const V3 r=Kruis(p.op,p.voor); for(double kant:{-1.,1.}) { const V3 c=p.at+r*(kant*(p.half+.036))+p.op*.016; m.Blok(Glans,c,p.voor,r,p.op,.17,.030,.040,0x7b52d6,.012); m.Blok(Licht1,c+p.op*.041,p.voor,r,p.op,.12,.010,.003,0xffb347,.001); m.Blok(Glans,c-p.op*.045,p.voor,r,p.op,.13,.022,.010,Donker,.002); } }
            // ---- The launcher has walls, so that he goes straight.
            { std::vector<Snee> q; for(double s=std::max(s0,.02);s<=std::min(s1,v.lang-.10)+1.e-9;s+=.06) if(const Punt p=b.Op({int(w),s});p.soort&Lanceert) q.push_back(Bij(p,s,p.half)); if(q.size()>1) for(double kant:{-1.,1.}) { std::vector<uint32_t> vorig; for(size_t i=0;i<q.size();i++) { const double u=double(i)/double(q.size()-1),h=.030+.045*Zacht(std::min(u,1.-u)*5.); const Snee& s=q[i]; const V3 a=s.at+s.r*(kant*(s.half+.0005)); const std::vector<uint32_t> nu{m.Punt1(Glans,a,s.r*kant,0,0,0xee4035),m.Punt1(Glans,a+s.op*h,s.r*kant,0,0,0xee4035),m.Punt1(Glans,a+s.op*h,s.op,0,0,Room),m.Punt1(Glans,a+s.op*h-s.r*(kant*.010),s.op,0,0,Room),m.Punt1(Glans,a+s.op*h-s.r*(kant*.010),s.r*-kant,0,0,0xee4035),m.Punt1(Glans,a+s.op*.012-s.r*(kant*.010),s.r*-kant,0,0,0xee4035)}; if(!vorig.empty()) for(size_t j=0;j<6;j+=2) { m.Drie(Glans,vorig[j],nu[j],nu[j+1]); m.Drie(Glans,vorig[j],nu[j+1],vorig[j+1]); } vorig=nu; } } }
            // ---- A lift: four rails with a rung now and then, from below the lowest road to above the highest.
            if(deel==0 && st.soort==Soort::Lift) {
                double z0=1.e9,z1=-1.e9; V3 at,vo; for(const Punt& p:v.p) if(p.soort&Heft) { z0=std::min(z0,p.at.z); z1=std::max(z1,p.at.z); at=p.at; vo=p.voor; }
                if(z1>z0) { vo=Een({vo.x,vo.y,0.}); const V3 r=Kruis(op,vo); const double onder=std::max(k.Vloer({at.x,at.y,z0}),z0-.6),lang=z1-onder+.10;
                    for(double x:{-.21,.21}) for(double y:{-.215,.215}) { std::vector<Maker::Ring> q{{0.,.030,Donker,true},{.010,.030,Donker,true},{.012,.0125,Room,true}}; for(double z=.4;z<lang-.05;z+=.4) for(const auto& [dz,dr]:{std::pair{-.01,.0125},{-.008,.0165},{.008,.0165},{.01,.0125}}) q.push_back({z+dz,dr,dz>-.01 && dz<.01?kleur:Room,true}); q.push_back({lang-.012,.0125,Room,true}); q.push_back({lang-.006,.020,kleur}); q.push_back({lang+.012,.018,kleur}); q.push_back({lang+.020,0.,kleur}); m.Draaien(Glans,{at.x+vo.x*x+r.x*y,at.y+vo.y*x+r.y*y,onder},op,q,12); }
                    for(double z=onder+.4;z<z1-.05;z+=.4) for(double y:{-.215,.215}) { const V3 a{at.x-vo.x*.21+r.x*y,at.y-vo.y*.21+r.y*y,z}; m.Draaien(Glans,a,vo,{{0.,.006,kleur,true},{.42,.006,kleur,true}},8); }
                }
            }
            // ---- What it stands on: a post at every joint and in between, where the floor is free and no other road passes.
            d.vloer=1.e9;
            for(double s=s0;s<s1;s+=.06) {
                const Punt p=b.Op({int(w),s}); d.vloer=std::min(d.vloer,k.Vloer(p.at)); poot+=.06; if(poot<.62 || p.soort&(Vlucht|Heft|Rond|Draait) || p.op.z<.9 || std::abs(p.gang.z)>.75) continue;
                const V3 onder=p.at-p.op*.036; const double vloer=k.Vloer(onder-op*.01),hoog=onder.z-vloer; if(hoog<.012 || hoog>4.6) { if(hoog<.012) poot=.3; continue; }
                const V3 voet{onder.x,onder.y,vloer}; if(hoog>.05 && !k.Zuil(voet+op*.012,hoog-.05)) continue; if(ergens(voet,hoog,int(w),s)) continue; const V3 r=Een(V3{Kruis(p.op,p.voor).x,Kruis(p.op,p.voor).y,0.}); const bool dubbel=hoog>.9 && k.Zuil(voet+r*.135+op*.012,hoog-.05) && k.Zuil(voet-r*.135+op*.012,hoog-.05) && std::abs(k.Vloer(voet+r*.135+op*.01)-vloer)<.02 && std::abs(k.Vloer(voet-r*.135+op*.01)-vloer)<.02;
                if(hoog<.05) m.Draaien(Glans,voet,op,{{0.,.030,Tinten[(st.kleur+1)&3],true},{hoog,.024,Tinten[(st.kleur+1)&3],true}},12); else Poot(m,voet,hoog,Tinten[(st.kleur+1)&3],dubbel,r);
                if(dubbel || hoog>=.05) m.Blok(Glans,p.at-p.op*.040,p.voor,Kruis(p.op,p.voor),p.op,.020,dubbel?.160:.105,.0045,Tinten[(st.kleur+1)&3],.002);
                poot=0.;
            }
            // The feet of a loop: a hoop is held at both sides, as wide as it is.
            if(d.vloer>1.e8) d.vloer=0.;
            if(!d.Leeg()) al.push_back(std::move(d));
        }
    }
    return al;
}

Deel Duwblok()
{
    Deel d; Maker m{d}; const V3 x{1.,0.,0.},y{0.,1.,0.},z{0.,0.,1.};
    m.Blok(Glans,{-.022,0.,.040},x,y,z,.022,.095,.030,0xee4035,.010); m.Blok(Mat,{.003,0.,.042},x,y,z,.004,.075,.020,Donker,.003); m.Blok(Glans,{-.022,0.,.078},x,y,z,.012,.030,.012,Room,.005);
    m.Draaien(Glans,{-.022,0.,.086},z,{{0.,.010,Room,true},{.022,.010,Room,true},{.026,.022,0xffc21f},{.040,.027,0xffc21f},{.054,.022,0xffc21f},{.060,.010,0xffc21f},{.061,0.,0xffc21f}},18); return d;
}
Deel Veer()
{
    Deel d; Maker m{d}; constexpr int slagen=9,per=12; constexpr double R=.026,r=.0042; std::vector<uint32_t> vorig;
    for(int i=0;i<=slagen*per;i++) { const double h=2.*Pi*i/per,x=-double(i)/(slagen*per); const V3 uit{0.,std::cos(h),std::sin(h)},mid=uit*R+V3{x,0.,.040}; std::vector<uint32_t> nu; for(int k=0;k<=6;k++) { const double q=2.*Pi*k/6; const V3 n=uit*std::cos(q)+V3{1.,0.,0.}*std::sin(q); nu.push_back(m.Punt1(Metaal,{mid.x+n.x*r*3.2,mid.y+n.y*r,mid.z+n.z*r},n,0,0,0xd7dde4)); } for(size_t k=0;!vorig.empty() && k<6;k++) { m.Drie(Metaal,vorig[k],nu[k],nu[k+1]); m.Drie(Metaal,vorig[k],nu[k+1],vorig[k+1]); } vorig=nu; }
    return d;
}
Deel Schotel()
{
    Deel d; Maker m{d}; const V3 x{1.,0.,0.},y{0.,1.,0.},z{0.,0.,1.}; m.Blok(Mat,{0.,0.,-.008},x,y,z,.198,.176,.008,0xffc21f,.004); for(double k:{-1.,1.}) { m.Blok(Glans,{0.,k*.184,.004},x,y,z,.198,.010,.016,Room,.006); m.Blok(Licht1,{0.,k*.150,.0006},x,y,z,.16,.006,.001,0x7dfff0,.0004); for(double q:{-1.,1.}) m.Draaien(Glans,{q*.21,k*.215,-.030},z,{{0.,.018,Donker,true},{.004,.022,Donker},{.040,.022,Donker},{.044,.018,Donker,true}},14); }
    m.Blok(Glans,{0.,0.,-.024},x,y,z,.05,.20,.009,Donker,.003); return d;
}

// ---- The doll's house. Three storeys as his own has, and a little track that runs round it from the attic to the garden.
std::vector<Punt> HuisjeWeg()
{
    std::vector<Punt> al; const int n=260; std::vector<V3> p; for(int i=0;i<=n;i++) { const double u=double(i)/n,h=-.5*Pi+2.*Pi*2.*u; const double rx=.505-.09*Zacht((.5-u)*2.4),ry=.355-.06*Zacht((.5-u)*2.4); p.push_back({rx*std::cos(h),ry*std::sin(h),.90-.80*Zacht(u*1.04)+.012*std::sin(h*3.)}); }
    for(int i=0;i<=n;i++) { Punt q; q.at=p[size_t(i)]; q.gang=q.voor=Een(p[size_t(std::min(n,i+1))]-p[size_t(std::max(0,i-1))]); const V3 r=Een(Kruis({0.,0.,1.},q.voor)); q.op=Een(Kruis(q.voor,r)-r*-.16); q.op=Een(q.op-q.voor*Dot(q.op,q.voor)); q.half=.034; al.push_back(q); }
    return al;
}
Deel Huisje()
{
    Deel d; Maker m{d}; const V3 x{1.,0.,0.},y{0.,1.,0.},z{0.,0.,1.}; const uint32_t muur=0xf6efe0,hout=0xd9a86c,dak=0x7b52d6;
    m.Blok(Glans,{0.,0.,.012},x,y,z,.62,.46,.012,hout,.006); m.Blok(Mat,{0.,0.,.028},x,y,z,.60,.44,.006,0x5cb85c,.004);
    struct Laag1 { double x,y,bx,by,z0,z1; }; const Laag1 lagen[]={{0.,.02,.34,.215,.034,.330},{-.03,.02,.285,.185,.354,.630},{.03,.03,.185,.145,.654,.850}};
    for(const Laag1& l:lagen) {
        const double h=(l.z1-l.z0)*.5; m.Blok(Mat,{l.x,l.y,l.z0+h},x,y,z,l.bx,l.by,h,muur,.006); m.Blok(Glans,{l.x,l.y,l.z1+.012},x,y,z,l.bx+.030,l.by+.030,.012,dak,.006);
        // Windows on all sides, with light in them.
        const auto raam=[&](const V3& c,const V3& langs,const V3& uit,double b,double hh) { m.Blok(Glans,c,langs,uit,z,b+.012,.006,hh+.012,Room,.002); m.Blok(Lamp,c+uit*.004,langs,uit,z,b,.004,hh,Warm,.001); m.Blok(Glans,c+uit*.007,langs,uit,z,.004,.003,hh,Room,.001); m.Blok(Glans,c+uit*.007,langs,uit,z,b,.003,.004,Room,.001); };
        const double zz=l.z0+h+.012; const int nx=l.bx>.25?3:2; for(int i=0;i<nx;i++) { const double q=l.x+(i-(nx-1)*.5)*2.*l.bx/nx; if(l.z0>.1 || i!=1) raam({q,l.y-l.by,zz},x,y*-1.,.048,.058); raam({q,l.y+l.by,zz},x,y,.048,.058); } for(double k:{-1.,1.}) raam({l.x+k*l.bx,l.y,zz},y,x*k,.055,.058);
    }
    m.Blok(Glans,{0.,.02-.215-.004,.034+.090},x,y,z,.045,.008,.090,0x12a5a0,.004); m.Draaien(Glans,{.028,.02-.215-.012,.120},y*-1.,{{0.,.006,0xffc21f,true},{.006,.007,0xffc21f},{.010,0.,0xffc21f}},10); m.Blok(Glans,{0.,-.235,.040},x,y,z,.075,.028,.006,Room,.003);
    for(const auto& [bx,by,s]:{std::array<double,3>{-.50,.33,1.},{.50,.34,.85},{.52,-.33,.7},{-.53,-.34,.6}}) { m.Draaien(Mat,{bx,by,.034},z,{{0.,.010*s,0x9a6b3f,true},{.05*s,.009*s,0x9a6b3f,true}},8); m.Draaien(Mat,{bx,by,.034+.045*s},z,{{0.,0.,0x3f9b57},{.004*s,.050*s,0x3f9b57},{.05*s,.046*s,0x4caf65},{.10*s,.028*s,0x57bd70},{.13*s,0.,0x57bd70}},12); }
    // The little track, in the four colours, on little posts.
    const std::vector<Punt> weg=HuisjeWeg(); const size_t per=weg.size()/8; for(size_t i=0;i+1<weg.size();i+=per) { std::vector<Snee> q; for(size_t j=i;j<=std::min(weg.size()-1,i+per);j+=2) q.push_back(Bij(weg[j],double(j)*.01,weg[j].half)); Weg(m,q,true,Tinten[(i/per)&3],.34,i==0,i+per>=weg.size()-1); }
    for(size_t i=14;i<weg.size();i+=21) { const V3 p=weg[i].at; bool vrij=p.z>.06; for(size_t j=0;j<weg.size() && vrij;j+=2) if(weg[j].at.z<p.z-.05 && std::hypot(weg[j].at.x-p.x,weg[j].at.y-p.y)<.05) vrij=false; if(vrij) m.Draaien(Glans,{p.x,p.y,.034},z,{{0.,.014,Room,true},{.004,.014,Room,true},{.006,.0045,Room,true},{p.z-.034-.007,.0045,Room,true}},8); }
    // On the roof a flag, so that he sees from across the room what it is: black and white squares.
    m.Draaien(Glans,{.12,.03,.874},z,{{0.,.005,Room,true},{.20,.004,Room,true},{.206,.008,0xffc21f},{.216,0.,0xffc21f}},8); for(int i=0;i<5;i++) for(int j=0;j<3;j++) m.Blok(Mat,{.127+.012+i*.024,.03,.874+.125+j*.024},x,y,z,.012,.002,.012,(i+j)&1?Room:Donker,.0004);
    return d;
}
Deel Wagentje()
{
    Deel d; Maker m{d}; const V3 x{1.,0.,0.},y{0.,1.,0.},z{0.,0.,1.}; m.Blok(Glans,{0.,0.,.013},x,y,z,.029,.0135,.0065,0xee4035,.004); m.Blok(Glans,{-.004,0.,.023},x,y,z,.014,.0115,.0055,Donker,.003); for(double a:{-.017,.017}) for(double k:{-1.,1.}) m.Draaien(Mat,{a,k*.010,.0065},y*k,{{0.,.0065,Donker,true},{.005,.0065,Donker,true},{.0052,.0035,Room,true},{.0055,0.,Room,true}},12); return d;
}
}
