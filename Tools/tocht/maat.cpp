// Writes the measures of the hollow volcano for the models (Tools/tocht/*.py): c++ -std=c++20 -O1 -ISource/Eiland Tools/tocht/maat.cpp Source/Eiland/IslandTochtHol.cpp -o tmp/maat && tmp/maat > Tools/tocht/maat.json
// `maat check` prints what is steep, sharp or too close instead.
#include "IslandTochtHol.h"
#include <algorithm>
#include <cstdio>
#include <cstring>
using namespace island::tocht::hol;
int main(int n,char** a)
{
    const Rondbaan& s=Rails();
    if(n>1 && !std::strcmp(a[1],"check")) {
        std::printf("rails %d m: halt %.0f, chain %.0f to %.0f, hall %.0f, curtain %.0f, head %.0f, out %.0f; first (%.1f,%.1f,%.1f) last (%.1f,%.1f,%.1f)\n",s.n-1,s.hal,s.klim0,s.klim1,s.zaal0,s.gordijn,s.kop,s.uit,s.p[0][0],s.p[0][1],s.p[0][2],s.p[s.n-1][0],s.p[s.n-1][1],s.p[s.n-1][2]);
        double muur=1e9,draak=1e9; int mi=0,di=0; double maxk=0.,maxs=-9,mins=9; int ki=0;
        for(int i=0;i<s.n-1;i+=1) { const int m=s.n-1; const auto P=[&](int k){ return s.p[((i+k)%m+m)%m]; }; const float *p=P(0),*q=P(4),*o=P(-4); const double x0=p[0]-o[0],y0=p[1]-o[1],x1=q[0]-p[0],y1=q[1]-p[1]; const double k=std::atan2(x0*y1-y0*x1,x0*x1+y0*y1)/4.,h=(q[2]-o[2])/8.;
            if(std::abs(k)>std::abs(maxk)) { maxk=k; ki=i; } maxs=std::max(maxs,h); mins=std::min(mins,h);
            if(i>=s.zaal0+3 && i<s.uit-2) { Gat g; if(Hal(p[0]+Cx,p[1]+Cy,g) && g.room<muur) { muur=g.room; mi=i; } double z,u,w; if(OpDraak(p[0]+Cx,p[1]+Cy,6.,z,u,w)) { double hf,hg; Omvang(u,hf,hg); const double e=std::abs(w)>hf?std::hypot(std::abs(w)-hf,std::max(0.,p[2]-Vloer0-hg*.5)):p[2]-z; if(e<draak) { draak=e; di=i; } } }
            if(i%40==0) { const double x=p[0],y=p[1]; std::printf("%5d r %6.1f h %6.1f z %6.2f lean %5.2f bend %6.3f steep %5.2f\n",i,std::hypot(x,y),std::atan2(y,x)/Rad,p[2],p[3],k,h); } }
        std::printf("nearest wall %.1f at %d, dragon %.1f at %d, sharpest %.3f (r %.1f) at %d, steepest %.2f %.2f\n",muur,mi,draak,di,maxk,1./std::abs(maxk),ki,maxs,mins); return 0;
    }
    std::printf("{\"cx\":%.3f,\"cy\":%.3f,\"poort\":%.6f,\"vloer\":%.2f,\"lava\":%.2f,\"hoog\":%.2f,\n\"rails\":[",Cx,Cy,Poort,Vloer0,Lava0,Hoog0);
    for(int i=0;i<s.n;i++) std::printf("%s[%.3f,%.3f,%.3f,%.4f]",i?",":"",s.p[i][0],s.p[i][1],s.p[i][2],s.p[i][3]);
    std::printf("],\n\"hal\":%.2f,\"klim0\":%.2f,\"klim1\":%.2f,\"zaal0\":%.2f,\"gordijn\":%.2f,\"kop\":%.2f,\"uit\":%.2f,\n\"wand\":[",s.hal,s.klim0,s.klim1,s.zaal0,s.gordijn,s.kop,s.uit);
    for(int d=0;d<360;d++) std::printf("%s%.3f",d?",":"",Wand(d*Rad));
    std::printf("],\n\"oever\":[");
    for(int d=0;d<360;d++) std::printf("%s%.3f",d?",":"",Oever(d*Rad));
    std::printf("],\n\"eiland\":[");
    for(int d=0;d<360;d++) std::printf("%s%.3f",d?",":"",Eiland(d*Rad));
    std::printf("],\n\"draak\":[");
    for(int i=0;i<=160;i++) { double f,h; Omvang(i,f,h); std::printf("%s[%d,%.3f,%.3f]",i?",":"",i,f,h); } std::printf("],\n\"gang\":[");
    for(size_t i=0;i<Gang.size();i++) std::printf("%s[%.2f,%.2f,%.2f,%.2f,%.2f]",i?",":"",Gang[i].r,Gang[i].w,Gang[i].z,Gang[i].half,Gang[i].high);
    std::printf("],\n\"klim\":[");
    for(size_t i=0;i<Klim.size();i++) std::printf("%s[%.2f,%.2f,%.2f,%.2f,%.2f]",i?",":"",Klim[i].r,Klim[i].w,Klim[i].z,Klim[i].half,Klim[i].high);
    std::printf("]}\n");
}
