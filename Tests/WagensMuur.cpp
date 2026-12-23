// The small and strange rides against, over and on top of low walls: a sofa that comes down on a garden wall has to get off it by itself.
// Every ride of round six that rolls or slides, walls, benches and posts of 5 heights, 3 thicknesses, dropped on it and driven against it, and then somebody who pushes
// all the buttons for ten seconds. Counts how often the net had to lift it out and how long it could not get a metre further. `WagensMuur Bank` one.
#include "Measure.h"
#include <array>
#include <atomic>
#include <mutex>
#include <thread>
using namespace island;
using namespace measure;
int main(int argc,char** argv)
{
    int bad=0,runs=0,all=0; const bool trace=std::getenv("MUUR_TRACE")!=nullptr;      // MUUR_TRACE=1: how it came to that
    const char* other=std::getenv("MUUR_VAR"); const double shift=other?std::atof(other):0.;        // MUUR_VAR=3: the same all over again from slightly other spots, to find the one in ten thousand
    std::mutex one; std::atomic<int> next{0}; std::vector<std::thread> crew;      // two side by side: a minute instead of five
    const auto Rides=[&] { for(int k=next++;k<wagen::Count();k=next++) {
        const wagen::Row& w=wagen::At(k); const int model=FindModel(w.id); const Model& m=ModelAt(model);
        if(m.kind!=Kind::Car || (argc>1 && std::strcmp(argv[1],w.id))) continue;
        Game empty; empty.present.fill(false); empty.model[Garage]=model; empty.present[Garage]=true;
        int nets=0,stuck=0,mine=0,ran=0; double worst=0.; char where[120]="";
        for(double wide:{9.,.9,.3}) for(double high:{.35,.7,1.1,1.4,1.7}) for(double thick:{.3,.6,1.2}) for(int how=0;how<8;how++) {
            Game g=empty;
            g.walls.push_back({0.,0.,thick*.5,wide,Ground+high});
            Pose& p=g.fleet[Garage]; p={}; const bool drop=how<5; const double yaw=(how%5)*.39;
            p.yaw=yaw; p.x=drop?.12*(how-2):-14.*std::cos(yaw); p.y=drop?0.:-14.*std::sin(yaw); p.z=Ground+(drop?high+1.2:0.); p.x+=.013*shift; p.y+=.007*shift; p.yaw+=.011*shift;
            g.SetActiveForTest(Garage); if(drop) g.airborne=true;
            const int was=g.nets; double still=0.,far=0.; Pose from=g.Player(); std::array<Pose,720> trail; ran++; mine++;
            for(int i=0;i<60*12;i++) {
                Control c; const int phase=(i/75)%4;                       // forward, back, to the left, to the right: as a child does
                if(!drop && i<150) c.go=1.; else { c.go=phase!=1; c.brake=phase==1; c.steer=phase==2?-1.:phase==3?1.:0.; }
                const Pose before=g.Player(); const int nets0=g.nets;
                g.Step(c,1./60.); trail[size_t(i)]=before;
                if(trace && g.nets>nets0) { const std::lock_guard<std::mutex> lock(one);
                    std::printf("  net %s: wall %.1f long %.2f high %.1f thick, %s yaw %.2f, t %.2f\n",w.id,2.*wide,high,thick,drop?"dropped":"driven",yaw,i/60.);
                    for(int b=std::max(0,i-230);b<=i;b+=23) { const Pose& t=trail[size_t(b)]; std::printf("    %.2f s phase %d  x %.2f y %.2f z %.2f yaw %.2f pitch %.2f bank %.2f speed %.2f\n",b/60.,!drop && b<150?0:(b/75)%4,t.x,t.y,t.z-Ground,t.yaw,t.pitch,t.bank,t.speed); } }
                if(Distance(from,g.Player())>1.) { from=g.Player(); still=0.; } else still+=1./60.;
                far=std::max(far,still);
                const Pose& q=g.Player(); if(i>240 && !g.airborne && std::hypot(std::max(0.,std::abs(q.x)-thick*.5),std::max(0.,std::abs(q.y)-wide))>9.) break;      // it is off and away: there is nothing here any more to get stuck on
            }
            nets+=g.nets-was; stuck+=far>4.;
            if(far>worst) { worst=far; std::snprintf(where,sizeof where,"%.1f long %.2f high %.1f thick, %s, yaw %.2f",2.*wide,high,thick,drop?"dropped on it":"driven against it",yaw); }
        }
        const std::lock_guard<std::mutex> lock(one); runs+=ran; all+=nets; const bool wrong=nets>0;
        if(wrong) bad++;
        std::printf("%s  %-14s net %3d of %d, stuck for 4 s %3d, longest %.1f s: %s\n",wrong?"FAIL":"ok  ",w.id,nets,mine,stuck,worst,where);
    } };
    for(int j=0;j<2;j++) crew.emplace_back(Rides);
    for(std::thread& t:crew) t.join();
    std::printf("%s  %d runs, the net %d times\n",bad?"FAIL":"PASS",runs,all);
    return bad?1:0;
}
