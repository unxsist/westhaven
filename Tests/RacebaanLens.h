#pragma once
// What the lens behind a toy car does, by the rules of Tests/Camera.cpp. Angles are the same; lengths and pushes are a fifteenth, as he is.
#include "IslandRacebaan.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>
namespace racetest
{
using namespace island::racebaan;
struct Lensmaat
{
    double tijd=0.,uit=0.,weg=0.,dicht=0.,nu=0.,langst=0.,muur=0.,rand=0.,onder=0.,inmuur[4]{}; std::vector<float> draai,ruk,knik,hef,rol,wijd,midden; double beeld=16./9.;
    double bij[4][6]{};      // where he was out of the picture: by what he did and what road it was
    double lu=0.,lv=0.; Kijker was; double dy=0.,vz=0.; int stappen=0,knip=0; double sinds=0.;
    static double Rond(double a) { return std::remainder(a,6.283185307179586); }
    void Maat(const Kijker& l,const Auto& a,const Racebaan& b,const Kamer& k,double dt,int soort=0)
    {
        constexpr double G=180./3.14159265358979; tijd+=dt; if(a.knip!=knip) { knip=a.knip; stappen=0; sinds=0.; } sinds+=dt; const double y=stappen?Rond(l.yaw-was.yaw)/dt:0.,p=stappen?(l.pitch-was.pitch)/dt:0.,h=stappen?(l.oog.z-was.oog.z)/dt:0.;
        if(stappen>1) { draai.push_back(float(std::abs(y)*G)); ruk.push_back(float(std::abs(y-dy)/dt*G)); knik.push_back(float(std::abs(p)*G)); hef.push_back(float(std::abs(h-vz)/dt)); wijd.push_back(float(std::abs(l.fov-was.fov)/dt)); } rol.push_back(float(std::abs(l.rol)*G)); dy=y; vz=h; was=l; ++stappen;
        // Does he see his car? Its middle has to be inside, and the lens must see at least a bit of its roof or its sides.
        const V3 d=a.at+a.op*.05-l.oog,r=Kruis(l.boven,l.kijk); const double z=Dot(d,l.kijk),tw=std::tan(l.fov*.5/G),th=tw/beeld; const double u=Dot(d,r)/std::max(.01,z)/tw,v=Dot(d,l.boven)/std::max(.01,z)/th; lu=u; lv=v; const bool in=z>.02 && std::abs(u)<1. && std::abs(v)<1.; midden.push_back(float(in?std::max(std::abs(u),std::abs(v)):1.)); rand+=in && (std::abs(u)>.8 || std::abs(v)>.8)?dt:0.;
        bool ziet=false,vrij=false; const V3 zij=Kruis(a.op,a.voor); for(const V3& q:{a.at+a.op*.09,a.at+a.voor*(a.maat.lang*.4)+a.op*.05,a.at-a.voor*(a.maat.lang*.4)+a.op*.05,a.at+zij*(a.maat.breed*.5)+a.op*.05,a.at-zij*(a.maat.breed*.5)+a.op*.05}) { const V3 e=q-l.oog; const double lang=Lang(e); bool open=true; for(double s=.02;s<lang-.03 && open;s+=.03) open=k.Vrij(l.oog+e*(s/lang)); if(open) { vrij=true; if(!b.Dicht(l.oog,q)) { ziet=true; break; } } } onder+=vrij && !ziet?dt:0.;
        // by what he did and what road it was
        if(!in || !ziet) { bij[a.stand][soort&island::racebaan::Rond?1:soort&Draait?2:soort&Vlucht?3:soort&Heft?4:sinds<1.2?5:0]+=dt; }
        if(!in) uit+=dt; else if(!ziet) weg+=dt; if(z<.16) dicht+=dt; if(!k.Vrij(l.oog)) { muur+=dt; inmuur[a.stand]+=dt; } if(in && ziet) nu=0.; else { nu+=dt; langst=std::max(langst,nu); }
    }
    static double At(std::vector<float> v,double deel) { if(v.empty()) return 0.; const size_t i=std::min(v.size()-1,size_t(deel*double(v.size()))); std::nth_element(v.begin(),v.begin()+long(i),v.end()); return v[i]; }
    void Bij(const Lensmaat& o) { tijd+=o.tijd; for(int i=0;i<4;i++) for(int j=0;j<6;j++) bij[i][j]+=o.bij[i][j]; uit+=o.uit; weg+=o.weg; dicht+=o.dicht; muur+=o.muur; onder+=o.onder; for(int i=0;i<4;i++) inmuur[i]+=o.inmuur[i]; rand+=o.rand; langst=std::max(langst,o.langst); const auto plak=[](std::vector<float>& a,const std::vector<float>& b) { a.insert(a.end(),b.begin(),b.end()); }; plak(draai,o.draai); plak(ruk,o.ruk); plak(knik,o.knik); plak(hef,o.hef); plak(rol,o.rol); plak(wijd,o.wijd); plak(midden,o.midden); }
    // How many rules it breaks; and says all of it. wild: 0 on a track that lies ready, 1 with only the gas on whatever a child laid, 2 with a hand that does anything there. Falling off
    // between the legs of a chair the lens has to give way at once now and then: there a jolt is better than a look inside the wood, and the most that it does is written here.
    // On the ready tracks he is never out of sight for longer than Camera.cpp allows (1.2 s); on wild ones the longest of hundreds of hours may be half a second more (in a big loop against a wall), and .8 with a hand that falls off twice under a ceiling.
    int Zeg(const char* wat,bool alles=true,int wild=0) const
    {
        const double pc=100./std::max(1.e-9,tijd),klein=wild && tijd<14400.?2.:1.;      // a few hours of wild tracks: one odd corner weighs twice
        int fout=0; std::string s; char t[96]; const auto hoogstens=[&](const char* naam,double x,double most) { const bool mis=x>most; fout+=mis; std::snprintf(t,sizeof t,"%s %.2f%s ",naam,x,mis?"(!)":""); s+=t; };
        hoogstens("turn",At(draai,1.),131.); hoogstens("99%",At(draai,.99),126.); hoogstens("turnkick",At(ruk,1.),800.); hoogstens("nod",At(knik,1.),90.); hoogstens("99%",At(knik,.99),50.); { double n=0.; for(const float x:hef) n+=x>40.f; hoogstens(wild==2?"heave 99%":wild?"heave 99.5%":"heave 99.9%",At(hef,wild==2?.99:wild?.995:.999),12.3); hoogstens("jolts/hour",n*3600./std::max(1.,tijd),(wild==0?0.:wild==1?150.:300.)*klein); } hoogstens("lean",At(rol,1.),7.1); hoogstens("fov/s",At(wijd,1.),13.1);
        hoogstens("| out%",uit*pc,1.1); hoogstens("hidden%",weg*pc,.9); hoogstens("(by the road%",onder*pc,.8); s.back()=')'; s+=' '; hoogstens("longest",langst,wild==2?2.:wild?1.7:1.2); hoogstens("close%",dicht*pc,.5*klein); hoogstens("in wall%",muur*pc,(wild==2?.12:.05)*klein); hoogstens("near edge%",rand*pc,8.); if(alles || fout) std::printf("  %-26s %5.0f s  %s\n",wat,tijd,s.c_str()); if(fout) { std::printf("    lost (%% of the time):"); static const char* const st[]={"drives","pulls","falls","back"},* const so[]={"plain","loop","screw","air","lift","after a cut"}; for(int i=0;i<4;i++) for(int j=0;j<6;j++) if(bij[i][j]*pc>.02) std::printf(" %s-%s %.2f",st[i],so[j],bij[i][j]*pc); if(muur*pc>.05) std::printf(" | in-wall-drives %.2f in-wall-pulls %.2f in-wall-falls %.2f in-wall-back %.2f",inmuur[0]*pc,inmuur[1]*pc,inmuur[2]*pc,inmuur[3]*pc); std::puts(""); } return fout;
    }
};
}
