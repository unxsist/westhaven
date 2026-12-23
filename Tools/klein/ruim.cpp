// How far a car can go to either side of the middle of the course before its side is in something: writes IslandKleinRuim.inl. Bake it again when the house (bake.py) or the course (baan.py) has changed:
//   HAAL="uit/IslandKleinRuim.inl" ../beest.sh klein Tools/klein/ruim.cpp && mv uit/IslandKleinRuim.inl Source/Eiland/
#include "IslandSim.h"
#include "IslandKleinIn.h"
#include <cstdio>
#include <vector>
#include <cmath>
#include <algorithm>
using namespace island; using namespace island::klein;
int main()
{
    const Baan1& b=Huisbaan(); const int n=int(b.Long()/b.stap+.5); std::vector<double> raw[2]; std::printf("%d points of %.6f m\n",n,b.stap);
    for(int k=0;k<2;k++) for(int i=0;i<n;i++) {
        const Baanpunt q=b.On(i*b.stap); const double z=k?1.:-1.,most=q.half; double w=0.;
        const auto vrij=[&](double at) { for(double ds:{-.12,-.06,0.,.06,.12}) { const Baanpunt p=b.On(i*b.stap+ds); const P3 r{p.up.y*p.ahead.z-p.up.z*p.ahead.y,p.up.z*p.ahead.x-p.up.x*p.ahead.z,p.up.x*p.ahead.y-p.up.y*p.ahead.x}; for(double h:{.025,.055,.085}) { const double e=z*(at+.068); if(!Lucht(p.at.x+r.x*e+p.up.x*h,p.at.y+r.y*e+p.up.y*h,p.at.z+r.z*e+p.up.z*h)) return false; } } return true; };
        if(q.soort&(Lus|Sprong)) { raw[k].push_back(9.); continue; }
        if(!vrij(0.)) { raw[k].push_back(0.); continue; }
        while(w<most+.004 && vrij(w+.004)) w+=.004;
        raw[k].push_back(w>=most?9.:w);
    }
    FILE* f=std::fopen("uit/IslandKleinRuim.inl","wb"); std::fprintf(f,"// Written by Tools/klein/ruim.cpp: how far a car may go to the left and to the right of the middle of the course before its side is in something, in steps of 2 mm (255: as far as the road goes).\nconstexpr uint8_t BaanRuim[2][%d]={\n",n);
    const int reach=int(1.2/b.stap);
    for(int k=0;k<2;k++) { double was=9.; int from=0; std::fprintf(f,"{"); for(int i=0;i<n;i++) { double v=raw[k][size_t(i)]; for(int d=-reach;d<=reach;d++) v=std::min(v,raw[k][size_t(((i+d)%n+n)%n)]+.3*std::abs(d)*b.stap); const int c=v>.5?255:int(v/.002); std::fprintf(f,i+1<n?"%d,":"%d",c); if(i%120==119) std::fprintf(f,"\n");
            const double r=raw[k][size_t(i)]; if(i && (r<8.)!=(was<8.)) { if(was<8.) { double lo=9.; for(int j=from;j<i;j++) lo=std::min(lo,raw[k][size_t(j)]); std::printf("side %d: %.2f to %.2f m, narrowest %.3f (road %.3f, kind %d)\n",k,from*b.stap,i*b.stap,lo,b.On(from*b.stap+.05).half,int(b.On(from*b.stap+.05).soort)); } from=i; } was=r; } std::fprintf(f,k?"}};\n":"},\n"); }
    std::fclose(f); return 0;
}
