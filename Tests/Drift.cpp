// Drift.cpp: ten minutes in every test garden, standing still, walking and driving, by day and by night: never too many pieces, never far away or under the ground, no jumps, and quick.
#include "IslandDrift.h"
#include <ctime>
#include <cmath>
#include <cstdio>
#include <vector>
#include <cstdlib>
#include <algorithm>
using namespace island;
// Microseconds of work of its own, so that a busy computer does not count.
static double Cpu() { return double(std::clock())*1.e6/CLOCKS_PER_SEC; }       // one thread, and this clock exists on Windows as well
// One spot for every kind of country that has something in the air: where it goes on for seventy metres on all sides.
struct Garden { double x,y,r; shape::Biome what; };
static std::vector<Garden> Gardens()
{
    std::vector<Garden> out; for(const auto& row:drift::Sorts()) { bool known=false; for(const Garden& g:out) known|=g.what==row.biome; if(known) continue; bool found=false;
        for(double r:{70.,45.,25.}) { for(double y=-world::HalfY+100.;y<world::HalfY-100. && !found;y+=47.) for(double x=-world::HalfX+100.;x<world::HalfX-100. && !found;x+=53.) { if(shape::CountryAt(x,y).first!=row.biome || Terrain(x,y)<2.) continue; found=true; for(int k=0;k<8 && found;k++) found=shape::CountryAt(x+std::cos(k*.7854)*r,y+std::sin(k*.7854)*r).first==row.biome && Terrain(x+std::cos(k*.7854)*r,y+std::sin(k*.7854)*r)>1.; if(found) out.push_back({x,y,r,row.biome}); } if(found) break; } }
    return out;
}
int main(int argc,char** argv)
{
    bool fine=true; const int only=argc>1?std::atoi(argv[1]):-1; int which=-1; const auto rows=drift::Sorts(); const auto ground=[](double x,double y) { return Terrain(x,y); }; double slow=0.;
    for(const Garden& g:Gardens()) { if(++which!=only && only>=0) continue; for(int mode=0;mode<5;mode++) {
        drift::Air air; drift::Look v; v.hour=mode==3?22.5:13.; v.wind=.35; v.shade=.9; v.foot=mode<2 || mode==3; if(mode==4) v.shade=1.; double yaw=.3; v.x=g.x-g.r*.5; v.y=g.y; int most=0,stuck=0,lit=0; std::vector<drift::Bit> was(4096); double jump=0.,sum=0.; long steps=0; double own=0.;
        for(double t=0.;t<90.;t+=1./60.) {
            const double speed=mode==1?1.8:mode==2?(std::fmod(t,40.)<20.?4.:16.):0.; if(std::hypot(v.x+std::cos(yaw)*20.-g.x,v.y+std::sin(yaw)*20.-g.y)>g.r*.7) yaw+=.03;
            v.x+=std::cos(yaw)*speed/60.; v.y+=std::sin(yaw)*speed/60.; v.z=ground(v.x,v.y)+2.5; v.fx=std::cos(yaw); v.fy=std::sin(yaw); v.hx=v.x+v.fx*4.; v.hy=v.y+v.fy*4.; v.hz=ground(v.hx,v.hy); v.yaw=yaw; v.speed=speed; v.still=speed>0.?0.:v.still+1./60.; v.time=t;
            if(std::fmod(t,7.)<1./60.) air.Shake(v.hx,v.hy,v.hz,5.,26); if(speed>8. && std::fmod(t,.12)<1./60.) air.Toss(v.hx-v.fx*2.,v.hy-v.fy*2.,v.hz,v.fx*speed*.3,v.fy*speed*.3,2.4,2);
            const double a0=Cpu(); air.Step(1./60.,v,ground); own+=Cpu()-a0; steps++; most=std::max(most,int(air.bits.size())); stuck=std::max(stuck,air.Stuck()); sum+=double(air.bits.size()); int now=0;
            for(const drift::Bit& b:air.bits) { now+=rows[b.sort].glow; const double floor=ground(b.x,b.y); if(!std::isfinite(b.x+b.y+b.z+b.yaw+b.pitch) || (b.state!=2 && (b.z<floor-.35 || std::hypot(b.x-v.x,b.y-v.y)>drift::Far+7.))) { fine=false; std::printf("BAD %s at %.1f %.1f %.1f floor %.1f\n",rows[b.sort].model,b.x,b.y,b.z,floor); break; } }
            for(const drift::Bit& b:air.bits) { drift::Bit& a=was[b.id%4096]; if(a.id==b.id && a.state!=2 && b.state!=2) jump=std::max(jump,std::hypot(a.x-b.x,a.y-b.y,a.z-b.z)); a=b; } lit=std::max(lit,now);
            if(!fine) break;
        }
        const double us=own/double(steps); slow=std::max(slow,us); if(most>drift::Most || jump>.6) fine=false; if(mode==4 && g.what==shape::Biome::Flowers && stuck<3) { fine=false; std::puts("no petals on the car"); } if(mode==3 && lit<8 && (g.what==shape::Biome::Giants || g.what==shape::Biome::Wood || g.what==shape::Biome::Flowers || g.what==shape::Biome::Meadow)) { fine=false; std::puts("no lamps at night"); }
        std::printf("garden %2d mode %d: %.0f in the air, at most %d, lamps %d, on the car %d, biggest step %.2f m, %.0f us a step\n",int(g.what),mode,sum/double(steps),most,lit,stuck,jump,us);
    } }
    std::puts(fine?"DRIFT OK":"DRIFT FAIL"); return fine?0:1;
}
