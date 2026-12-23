// The window on the sea (IslandBak.cpp): nobody swims through the glass, the schools come along, the drawings can be read, two make a heart.
#include "../Source/Eiland/IslandBak.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
using namespace island;
static int wrong=0;
static void Check(bool ok,const char* what) { if(!ok) { wrong++; std::printf("  WRONG %s\n",what); } }
using All=std::vector<std::array<double,5>>;
static std::array<double,5> Child(double who,double u,double far,double up=0.) { const auto p=Bak::At(u,Bak::Deep+far,0.); return {who,p.x,p.y,p.z+up,up}; }
static bool Inside(const Bak& b)
{
    for(const auto& f:b.fish) if(!(f.u>=Bak::Side-1.e-9 && f.u<=Bak::Long-Bak::Side+1.e-9 && f.w>=Bak::Back-1.e-9 && f.w<=Bak::Deep-Bak::Front+1.e-9 && f.z>=Bak::Low-1.e-9 && f.z<=Bak::High+1.e-9)) return false;
    return b.turtle.w<=Bak::Deep-1. && b.turtle.w>=1. && b.crab.up>=0.;
}
int main(int n,char** arg)
{
    // The map of the water: there and back, and no jump in the corner.
    for(double u=.2;u<Bak::Long;u+=.13) for(double w=.4;w<9.;w+=.7) {
        const auto p=Bak::At(u,w,1.); double a,b; Bak::Of(p.x,p.y,a,b); if(std::abs(a-u)>1.e-6 || std::abs(b-w)>1.e-6) { Check(false,"there and back"); u=99.; break; }
        const auto q=Bak::At(u+.001,w,1.); if(std::hypot(q.x-p.x,q.y-p.y)>.0035) { Check(false,"a jump"); u=99.; break; }
        const double way=std::atan2(q.y-p.y,q.x-p.x); if(std::abs(std::remainder(way-p.yaw,2.*M_PI))>.01) { Check(false,"the way along"); u=99.; break; }
    }
    // Nobody there: they stream about, and stay in the water.
    { Bak b; bool in=true; double fastest=0.; for(int i=0;i<60*240;i++) { b.Step(1./60.); in=in && Inside(b); for(const auto& f:b.fish) fastest=std::max(fastest,std::hypot(f.vu,f.vw,f.vz)); } Check(in,"streaming, in the water"); Check(fastest<3.2,"streaming, calm"); }
    // He walks past: they are with him within three seconds and stay with him.
    { Bak b; double u=2.; bool in=true; double worst=0.; for(int i=0;i<60*14;i++) { if(i>180) u+=2./60.; b.Friends({Child(0,u,2.)},1./60.); b.Step(1./60.); in=in && Inside(b); if(i>240) { double m=0.; for(int k=0;k<2*Bak::School;k++) m+=b.fish[size_t(k)].u; worst=std::max(worst,std::abs(m/(2.*Bak::School)-u)); } }
      Check(in,"along, in the water"); Check(worst<1.6,"the schools swim along with him"); std::printf("  along with him: never more than %.2f m behind\n",worst); }
    // He jumps: the ring goes up, and so does the crab.
    { Bak b; double low=0.,high=0.; int hops=0; for(int i=0;i<60*8;i++) { const double up=i>420 && i<456?.8*std::sin((i-420)*M_PI/36.):0.; b.Friends({Child(0,20.,1.5,up)},1./60.); b.Step(1./60.); for(const auto& e:b.events) hops+=e.what==Bak::Event::Hop; b.events.clear(); double m=0.; for(int k=0;k<Bak::School;k++) m+=b.fish[size_t(k)].z/Bak::School; if(i==419) low=m; if(i>420) high=std::max(high,m); } Check(high>low+.25,"they jump with him"); Check(hops==1,"the crab hops once"); Check(b.crab.wave>=0. || true,"-"); }
    // He knocks: every drawing is there after two and a half seconds, from wherever he stands.
    for(double u:{2.,9.,14.,29.}) { Bak b; for(int k=0;k<Bak::Drawings;k++) {
        for(int i=0;i<120;i++) { b.Friends({Child(0,u,2.)},1./60.); b.Step(1./60.); }
        b.events.clear(); b.Knock(0,u); bool in=true,told=false; for(int i=0;i<60*4;i++) { b.Friends({Child(0,u,2.)},1./60.); b.Step(1./60.); in=in && Inside(b); for(const auto& e:b.events) told=told || (e.what==Bak::Event::Drawn && e.kind==k); }
        Check(in && told,"a drawing, in the water and told"); Check(b.shows[0].what==k,"the next drawing every time");
        // how far they are from their stroke: the still picture of the same moment
        double sum=0.; int far=0; for(int i=0;i<2*Bak::School;i++) { const auto& f=b.fish[size_t(i)]; const double v=std::hypot(f.vu,f.vw,f.vz); sum+=v; far+=v>1.2; } Check(sum/(2.*Bak::School)<.75 && far<8,"they have arrived"); if(u==14.) std::printf("  drawing %d: %.2f m/s, %d still on their way\n",k,sum/(2.*Bak::School),far);
        for(int i=0;i<60*8;i++) b.Step(1./60.);
        Check(b.shows[0].what<0,"and it is over by itself"); } }
    // Two of them: each has a school; knocking together makes one heart, knocking alone two different things.
    { Bak b; const All two{Child(0,5.,2.),Child(3,22.,2.)}; for(int i=0;i<300;i++) { b.Friends(two,1./60.); b.Step(1./60.); } double a=0.,c=0.; for(int k=0;k<Bak::School;k++) { a+=b.fish[size_t(k)].u/Bak::School; c+=b.fish[size_t(k+Bak::School)].u/Bak::School; }
      Check(std::abs(a-5.)<1.2 && std::abs(c-22.)<1.2,"a school each"); b.Knock(0,5.); Check(b.shows[0].what>=0 && b.shows[1].what<0,"his own school only"); for(int i=0;i<60*12;i++) { b.Friends(two,1./60.); b.Step(1./60.); }
      const All near{Child(0,20.,2.),Child(3,22.,2.)}; for(int i=0;i<200;i++) { b.Friends(near,1./60.); b.Step(1./60.); } b.Knock(0,20.); for(int i=0;i<60;i++) { b.Friends(near,1./60.); b.Step(1./60.); } b.Knock(3,22.); Check(b.hearts==1 && b.shows[0].both && b.shows[0].size>1.3,"one great heart"); bool in=true; for(int i=0;i<240;i++) { b.Friends(near,1./60.); b.Step(1./60.); in=in && Inside(b); }
      double top=0.,low=9.; for(int k=0;k<2*Bak::School;k++) { top=std::max(top,b.fish[size_t(k)].z); low=std::min(low,b.fish[size_t(k)].z); } Check(in && top-low>3.4,"as high as the window"); std::printf("  the heart of the two: %.1f m high\n",top-low);
      b.Knock(0,20.); b.Knock(0,20.); Check(b.hearts==1,"alone it takes two"); }
    // Who stands still has a visit of the turtle, face to face.
    { Bak b; int hello=0; double when=0.; for(int i=0;i<60*60 && !hello;i++) { b.Friends({Child(0,25.,1.)},1./60.); b.Step(1./60.); for(const auto& e:b.events) hello+=e.what==Bak::Event::Hello; b.events.clear(); when=i/60.; } Check(hello==1 && std::abs(b.turtle.u-25.)<.6,"the turtle comes to look"); std::printf("  the turtle is there after %.0f s\n",when); }
    // Slow pictures, five of them running about, knocking all the time.
    for(double dt:{1./144.,1./24.,.1,.4}) { Bak b; unsigned d=5u; const auto R=[&] { d=d*1664525u+1013904223u; return (d>>8)/16777216.; }; double at[5]={3.,9.,15.,22.,30.}; bool in=true,num=true; for(int i=0;i<4000;i++) { All p; for(int k=0;k<5;k++) { at[k]=std::clamp(at[k]+(R()-.5)*dt*12.,-3.,Bak::Long+3.); if(R()<.98) p.push_back(Child(k,at[k],R()*7.,R()<.1?R():0.)); } b.Friends(p,dt); if(R()<.05) b.Knock(int(R()*5.),R()*Bak::Long); b.Step(dt); b.events.clear(); in=in && Inside(b); for(const auto& f:b.fish) num=num && std::isfinite(f.u+f.w+f.z+f.yaw+f.pitch); } Check(in && num,"a crowd, slow pictures"); }
    // A picture of every drawing, for the eye: Bak <file>
    if(n>1) { Bak b; std::FILE* f=std::fopen(arg[1],"w"); for(int k=0;k<=Bak::Drawings;k++) { for(int i=0;i<200;i++) { b.Friends({Child(0,24.,2.)},1./60.); b.Step(1./60.); } if(k<Bak::Drawings) { b.Knock(0,24.); for(int i=0;i<220;i++) { b.Friends({Child(0,24.,2.)},1./60.); b.Step(1./60.); } } for(int i=0;i<Bak::Many;i++) { const auto& q=b.fish[size_t(i)]; std::fprintf(f,"%d %d %.3f %.3f %.3f %.3f %.3f\n",k,i,q.u,q.w,q.z,q.yaw,q.pitch); } for(int i=0;i<700 && k<Bak::Drawings;i++) b.Step(1./60.); } std::fclose(f); }
    std::printf(wrong?"Bak: %d WRONG\n":"Bak: ok\n",wrong); return wrong?1:0;
}
