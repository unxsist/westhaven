// The beasts in the fields: nobody is ever hit, whatever he drives and however fast, they stay in their meadow, they calm down
// again, and whoever stands still gets a visitor.
#include "Meadows.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <string>

using namespace island;

namespace
{
int failed=0;
constexpr double gullplaces[Gulls::Places][2]={{HomeX+88.,HomeY+20.},{HomeX+118.,HomeY+2.},{QuayEdge+24.,LinerY-60.},{QuayEdge+24.,LinerY+70.},{PierX+74.,150.},{-540.,180.},{1000.,120.},{862.,640.},{HomeX+86.,HomeY-28.}};
void Expect(bool good,const std::string& what) { if(!good) { ++failed; std::printf("FAIL %s\n",what.c_str()); } }
unsigned dice=20261220u;
double Roll(double a,double b) { dice=dice*1664525u+1013904223u; return a+(b-a)*double(dice>>8&0xffffff)/16777216.; }
// How far two bodies are in each other, from above.
double Over(const Pose& p,double hl,double hw,const Herds::Beast& b)
{
    const double bl=Herds::HalfLong(b.kind),bw=Herds::HalfWide(b.kind);
    double least=1.e9;
    for(int k=0;k<4;k++) {
        const double a=(k<2?p.yaw:b.yaw)+(k%2?1.5707963:0.),nx=std::cos(a),ny=std::sin(a);
        const auto reach=[&](double yaw,double l,double w) { return l*std::abs(std::cos(yaw)*nx+std::sin(yaw)*ny)+w*std::abs(-std::sin(yaw)*nx+std::cos(yaw)*ny); };
        least=std::min(least,reach(p.yaw,hl,hw)+reach(b.yaw,bl,bw)-std::abs((b.x-p.x)*nx+(b.y-p.y)*ny));
    }
    return least;
}
bool OnRoadOrWall(const Game& g,const Herds::Beast& b)
{
    for(const Block& w:g.walls) if(w.Touches(b.x,b.y) && w.top>b.z+.3 && w.low<b.z+1.2) return true;
    if(b.kind==Herds::Kind::Duck) return false;
    double away=0.,high=0.;
    double along=0.; int which=0; if(RoadNear(b.x,b.y,4.5,away,high,which,along)) return true;
    for(int r=0;r<2;r++) if(Beside(Drive(r),false,b.x,b.y,3.,away,high)) return true;
    return false;
}
}

