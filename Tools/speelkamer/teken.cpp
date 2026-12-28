// Draws a toy track: from above, floor by floor, and from the side; and says which piece stands in something.
//   teken <0|1|2> plan <out-prefix>        the three that lie ready (0 on the carpet of his bedroom)
#include "../../Tests/RacebaanWereld.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
using namespace island::racebaan;
static const char* const MisNaam[]={"niets","krom","steil","dicht","baan","vol"};
struct Beeld { int W,H; std::vector<unsigned char> p; Beeld(int w,int h):W(w),H(h),p(size_t(w*h*3)) {} void Punt1(int x,int y,const double c[3],double a=1.) { if(x<0||y<0||x>=W||y>=H) return; for(int k=0;k<3;k++) { auto& q=p[size_t((y*W+x)*3+k)]; q=(unsigned char)(q*(1.-a)+c[k]*a); } } void Vlek(double x,double y,double r,const double c[3],double a=1.) { for(int j=int(y-r);j<=int(y+r);j++) for(int i=int(x-r);i<=int(x+r);i++) if((i-x)*(i-x)+(j-y)*(j-y)<=r*r) Punt1(i,j,c,a); } bool Schrijf(const std::string& n) const { FILE* f=std::fopen(n.c_str(),"wb"); if(!f) return false; std::fprintf(f,"P6\n%d %d\n255\n",W,H); std::fwrite(p.data(),1,p.size(),f); std::fclose(f); return true; } };
static const double Kleur[4][3]={{235,70,90},{40,170,190},{250,190,50},{130,90,210}};
int main(int argc,char** argv)
{
    const int welke=argc>1?std::atoi(argv[1]):0; const std::string uit=argc>3?argv[3]:"tmp/plan"; racetest::Huis huis; Racebaan b; Klaar(b,welke,{{6.7,15.1,5.1},0.}); int mis=0;
    // Every piece against the house and the others.
    for(size_t i=0;i<b.stukken.size();i++) { Mis m=Mis::Niets; if(!b.Past(huis,b.stukken[i],&m,int(i))) { ++mis; const Stuk& s=b.stukken[i]; std::printf("MIS %2d %-8s %-5s van %.2f %.2f %.2f naar %.2f %.2f %.2f",int(i),Naam(s.soort),MisNaam[int(m)],s.van.at.x,s.van.at.y,s.van.at.z,s.naar.at.x,s.naar.at.y,s.naar.at.z);
        int n=0; double krom=0.,steil=0.; for(const Baanvak& v:b.banen) if(v.stuk==int(i)) for(const Punt& p:v.p) { krom=std::max(krom,std::abs(p.bocht)); steil=std::max(steil,std::abs(p.voor.z)); const V3 r=Kruis(p.op,p.voor); for(double w=-.21;w<.22;w+=.0525) for(double h:{-.05,-.024,.02,.11,.25,.35}) if(!huis.Vrij(p.at+r*w+p.op*h) && n<4) { ++n; const V3 q=p.at+r*w+p.op*h; std::printf("  [%.2f %.2f %.2f]",q.x,q.y,q.z); } } std::printf("  krom %.2f steil %.2f\n",krom,steil); } }
    double hoog=0.,laag=9.; for(const Baanvak& v:b.banen) for(const Punt& p:v.p) { hoog=std::max(hoog,p.hoogst<9.?p.hoogst:0.); laag=std::min(laag,p.hoogst); }
    std::printf("%d pieces, %.1f m, once round %.1f m, %s, start %d; %d wrong; slowest place %.2f m/s\n",int(b.stukken.size()),b.Lengte(),b.omloop,b.Gesloten()?"round":"OPEN",b.start,mis,laag);
    if(argc<=2 || std::strcmp(argv[2],"plan")) return mis?1:0;
    double x0=1e9,x1=-1e9,y0=1e9,y1=-1e9; for(const Baanvak& v:b.banen) for(const Punt& p:v.p) { x0=std::min(x0,p.at.x); x1=std::max(x1,p.at.x); y0=std::min(y0,p.at.y); y1=std::max(y1,p.at.y); } x0-=1.; x1+=1.; y0-=1.; y1+=1.;
    const double S=std::min(1400./(x1-x0),1100./(y1-y0)); const struct { double van,tot,kijk; const char* naam; } laag1[]={{-9.,4.7,2.6,"0"},{4.7,9.4,7.4,"1"},{9.4,99.,12.,"2"}};
    for(const auto& l:laag1) {
        bool iets=false; for(const Baanvak& v:b.banen) for(const Punt& p:v.p) iets|=p.at.z>l.van && p.at.z<l.tot; if(!iets) continue;
        Beeld im(int((x1-x0)*S),int((y1-y0)*S)); const double vloer=l.van<0.?0.:l.van<9.?5.:9.8;
        for(int j=0;j<im.H;j++) for(int i=0;i<im.W;i++) { const double x=x0+(i+.5)/S,y=y0+(j+.5)/S; double z=huis.Vloer({x,y,vloer+2.}); const bool dicht=!huis.Vrij({x,y,vloer+1.6}); const double t=std::clamp((z-vloer)/2.,-.2,1.); double g=z<vloer-.6?150.:245.-120.*std::max(0.,t); if(dicht) g=60.; const double g2=std::floor(x)!=std::floor(x-1./S) || std::floor(y)!=std::floor(y-1./S)?g*.93:g; const double c[3]={g2,g2,g2*(z<vloer-.6?1.08:1.)}; im.Punt1(i,j,c); }
        for(const Baanvak& v:b.banen) for(size_t i=0;i<v.p.size();i++) { const Punt& p=v.p[i]; if(p.at.z<=l.van || p.at.z>=l.tot) continue; const V3 r=Kruis(p.op,p.voor); const double* k=Kleur[b.stukken[size_t(v.stuk)].kleur&3]; const double z=std::clamp(.55+.45*(p.at.z-vloer)/2.5,.45,1.); double c[3]={k[0]*z,k[1]*z,k[2]*z}; if(p.soort&Vlucht) { if(i%6<3) im.Vlek((p.at.x-x0)*S,(p.at.y-y0)*S,2.,c); continue; }
            for(int w=-6;w<=6;w++) { const V3 q=p.at+r*(Half*w/6.); im.Vlek((q.x-x0)*S,(q.y-y0)*S,S*.02,c,std::abs(w)==6?1.:.75); } if(i%14==0) { const double wit[3]={255,255,255}; for(int q=0;q<5;q++) { const V3 a=p.at+p.voor*(.02*q); im.Vlek((a.x-x0)*S,(a.y-y0)*S,1.2,wit); } } }
        im.Schrijf(uit+l.naam+".ppm"); std::printf("%s%s.ppm %d x %d\n",uit.c_str(),l.naam,im.W,im.H);
    }
    return mis?1:0;
}
