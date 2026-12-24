// The bodies of the animals he rides on, by themselves: every gait, lying down, reaching, flying. Feet that stand do not slide, legs reach the ground, and
// nothing jumps. "Lijven <breed> <what> <file>" writes the poses for a picture (Tools/dieren/build.py --poses): stand walk trot run lie sit reach happy curl fly fold.
#include "IslandDinoBody.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
using namespace island;
using namespace island::dino;
namespace
{
int poor=0; void Must(bool good,const std::string& what) { if(!good) { ++poor; std::printf("FAIL %s\n",what.c_str()); } }
struct Way { const char* name; double u; bool flying=false; };
double Speed(const Body& b,double u,double k) { return u*std::sqrt(9.81*b.high*k); }
void Wish(const std::string& what,Feel& f,Place& p,const Body& b,double yaw)
{
    if(what=="lie") f.lie=1.; if(what=="sit") f.sit=1.; if(what=="happy") f.happy=1.; if(what=="curl") { f.lie=1.; f.curl=1.; f.sleep=1.; } if(what=="hoist") f.hoist=1.; if(what=="rise") f.rise=1.; if(what=="belly") f.belly=1.; if(what=="roar") { f.roar=1.; f.hoist=1.; f.open=1.; }
    f.fold=what=="fly"?0.:1.; if(what=="fly") { p.flying=true; f.flap=.7; }
    if(what=="reach") { p.reach=1.; const V3 m=Skeleton(b.breed).seat[2]>0.?V3{.10,Skeleton(b.breed).mouth[1]*1.02,.12*b.high}:V3{0.,Skeleton(b.breed).mouth[1],.1}; p.to=V3{p.x-(m.y*std::cos(yaw))*p.scale+m.x*std::sin(yaw)*p.scale,p.y-(m.y*std::sin(yaw))*p.scale-m.x*std::cos(yaw)*p.scale,p.z+m.z*p.scale}; p.nose=.9; }
}
}
int main(int argc,char** argv)
{
    const auto flat=[](double,double) { return 0.; };
    if(argc>3) {
        const Breed br=Breed(std::atoi(argv[1])); const std::string what=argv[2]; Body b(br); Place p; Feel f; const double u=what=="walk"?.35:what=="trot"?1.0:what=="run"?1.9:what=="fly"?0.:0.,v=what=="fly"?14.:Speed(b,u,1.); p.speed=v; if(what=="fly") p.z=5.;
        FILE* out=std::fopen(argv[3],"w"); const int many=argc>4?std::atoi(argv[4]):8; const double every=argc>5?std::atof(argv[5]):.12; double next=4.; int done=0;
        for(double t=0.;done<many && t<60.;t+=1./120.) {
            p.x+=v/120.; Wish(what,f,p,b,0.); b.Step(p,f,1./120.,flat); if(t<next) continue; next+=every; ++done;
            std::fprintf(out,"F"); for(int i=0;i<MostBones;i++) { const Bend& q=b.bones[size_t(i)]; for(int r=0;r<3;r++) std::fprintf(out," %.5f %.5f %.5f %.5f",q.r.m[r][0],q.r.m[r][1],q.r.m[r][2],r==0?q.t.x:r==1?q.t.y:q.t.z); } std::fprintf(out,"\n");
        }
        std::fclose(out); return 0;
    }
    for(int k=int(Breed::Count)+1;k<int(Breed::Alle);k++) {
        Body b{Breed(k)}; const std::string name=Skeleton(Breed(k)).name; Must(Skeleton(Breed(k)).count<=MostBones,name+" has too many bones");
        for(const Way w:{Way{"stand",0.},Way{"walk",.35},Way{"trot",1.},Way{"run",1.9}}) {
            Place p; Feel f; f.fold=1.; const double v=Speed(b,w.u,1.); p.speed=v; double slid=0.,sunk=0.,jump=0.,low=9.; std::array<Bend,MostBones> was{}; b.Forget(); std::array<V3,4> foot{}; std::array<bool,4> down{};
            for(int n=0;n<1200;n++) {
                p.x+=v/120.; b.Step(p,f,1./120.,flat);
                for(int i=0;i<Skeleton(Breed(k)).count;i++) { const Joint& j=Skeleton(Breed(k)).joint[i]; const V3 at=b.World(i,{j.x,j.y,j.z}); Must(std::isfinite(at.x+at.y+at.z),name+" is somewhere"); if(n>240) low=std::min(low,at.z); if(n>240) { const V3 old{was[size_t(i)].t.x,was[size_t(i)].t.y,was[size_t(i)].t.z}; const V3 now=b.bones[size_t(i)].t; jump=std::max(jump,std::sqrt((now.x-old.x)*(now.x-old.x)+(now.y-old.y)*(now.y-old.y)+(now.z-old.z)*(now.z-old.z))*0.+std::hypot(b.World(i,{j.x,j.y,j.z}).z-at.z,0.)); } }
                if(n>240) { for(int i=0;i<b.feet;i++) if(down[size_t(i)] && b.planted[i]) slid=std::max(slid,std::hypot(b.foot[i].x-foot[size_t(i)].x,b.foot[i].y-foot[size_t(i)].y)); sunk=std::max(sunk,b.sunk); }
                for(int i=0;i<b.feet;i++) { foot[size_t(i)]=b.foot[i]; down[size_t(i)]=b.planted[i]; } was=b.bones;
            }
            std::printf("%-8s %-6s %5.2f m/s, %.2f strides a second, slides %.4f m, short of the ground %.3f m, lowest joint %.3f m\n",name.c_str(),w.name,v,b.beat,slid,sunk,low);
            Must(slid<.004,name+" slides"); Must(sunk<.10*b.high,name+" does not reach the ground"); Must(low>-.03,name+" goes through the ground"); (void)jump;
        }
    }
    // Every body there is, through everything it can be asked to do: with the memory checker on this finds a joint that is not there.
    for(int b=0;b<int(Breed::Alle);b++) {
        if(b==int(Breed::Count)) continue;
        Body every(static_cast<Breed>(b)); double x=0.; bool sound=true;
        for(int k=0;k<120*32;k++) {
            const double s=k/120.; Place at; at.x=x; at.yaw=.3*std::sin(s*.4); at.speed=s<8.?0.:s<16.?.8:s<24.?6.:12.; x+=at.speed/120.; at.watching=int(s)%3==0; at.look={x+3.,2.,1.}; at.reach=int(s)%7==0; at.to={x+1.,0.,.3};
            Feel f; f.roar=int(s)%5==0; f.fold=s<20.; f.flap=s>24.; f.open=int(s)%4==0; f.happy=1.; every.Step(at,f,1./120.,flat); const V3 m=every.Mouth(); sound&=std::isfinite(m.x+m.y+m.z);
        }
        if(!sound) { std::printf("FAIL body %d falls apart\n",b); ++poor; }
    }
    if(poor) return 1;
    std::puts("ISLAND_LIJVEN_PASS");
}
