#pragma once
// A baked land (Tools/land: <name>.f32 .biome .zee .flow, 10 m) as the painter would get it from the game: to look at the map before the
// land is in the game. LAND=<path without the ending>.
#include "../../Source/Eiland/IslandChart.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
namespace baked
{
constexpr double Step=10.; constexpr int Nx=1281,Ny=981; inline const double X0=-6400.,Y0=-4900.;
inline std::vector<float> high,flow; inline std::vector<uint8_t> kind,bed;
template<class T> bool Read(std::vector<T>& to,const std::string& file) { to.resize(size_t(Nx)*Ny); FILE* f=std::fopen(file.c_str(),"rb"); if(!f) return false; const bool all=std::fread(to.data(),sizeof(T),to.size(),f)==to.size(); std::fclose(f); return all; }
inline double Soft(const std::vector<float>& of,double x,double y)
{
    const double u=std::clamp((x-X0)/Step,0.,Nx-1.001),v=std::clamp((y-Y0)/Step,0.,Ny-1.001); const int i=int(u),j=int(v); const double a=u-i,b=v-j; const auto c=[](double t,double* k) { const double s=1.-t; k[0]=s*s*s/6.; k[1]=(3.*t*t*t-6.*t*t+4.)/6.; k[2]=(3.*s*s*s-6.*s*s+4.)/6.; k[3]=t*t*t/6.; };
    double p[4],q[4],z=0.; c(a,p); c(b,q); for(int m=0;m<4;m++) for(int n=0;n<4;n++) z+=of[size_t(std::clamp(j+m-1,0,Ny-1))*Nx+std::clamp(i+n-1,0,Nx-1)]*q[m]*p[n];
    return z;
}
inline double Height(double x,double y) { return Soft(high,x,y); }
inline island::chart::Lie Kind(double x,double y)
{
    const double u=std::clamp((x-X0)/Step,0.,Nx-1.001),v=std::clamp((y-Y0)/Step,0.,Ny-1.001); const int i=int(u),j=int(v); const double a=u-i,b=v-j,w[]={(1-a)*(1-b),a*(1-b),(1-a)*b,a*b}; double sum[32]={}; const uint8_t* k=&kind[size_t(j)*Nx+i]; const int at[]={k[0],k[1],k[Nx],k[Nx+1]};
    for(int n=0;n<4;n++) if(at[n]) sum[at[n]&31]+=w[n];
    int one=0,two=0; for(int n=1;n<32;n++) if(sum[n]>sum[one]) { two=one; one=n; } else if(sum[n]>sum[two]) two=n;
    if(sum[one]<=0.) return {}; if(two==0 || sum[two]<=0.) return {one,one,0.}; return {one,two,sum[two]/(sum[one]+sum[two])};
}
inline int Bed(double x,double y) { const int i=std::clamp(int(std::lround((x-X0)/Step)),0,Nx-1),j=std::clamp(int(std::lround((y-Y0)/Step)),0,Ny-1); const int b=bed[size_t(j)*Nx+i]; return b>=16?b:0; }
inline double Snow(double x,double y,double z) { (void)x; const double cold=26.5-22.5*std::pow(std::clamp((4300.-y)/8800.,0.,1.),1.15)-.029*std::max(z,0.); return std::clamp((3.2-cold)/2.4,0.,1.); }
inline double Stream(double x,double y) { return .28/std::max(1e-3,Soft(flow,x,y)); }
inline bool Load(const std::string& name)
{
    if(!Read(high,name+".f32") || !Read(kind,name+".biome") || !Read(bed,name+".zee") || !Read(flow,name+".flow")) { std::printf("no land %s\n",name.c_str()); return false; }
    for(size_t k=0;k<flow.size();k++) if(high[k]<=0.f || kind[k]==4) flow[k]=0.f; else flow[k]=std::min(flow[k],1.2f);
    auto& n=island::chart::nature; n.height=&Height; n.kind=&Kind; n.bed=&Bed; n.snow=&Snow; n.stream=&Stream; return true;
}
}