int main()
{
    constexpr double dt=1./120.;
    Game world; meadows::Fill(world,Roll);
    std::printf("%d beasts in %d herds\n",int(world.herds.all.size()),int(world.herds.flocks.size()));
    Expect(world.herds.all.size()>70,"the meadows are full");
    for(const auto& b:world.herds.all) Expect(!OnRoadOrWall(world,b),"they stand in the field");

    // ---- Everything he can drive, straight through every herd, at every speed.
    int rides=0,hits=0,strayed=0,aside=0,shoved=0; double deepest=0.,fastest=0.; double usual=0.; long moving=0;
    for(int model=0;model<ModelCount();model++) {
        const Model& type=ModelAt(model);
        if(type.kind!=Kind::Car) continue;
        for(double v:{4.,12.,25.,45.,75.}) for(const meadows::Meadow& m:meadows::All) {
            if(m.kind==Herds::Kind::Duck || (model+int(v)+int(&m-meadows::All.data()))%7) continue;
            Game g=world;
            g.model[Garage]=model; g.active=Garage;
            ++rides;
            const double a=Roll(0.,6.28),off=Roll(-16.,16.),way=150.;
            Pose& p=g.fleet[Garage];
            p.x=m.x-way*std::cos(a)-off*std::sin(a); p.y=m.y-way*std::sin(a)+off*std::cos(a); p.yaw=a; p.speed=v;
            for(double gone=0.;gone<2.*way;gone+=v*dt) {
                p.yaw+=(v<30.?.25:.06)*std::sin(gone*.05+off)*dt;          // he never drives quite straight
                p.x+=v*std::cos(p.yaw)*dt; p.y+=v*std::sin(p.yaw)*dt; p.z=Surface(p.x,p.y);
                g.time+=dt; g.herds.Step(g,dt);
                for(const auto& b:g.herds.all) {
                    if(std::abs(b.x-p.x)>14. || std::abs(b.y-p.y)>14. || std::abs(b.z-p.z)>4.) continue;
                    if(b.speed>.3) { usual+=b.speed; ++moving; fastest=std::max(fastest,b.speed); }
                    const double o=Over(p,type.length*.5,type.width*.5,b);
                    deepest=std::max(deepest,o);
                    if(o>.02) { ++hits; if(hits<6) std::printf("  %s at %.0f m/s in a beast of kind %d, %.2f m (dz %.2f, away %.2f, awake %d, %.1f x %.1f)\n",type.id,v,int(b.kind),o,b.z-p.z,std::hypot(b.x-p.x,b.y-p.y),int(g.herds.flocks[size_t(b.flock)].awake),type.length,type.width); }
                }
            }
            for(const auto& b:g.herds.all) if(OnRoadOrWall(g,b)) ++strayed;
            shoved+=g.herds.pushed; aside+=g.herds.dodged;
        }
    }
    std::printf("%d rides through a herd: %d times something in something (deepest %.2f m), %d stepped aside, %d pushed, usually %.1f m/s and at most %.1f, strayed %d\n",rides,hits,deepest,aside,shoved,usual/std::max(1L,moving),fastest,strayed);
    Expect(hits==0,"nobody is ever hit"); Expect(strayed==0,"nobody on a road or in a wall");

    // ---- On foot: the sheep run away together and come back; standing still brings a visitor.
    for(const meadows::Meadow& m:meadows::All) {
        if(m.kind==Herds::Kind::Duck) continue;
        Game g=world; g.active=Foot;
        Pose& p=g.fleet[Foot];
        double closest=1.e9; const double a=Roll(0.,6.28);
        for(double t=0.;t<60.;t+=dt) {
            // A child that runs after them.
            const int near=g.herds.Close(p.x,p.y,90.,31u);
            if(t<.5 || near<0) { p.x=m.x-20.*std::cos(a); p.y=m.y-20.*std::sin(a); p.speed=0.; }
            else { const auto& b=g.herds.all[size_t(near)]; const double to=std::atan2(b.y-p.y,b.x-p.x); p.yaw=to; p.speed=t<30.?4.2:1.4; p.x+=p.speed*std::cos(to)*dt; p.y+=p.speed*std::sin(to)*dt; }
            p.z=Surface(p.x,p.y); g.time+=dt; g.herds.Step(g,dt);
            for(const auto& b:g.herds.all) { if(t>2.) closest=std::min(closest,std::hypot(b.x-p.x,b.y-p.y)); if(OnRoadOrWall(g,b)) ++strayed; }
        }
        // And then he stands still.
        p.speed=0.; double visit=-1.,far=0.; int frightened=0;
        for(double t=0.;t<60.;t+=dt) {
            g.time+=dt; g.herds.Step(g,dt);
            const int near=g.herds.Close(p.x,p.y,2.3,31u);
            if(visit<0. && near>=0 && g.herds.all[size_t(near)].clip==Herds::Clip::Graze && g.herds.all[size_t(near)].speed<.1) visit=t;
        }
        for(const auto& b:g.herds.all) { frightened+=b.fright>0.; if(std::abs(b.homeX-m.x)<60. && std::abs(b.homeY-m.y)<60.) far=std::max(far,std::hypot(b.x-b.homeX,b.y-b.homeY)); }
        if(visit<0.) { const int n=g.herds.Close(p.x,p.y,900.,31u); const auto& b=g.herds.all[size_t(n)]; std::printf("  nobody: nearest %.1f m, clip %d speed %.2f guest %d lies %d\n",std::hypot(b.x-p.x,b.y-p.y),int(b.clip),b.speed,int(b.guest),int(b.lies)); }
        std::printf("herd %d: he comes within %.1f m, a visitor after %.0f s, frightened a minute later %d, farthest from home %.0f m\n",int(m.kind),closest,visit,frightened,far);
        Expect(frightened==0,"they calm down again");
        if(m.kind!=Herds::Kind::Hen) Expect(visit>=0. && visit<45.,"somebody comes to sniff");
    }
    Expect(strayed==0,"nobody on a road or in a wall, on foot");

    // ---- The gulls: at every place that has any, everything he can drive or fly goes straight through them.
    {
        Game g=world; g.active=Foot; g.gulls.Settle(g);
        int places=0,passes=0,touched=0,under=0,walls=0,away=0; double nearest=1.e9,longest=0.;
        for(int spot=0;spot<Gulls::Places;spot++) {
            std::printf("place %d: %d spots\n",spot,g.gulls.Spots(spot));
            if(g.gulls.Spots(spot)<8) continue;
            ++places;
            const double mx=gullplaces[spot][0],my=gullplaces[spot][1];
            for(int model=0;model<ModelCount();model++) for(double v:{3.,14.,40.,75.}) {
                const Model& type=ModelAt(model);
                if((model+int(v))%4 || type.kind==Kind::Walk || type.length>20.) continue;
                const double tall=type.width>2.3?3.4:1.9;
                const bool flies=type.kind==Kind::Plane || type.kind==Kind::Heli;
                Game h=g; h.model[Garage]=model; h.active=Garage; h.gulls.place=-1;
                Pose& p=h.fleet[Garage]; const double a=Roll(0.,6.28);
                p.x=mx-110.*std::cos(a); p.y=my-110.*std::sin(a); p.yaw=a; p.speed=v; const double vx=v*std::cos(a),vy=v*std::sin(a);
                ++passes; int rose=0; double sit=0.; bool met=false;
                for(double t=0.;t<220./v+45.;t+=dt) {
                    if(t<220./v) { p.x+=vx*dt; p.y+=vy*dt; } else p.speed=0.;
                    p.z=std::max(0.,Surface(p.x,p.y))+(flies?9.:0.);
                    h.time+=dt; h.gulls.Step(h,dt); rose=h.gulls.rose;
                    if(t<dt*.5) { met=h.gulls.place==spot; p.x=h.gulls.middleX-110.*std::cos(a); p.y=h.gulls.middleY-110.*std::sin(a); continue; }             // two beaches lie close together: the nearest one has the gulls
                    if(t<.1) continue;
                    int standing=0;
                    for(const auto& b:h.gulls.all) {
                        if(b.spot<0 && b.mode==Gulls::Mode::Stand) { ++standing; continue; }
                        standing+=b.mode==Gulls::Mode::Stand;
                        const double dx=b.x-p.x,dy=b.y-p.y,along=dx*std::cos(a)+dy*std::sin(a),side=-dx*std::sin(a)+dy*std::cos(a);
                        const double out=std::max({std::abs(along)-type.length*.5,std::abs(side)-type.width*.5,b.z-p.z-tall,p.z-b.z-.4});
                        nearest=std::min(nearest,out); if(out<0.) { ++touched; if(touched<5) std::printf("  %s at %.0f m/s touches one in mode %d at %.1f %.1f %.1f\n",type.id,v,int(b.mode),along,side,b.z-p.z); }
                        if(b.z<h.Stand(b.x,b.y,b.z+.5)-.02) ++under;
                        for(const Block& w:h.walls) if(w.Touches(b.x,b.y) && w.top>b.z+.1 && w.low<b.z) { ++walls; break; }
                    }
                    if(standing==Gulls::Count) sit=0.; else sit+=dt;
                }
                longest=std::max(longest,sit); away+=sit>0.; Expect(rose>0 || !met,"they go up for "+std::string(type.id));
            }
        }
        std::printf("gulls: %d places, %d passes, %d touched (nearest %.2f m), under the ground %d, in a wall %d steps, not down again %d\n",places,passes,touched,nearest,under,walls,away);
        Expect(places>=2,"gulls by the sea"); Expect(touched==0,"no gull is ever touched"); Expect(under==0,"no gull under the ground"); Expect(away<=passes/8,"they come down again");
        // On foot: standing still they stay; running they go.
        Game h=g; Pose& p=h.fleet[Foot]; p.x=gullplaces[0][0]-40.; p.y=gullplaces[0][1]; p.z=Surface(p.x,p.y); p.speed=0.;
        for(double t=0.;t<60.;t+=dt) { h.gulls.Step(h,dt); }
        Expect(h.gulls.rose==0,"they stay when he is quiet");
        p.speed=4.2; for(double t=0.;t<12.;t+=dt) { p.x+=4.2*dt; p.z=Surface(p.x,p.y); h.gulls.Step(h,dt); }
        Expect(h.gulls.rose>0,"they go up when he runs at them");
        const auto since=std::chrono::steady_clock::now(); for(int i=0;i<12000;i++) h.gulls.Step(h,dt);
        std::printf("one step with the gulls: %.2f microseconds\n",std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-since).count()/12000.);
        float sheet[12*Gulls::Bones]; double widest=0.; for(int i=0;i<Gulls::Count;i++) { h.gulls.Bend(i,sheet); for(float f:sheet) { Expect(std::isfinite(f),"numbers"); widest=std::max(widest,double(std::abs(f))); } }
        Expect(widest<90.,"the wings stay on");
    }

    // ---- What it costs with a whole farm round him.
    Game g=world; g.active=Foot; Pose& p=g.fleet[Foot]; p.x=-560.; p.y=-560.; p.z=Surface(p.x,p.y);
    const auto from=std::chrono::steady_clock::now();
    for(int i=0;i<12000;i++) { p.x+=.02; g.time+=dt; g.herds.Step(g,dt); }
    const double each=std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-from).count()/12000.;
    std::printf("one step with the herd awake: %.2f microseconds\n",each);
    Expect(each<120.,"cheap enough");
    std::printf(failed?"HERD FAILED\n":"HERD PASS\n");
    return failed?1:0;
}
