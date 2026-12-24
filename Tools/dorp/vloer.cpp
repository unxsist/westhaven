// Tools/dorp/vloer.cpp: tmp/vloer.txt (Tools/dorp/grond.py) into Source/Eiland/IslandDorpVloer.inl: per whole metre how many centimetres the top of a paving
// lies above the land that carries him. MEE=tmp/vloer.txt HAAL=tmp/IslandDorpVloer.inl ../beest.sh dorp Tools/dorp/vloer.cpp   (then copy it to Source/Eiland)
#include "IslandSim.h"
#include "IslandShape.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>
#include <string>
#include <vector>
using namespace island;
int main()
{
    struct Punt { int x,y; double z; }; std::map<std::string,std::vector<Punt>> all; char name[32]; Punt q;
    FILE* f=std::fopen("tmp/vloer.txt","r"); if(!f) return 1; while(std::fscanf(f,"%31s %d %d %lf",name,&q.x,&q.y,&q.z)==4) all[name].push_back(q); std::fclose(f);
    f=std::fopen("tmp/IslandDorpVloer.inl","w"); if(!f) return 2; std::fputs("// Made by Tools/dorp/vloer.cpp from Tools/dorp/grond.py: how many centimetres the pavings of the villages lie above the land, per metre. Pairs: a value ('0' and up: 0, 1, 2 ... cm), then how often ('!' and up: 1, 2 ...).\n",f);
    std::string table;
    for(const auto& [n,v]:all) {
        int x0=1<<30,x1=-x0,y0=x0,y1=-x0; for(const Punt& p:v) { x0=std::min(x0,p.x); x1=std::max(x1,p.x); y0=std::min(y0,p.y); y1=std::max(y1,p.y); } const int nx=x1-x0+1,ny=y1-y0+1;
        std::vector<int> r(size_t(nx)*size_t(ny),0); double sum=0.,most=-9.; int low=0,high=0;
        for(const Punt& p:v) { const double land=Terrain(p.x,p.y),top=Surface(p.x,p.y),d=p.z-(top-land<1.?top:land); sum+=d; most=std::max(most,d); low+=d<0.; high+=d>.40; r[size_t((p.y-y0)*nx+p.x-x0)]=std::clamp(int(std::lround(d*100.)),0,40); }
        std::string s; for(size_t i=0;i<r.size();) { size_t k=i; while(k<r.size() && r[k]==r[i] && k-i<58) ++k; const char a=char('0'+r[i]),b=char('!'+int(k-i)-1); for(char c:{a,b}) { if(c=='\\' || c=='"') s+='\\'; s+=c; } i=k; }
        std::fprintf(f,"constexpr const char* V_%s=",n.c_str()); for(size_t i=0;i<s.size();) { size_t k=std::min(s.size(),i+8000); while(k<s.size() && s[k-1]=='\\') ++k; std::fprintf(f,"\n\"%s\"",s.substr(i,k-i).c_str()); i=k; } std::fputs(";\n",f);
        table+="    {\""+n+"\","+std::to_string(x0)+","+std::to_string(y0)+","+std::to_string(nx)+","+std::to_string(ny)+",V_"+n+"},\n";
        std::printf("%-8s %6zu points, %4d x %4d, mean %.3f m, most %.2f; %d below the land, %d more than 40 cm above it; %zu signs\n",n.c_str(),v.size(),nx,ny,sum/double(v.size()),most,low,high,s.size());
    }
    std::fprintf(f,"struct Vloer { const char* naam; int x0,y0,nx,ny; const char* rij; };\nconstexpr Vloer Vloeren[]={\n%s};\n",table.c_str()); std::fclose(f); return 0;
}
