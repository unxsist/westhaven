// Every ride that stands parked somewhere can be driven away: he gets in and does what a child does. Straight on at full gas; and if that does not
// get him fifteen metres away, backwards, and with the wheel over to both sides. One of them has to work, for every ride in the world, also between the
// walls that follow from the drawn world (IslandSolid).   Vertrek [id]   V=1 also tells who has no straight way ahead.   CHILD_WORLD=plan
#define main ChildMain
#include "Child.cpp"
#undef main
#include <atomic>
#include <mutex>
int main(int argc,char** argv)
{
    const auto world=Build(); const bool loud=std::getenv("V")!=nullptr;
    std::mutex one; std::atomic<int> next{Garage}; std::vector<std::thread> crew;
    int all=0,bad=0,slow=0;
    for(int j=0;j<2;j++) crew.emplace_back([&] { for(int v;(v=next++)<VehicleCount;) {
        if(!world->present[size_t(v)] || (argc>1 && std::strcmp(argv[1],world->Ride(Vehicle(v)).id))) continue;
        const Model& m=world->Ride(Vehicle(v)); const Pose at=world->fleet[size_t(v)];
        const bool rises=m.kind!=Kind::Car && m.kind!=Kind::Boat && m.kind!=Kind::Plane;
        double best=0.,ahead=0.; int how=-1;
        for(int way=0;way<6 && best<15.;way++) {
            auto g=std::make_unique<Game>(*world); g->SetActiveForTest(Vehicle(v)); double far=0.;
            for(int i=0;i<60*10 && far<15.;i++) {
                Control c; const bool back=way==1 || (way>=4 && i<150);
                (back?c.brake:c.go)=1.; c.steer=way==2 || (way==4)==(i>=150 && way>=4)?-1.:way==0 || way==1?0.:1.; if(way<2) c.steer=0.;
                if(rises) c.up=1.;
                g->Step(c,1./60.); if(g->active!=Vehicle(v)) break;
                const Pose& p=g->Player(); far=std::max(far,std::sqrt((p.x-at.x)*(p.x-at.x)+(p.y-at.y)*(p.y-at.y)+(p.z-at.z)*(p.z-at.z)));
            }
            if(way==0) ahead=far;
            if(far>best) { best=far; how=way; }
        }
        const std::lock_guard<std::mutex> lock(one); all++;
        if(best<15.) { bad++; std::printf("  NOT AWAY %s at %.1f %.1f %.1f yaw %.2f: %.1f m at most (way %d)\n",m.id,at.x,at.y,at.z,at.yaw,best,how); }
        else if(argc>1) std::printf("  %s at %.1f %.1f %.1f yaw %.2f: straight on %.1f m, best %.1f m (way %d)\n",m.id,at.x,at.y,at.z,at.yaw,ahead,best,how);
        else if(ahead<6.) { slow++; if(loud) std::printf("  not straight on: %s at %.1f %.1f %.1f yaw %.2f: %.1f m, but %.0f m with way %d\n",m.id,at.x,at.y,at.z,at.yaw,ahead,best,how); }
    } });
    for(auto& c:crew) c.join();
    std::printf("%d parked rides: %d cannot be driven away, %d not straight on\n%s\n",all,bad,slow,bad?"VERTREK WRONG":"VERTREK PASS");
    return bad!=0;
}
