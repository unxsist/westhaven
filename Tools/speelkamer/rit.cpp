// Drives a toy track with a hand that only holds the gas, and writes what happens.
//   rit <0|1|2> <seconds> [cars] [lang breed as top] [-v]
#include "../../Tests/RacebaanWereld.h"
#include "../../Tests/RacebaanLens.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
using namespace island::racebaan;
int main(int argc,char** argv)
{
    const int welke=argc>1?std::atoi(argv[1]):0; const double duur=argc>2?std::atof(argv[2]):60.; const int hoeveel=argc>3?std::atoi(argv[3]):1; const bool veel=!std::strcmp(argv[argc-1],"-v");
    racetest::Huis huis; Racebaan b; Klaar(b,welke,{{6.7,15.1,5.1},0.}); b.Reken(&huis); Rit r; r.Zet(b,hoeveel); if(argc>7) for(Auto& a:r.autos) a.maat=Verklein(std::atof(argv[4]),std::atof(argv[5]),std::atof(argv[6]),std::atof(argv[7]));
    Kijker lens; racetest::Lensmaat maat; if(const char* v=std::getenv("BEELD")) maat.beeld=std::atof(v);      // BEELD=1.19: half a screen, 2.39: his wide one
    const bool lijst=!std::strcmp(argv[argc-1],"-l"); double pech=0.; Hand h; h.gas=1.; const char* const st[]={"drives","pulls","falls","back"}; int stuk=-1,stand=-1,ronde=0; double laatst=0.,top=0.,laag=9.,som=0.; int n=0;
    for(double t=0.;t<duur;t+=1./60.) {
        r.Stap(b,huis,h,1./60.); const Auto& a=r.autos[0]; lens.Stap(b,huis,a,1./60.,t==0.); const double uit=maat.uit+maat.weg; maat.Maat(lens,a,b,huis,1./60.); if(maat.uit+maat.weg>uit) pech+=1./60.; else { if(pech>0. && lijst) std::printf("  lost for %.2f s until %.2f at %.2f %.2f %.2f\n",pech,t,a.at.x,a.at.y,a.at.z); pech=0.; } if(lijst && maat.hef.size() && maat.hef.back()>12.3f) std::printf("  heave %.0f at %.2f: %.2f %.2f %.2f, lens %.2f %.2f %.2f\n",double(maat.hef.back()),t,a.at.x,a.at.y,a.at.z,lens.oog.x,lens.oog.y,lens.oog.z); const int s=b.banen[size_t(a.plek.baan)].stuk; if(a.stand==Auto::Rijdt) { top=std::max(top,a.v); laag=std::min(laag,a.v); som+=a.v; ++n; }
        if(veel && (s!=stuk || int(a.stand)!=stand)) std::printf("%6.2f  %2d %-8s %-6s v %.2f  at %.2f %.2f %.2f\n",t,s,Naam(b.stukken[size_t(s)].soort),st[a.stand],a.v,a.at.x,a.at.y,a.at.z);
        stuk=s; stand=a.stand; if(a.ronde!=ronde) { std::printf("round %d after %.1f s\n",a.ronde,t-laatst); laatst=t; ronde=a.ronde; }
    }
    const Auto& a=r.autos[0]; std::printf("rounds %d, speed %.2f to %.2f, mean %.2f; bumps %d landings %d falls %d jumps %d loops %d pushes %d launches %d\n",a.ronde,laag,top,som/std::max(1,n),a.botst,a.landt,a.viel,a.sprong,a.lus,a.geduwd,a.schoot); maat.Zeg("lens"); return 0;
}
