// How he goes on his own two feet, played without the engine at sixty pictures a second with the real game underneath: the same
// movements, the same way from one into the other and the same legs as in the game (IslandGang.inl, IslandTred.cpp). Counted in every
// picture, from the bones as they are drawn: how far a foot slides that stands on the ground, how much a bone changes its speed from
// one picture to the next, and how far his soles are above or below the ground.
//   Gang                 the test
//   Gang say             the numbers of every scene
//   Gang film <scene> <file>   the bones of every picture of a scene, for loop/kijk.py
#undef NDEBUG
#include "CoreMinimal.h"
#include "IslandInside.h"
#include "IslandHouse.inl"
#include "IslandCastle.inl"
#include "IslandTred.h"
#include "IslandHero.inl"
#include "IslandPoses.inl"
#include "IslandGang.inl"
#include "IslandFittings.h"
#include "IslandZit.inl"
#include "IslandGrijp.inl"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <map>
#include <string>
#include <vector>

using namespace island;
using namespace alive;

// Unreal's FRotator(Pitch, Yaw, Roll) as a quaternion, in degrees.
static FQuat4f Rotator(double pitch,double yaw,double roll)
{
    const double k=PI/360.,sp=std::sin(pitch*k),cp=std::cos(pitch*k),sy=std::sin(yaw*k),cy=std::cos(yaw*k),sr=std::sin(roll*k),cr=std::cos(roll*k);
    return {float(cr*sp*sy-sr*cp*cy),float(-cr*sp*cy-sr*cp*sy),float(cr*cp*sy-sr*sp*cy),float(cr*cp*cy+sr*sp*sy)};
}
struct Placed {                                       // what FTransform does, as far as Stand asks for it
    FQuat4f turn; double x=0.,y=0.,z=0.;
    FQuat4f GetRotation() const { return turn; }
    struct At { double X,Y,Z; }; At GetLocation() const { return {x,y,z}; }
    FVector3f Rel(const FVector3f& p) const { return turn.RotateVector(p); }
};

#ifdef VOORHEEN
#include "../loop/voorheen.inl"
#endif

struct Key { double at; const char* what; double value; };
struct Scene { const char* name; int place; double x,y,z,yaw; double seconds; std::vector<Key> keys; const char* say; };
static const std::vector<Scene> Scenes={
    {"stil",0,0,0,0,0,11.,{{1.,"go",1},{3.,"go",0}},"off, stop, and then he just stands there"},
    {"vlak",0,0,0,0,0,9.0,{{1.,"go",1},{3.,"go",0},{4.5,"go",1},{4.5,"yaw",1.5708},{6.,"yaw",-1.5708},{7.3,"go",0}},"standing, off, stop, off to the side, right round, stop"},
    {"draf",0,0,0,0,0,8.0,{{.5,"go",1},{1.5,"boost",1},{3.5,"go",0},{4.5,"go",1},{5.5,"boost",0},{6.8,"go",0}},"running, sprinting, stop, sprinting, slower"},
    {"stap",0,0,0,0,0,8.0,{{.5,"go",.35},{3.,"yaw",.9},{4.5,"go",.55},{6.5,"go",0}},"walking (a stick half way), a bend, a trot"},
    {"draai",0,0,0,0,0,7.0,{{.5,"go",.05},{.5,"yaw",1.2},{1.3,"go",0},{2.,"yaw",3.},{2.,"go",.05},{2.8,"go",0},{3.6,"go",1},{3.75,"go",0},{4.6,"go",1},{4.7,"go",0},{5.2,"yaw",1.5},{5.2,"go",1},{5.3,"go",0}},"turning on the spot, and taps on the key"},
    {"slalom",0,0,0,0,0,6.0,{{.2,"go",1},{.8,"yaw",.8},{1.6,"yaw",-.8},{2.4,"yaw",.8},{3.2,"yaw",-.8},{4.,"yaw",0},{5.,"go",0}},"running in bends"},
    {"sprong",0,0,0,0,0,9.0,{{.8,"jump",1},{3.,"go",1},{3.8,"jump",1},{5.8,"boost",1},{6.4,"jump",1},{7.6,"go",0}},"jumping: from standing, running, sprinting"},
    {"trapop",1,0,0,0,0,5.0,{{.4,"go",1},{3.8,"go",0}},"up the stairs of his house, running"},
    {"trapaf",2,0,0,0,0,5.0,{{.4,"go",1},{3.8,"go",0}},"down again"},
    {"trapstap",1,0,0,0,0,7.0,{{.4,"go",.35},{6.,"go",0}},"up the stairs, walking"},
    {"helling",3,0,0,0,0,6.0,{{.5,"go",1},{2.5,"go",0},{3.2,"yaw",1.5708},{3.2,"go",1},{4.6,"go",0}},"up a hill, and across it"},
    {"afstap",4,0,0,0,0,5.0,{{.5,"go",1},{2.2,"go",.35},{3.8,"go",0}},"kerbs, up and down"},
    {"val",5,0,0,0,0,5.0,{{.4,"go",.6},{3.6,"go",0}},"off a roof ten metres high"},
    {"stoep",6,-812.6,378.,4.2,2.53,9.0,{{0.,"go",.8},{3.,"yaw",.96},{6.,"yaw",2.53},{8.,"yaw",-.6}},"past a house in the town, over its terrace"},
    {"strand",6,-3765.,18.,0.,0.,9.0,{{0.,"go",.7}},"out of the shallows, up the beach"},
    {"kasteel",6,1186.6,2404.,6.5,1.5708,9.0,{{.5,"go",1},{4.,"yaw",-1.5708},{7.5,"go",0}},"up the winding stairs of the castle, and down again"},
    {"kust",6,-300.,-30.,0.,0.,14.0,{{.5,"go",1},{3.,"yaw",1.57},{5.,"boost",1},{7.,"boost",0},{7.,"jump",1},{9.,"go",0},{11.,"yaw",-1.2},{11.,"go",.4},{13.,"go",0}},"past the harbour sheds and over a fence"},
    {"bordes",7,0,0,0,0,5.0,{{.4,"go",.8},{2.2,"go",.45},{4.2,"go",0}},"off a terrace of half a metre, running, and up a ledge again"},
    {"zwem",6,-3778.,18.,0.,3.1416,19.0,{{0.,"go",1},{5.,"up",-1},{7.,"up",1},{8.5,"up",0},{8.5,"yaw",0.},{17.5,"go",0}},"into the sea, swimming, diving, up again, round and out"},
    {"uitzee",8,0,0,0,0,10.0,{{0.,"go",1},{8.5,"go",0}},"out of the water, up the beach, running"},
    {"uitzee2",8,9,0,0,0,14.0,{{0.,"go",.5},{12.,"go",0}},"out of the water, up another beach, walking"},
    {"inzee",9,4,0,0,0,10.0,{{.3,"go",1},{8.5,"go",0}},"off the beach into the water, running, and he lies there"},
    {"inzee2",9,13,0,0,0,14.0,{{.3,"go",.5},{12.,"go",0}},"off a beach into the water, walking"},
    {"kade",6,-400.,182.,-1.,4.7124,4.0,{{0.,"go",1},{2.5,"go",0}},"out of the water onto a quay"},
    {"wuif",0,0,0,0,0,9.0,{{.5,"wave",1},{2.6,"wave",0},{3.3,"wave",1},{4.6,"go",1},{4.6,"wave",0},{5.6,"go",0},{5.7,"cheer",1},{7.,"cheer",0}},"waving, and off in the middle of it; cheering after a run"},
};

struct Sheet { double t; Placed at; FBody bones; double floor[2],under[2][2]; double speed,z,yaw,climb; bool air; bool own=true; double phase=0.,sunk=0.; island::tred::Walker::Foot foot[2]; };

static int Hill=0; static bool Hills=false;
struct Stage {
    Game g; double heading=0.;
    std::vector<std::array<double,2>> kerbs;
    explicit Stage(const Scene& s)
    {
        g.SetActiveForTest(Foot); Pose p;
        if(s.place!=6 && (s.place==0 || s.place>=4)) {
            g.walls.push_back({0.,0.,60.,60.,600.,599.}); g.walls.back().deck=true; p.z=600.;
            if(s.place==5) { g.walls.push_back({0.,0.,3.,3.,610.,609.}); g.walls.back().deck=true; p.z=610.; }
            if(s.place==7) { g.walls.push_back({0.,0.,3.5,6.,600.45,599.}); g.walls.back().deck=true; p.z=600.45; g.walls.push_back({9.,0.,2.,6.,600.3,599.}); g.walls.back().deck=true; }
            if(s.place==4) for(int i=0;i<4;i++) { g.walls.push_back({4.+i*5.,0.,1.2,8.,600.+.13+.05*i,599.}); g.walls.back().deck=true; }
        } else if(s.place==8 || s.place==9) {
            // A beach of the land as it is now: s.x is which one. From a metre and a half of water onto dry sand (8), or the other way (9).
            int n=int(s.x); bool found=false; for(double x=-3300.;x<3300. && !found;x+=61.) for(double y=-3300.;y<3300. && !found;y+=67.) {
                const double h=Surface(x,y); if(h<-1.9 || h>-1.5) continue;
                for(int k=0;k<8 && !found;k++) { const double a=k*.785398,ux=std::cos(a),uy=std::sin(a); bool good=true; double was=h; double wet=99.; for(double d=1.;d<=26.;d+=1.) { const double e=Surface(x+ux*d,y+uy*d); if(e<was-.02 || e>was+.35 || std::abs(g.Floor(x+ux*d,y+uy*d,1.e6)-e)>.02) good=false; was=e; if(e>.2 && wet>98.) wet=d; }
                    if(good && was>1. && wet<20. && n--==0) { found=true; const double w=s.place==8?0.:26.; p.x=x+ux*w; p.y=y+uy*w; p.yaw=heading=s.place==8?a:a+3.14159265; p.z=s.place==8?-1.:g.Floor(p.x,p.y,1.e6); printf("beach %s: %.0f,%.0f heading %.2f\n",s.name,x,y,a); } }
            }
        } else if(s.place==6) {
            p.x=s.x; p.y=s.y; p.z=s.z<0.?s.z:g.Floor(s.x,s.y,s.z>0.?s.z:1.e6); p.yaw=s.yaw;
        } else if(s.place<=2) {
            const Inside& h=CastleInside; g.Furnish(h); int best=0; double most=0.;
            for(int i=0;i<h.stairCount;i++) { const Stair& c=h.stairs[i]; const double up=c.z1-c.z0,l=std::hypot(c.x1-c.x0,c.y1-c.y0); if(up>most && up/l>.3) { most=up; best=i; } }
            const Stair& c=h.stairs[best]; const double l=std::hypot(c.x1-c.x0,c.y1-c.y0),ux=(c.x1-c.x0)/l,uy=(c.y1-c.y0)/l;
            const bool down=s.place==2; heading=down?std::atan2(-uy,-ux):std::atan2(uy,ux);
            p.x=h.x+(down?c.x1+ux*1.2:c.x0-ux*1.6); p.y=h.y+(down?c.y1+uy*1.2:c.y0-uy*1.6); p.z=g.Floor(p.x,p.y,h.z+(down?c.z1:c.z0)+.4); p.yaw=heading;
        } else {
            // The steepest meadow near the flank of the mountain that he can still walk up; Hill: the next one, and the next.
            std::vector<std::array<double,3>> all; for(double x=-1500.;x<1500.;x+=37.) for(double y=-1700.;y<1500.;y+=41.) {
                const double a=Surface(x,y),b=Surface(x+8.,y); const double up=(b-a)/8.; bool even=true;
                for(double d=0.;d<16.;d+=2.) { const double e=Surface(x+d+2.,y)-Surface(x+d,y); if(e<.35 || e>.75) even=false; }
                // Across it as well: where the flank falls away under him at more than one in five his feet still slide (`hills` shows it), and this scene is about the hill.
                for(double d=-6.;d<14.;d+=2.) if(std::abs(Surface(x+11.,y+d+2.)-Surface(x+11.,y+d))>.4) even=false;
                if(even && a>3. && up<.36) all.push_back({up,x-1.,y});
            }
            std::stable_sort(all.begin(),all.end(),[](const auto& a,const auto& b) { return a[0]>b[0]; }); const auto& at=all[size_t(std::clamp(Hill,0,int(all.size())-1))]; p.x=at[1]; p.y=at[2];
            p.z=g.Floor(p.x,p.y,1.e6); if(Hills) std::printf("hill %d of %zu at %.0f,%.0f, %.2f up, %.2f across  ",Hill,all.size(),p.x,p.y,at[0],(Surface(p.x+10.,p.y+4.)-Surface(p.x+10.,p.y-4.))/8.);
        }
        g.fleet[Foot]=p;
    }
};

// What AnimateCast decides for somebody on foot: which movement, and where in it.
struct Asked { EClip clip=EClip::Idle; double frame=0.,fade=.2; bool feet=false; double rise=0.,lean=0.; };
static Asked Wish(const Game& g,double speed,double clock,double wave,double cheer,double skid)
{
    Asked a; const Pose& p=g.Player(); const auto& m=g.motion;
    a.frame=clock*30.;
    static double stroke=0.;
    if(g.Brink()>-1.e8) { a.fade=.25; return a; }
    if(g.Swimming()) {
        a.fade=.3; const double up=100.-double(IslandHero::WaterLine);
        if(g.Under()>.35) { a.clip=EClip::Dive; stroke+=.5*(.55+.75*FMath::Min(2.,speed/1.6)); a.frame=stroke; a.rise=20.; a.lean=p.pitch*57.29578; }
        else if(speed>.45) { a.clip=EClip::Crawl; stroke+=.5*FMath::Clamp(speed/double(Film(EClip::Crawl).Speed)*.75,.6,1.9); a.frame=stroke; a.rise=up+2.*FMath::Sin(clock*1.9); }
        else { a.clip=EClip::Tread; a.rise=up+2.5*FMath::Sin(clock*1.7); }
        return a;
    }
    if(g.airborne || g.airTime>.06) { a.clip=EClip::Air; a.fade=.22; if(g.airTime<.16 && p.vz>1.) { a.clip=EClip::Jump; a.frame=IslandHero::JumpOff+g.airTime*20.; a.fade=.16; } }
    else if(m.landing>0. && speed<1.6) { a.clip=EClip::Land; a.frame=(1.-FMath::Clamp(m.landing/.28,0.,1.))*Film(EClip::Land).Frames; a.fade=.16; }
    else if(speed>.12) { a.clip=speed<2.1?EClip::Walk:speed<4.2?EClip::Run:EClip::Sprint; a.feet=true; }
    else a.feet=true;
    if(a.feet && wave>0. && speed<.12) { a.clip=EClip::Wave; a.frame=wave*30.; a.fade=.32; a.feet=false; }
    if(a.feet && cheer>0. && speed<.3) { a.clip=EClip::Cheer; a.frame=cheer*30.; a.fade=.2; a.feet=false; }
    if(a.feet && skid<.42 && speed<3.4) { a.clip=EClip::Skid; a.frame=skid*30.; a.fade=.14; a.feet=false; }
    return a;
}

static const FVector3f Heel0(0.f,-4.f,-B::Rest[B::FootL].Z+.4f), Ball0(0.f,7.4f,-B::Rest[B::FootL].Z+1.2f);
static FVector3f Spot(const Sheet& s,const FVector3f& p) { const FVector3f r=s.at.Rel(p); return {float(s.at.x+r.X),float(s.at.y+r.Y),float(s.at.z+r.Z)}; }
static FVector3f Sole(const Sheet& s,int e,int k) { const int F=e?B::FootR:B::FootL; return Spot(s,s.bones.P[F]+s.bones.G[F].RotateVector(k?Ball0:Heel0)); }

static std::vector<Sheet> Play(const Scene& s,double fps=60.)
{
    Stage st(s); Game& g=st.g; Control c; c.viewYaw=s.place==6?s.yaw:st.heading; double wave=0.,cheer=0.; size_t next=0; double jump=0.;
    FGang gang; std::vector<Sheet> out; double clock=0.; bool wavy=false,glad=false; double skid=9.,was=0.;
#ifdef VOORHEEN
    oud::Old old;
#endif
    const double dt=1./fps;
    for(double t=0.;t<s.seconds;t+=dt) {
        while(next<s.keys.size() && s.keys[next].at<=t) {
            const Key& k=s.keys[next++]; const std::string w=k.what;
            if(w=="go") c.go=k.value; else if(w=="yaw") c.viewYaw=st.heading+k.value; else if(w=="up") c.up=k.value; else if(w=="boost") c.boost=k.value>0.; else if(w=="jump") jump=.10; else if(w=="wave") { wavy=k.value>0.; wave=0.; } else if(w=="cheer") { glad=k.value>0.; cheer=0.; }
        }
        c.jump=jump>0.; jump-=dt; if(wavy) wave+=dt; if(glad) cheer+=dt;
        g.Step(c,dt); clock+=dt;
        const Pose& p=g.Player(); const auto& m=g.motion; const bool climbs=g.Brink()>-1.e8; const double speed=climbs?0.:std::abs(m.gait);
        const bool wet=g.Swimming(), air=!wet && (g.airborne || g.airTime>.06);
        skid+=dt; if(was>3.3 && speed<was-dt*5. && skid>1.2 && !air && !wet) skid=0.;
        was=speed;
        const Asked a=Wish(g,speed,clock,wavy?wave:0.,glad?cheer:0.,skid);
        static FStance S; static FBody bones;
        Sheet one; one.t=t; one.speed=speed; one.z=p.z; one.yaw=p.yaw; one.climb=p.vz; one.air=air;
        const auto floor=[&](double x,double y,double z) { return g.Floor(x,y,z+.35); };
#ifdef VOORHEEN
        (void)gang; old.Step(g,a,speed,dt,clock,S,bones,one.at);
#else
        const bool goes=OwnFeet(a.clip) && speed>.12;
        gang.Play(a.clip,a.frame,Kin(a.clip)?(speed>.12?speed:0.):-1.,m.stride,dt,a.fade,S);
        gang.Fly(S,p.vz,p.z-g.Floor(p.x,p.y,p.z+.1),a.clip==EClip::Air || a.clip==EClip::Jump,dt);
        static FHands hands; if(clock<=dt*1.5) hands=FHands();
        hands.Climb(g.Brink()>-1.e8,(g.Brink()-p.z)*100.,p.x,p.y,dt,S,bones);
        gang.Weigh(speed,m.lean*57.3,!air && !wet,dt);
        static FEase rise,tilt; if(clock<=dt*1.5) rise=tilt=FEase(); rise.To(a.rise,18.,dt); tilt.To(a.lean,14.,dt);
        const double yaw=gang.Feet.Heading(p.yaw,dt), z=gang.Feet.Height(p.z,air || wet?p.vz:0.,!air && !wet,dt);
        for(int i=0;i<Kinds;i++) Joint(S,i,bones);
        const FQuat4f turn=Rotator(tilt.At-gang.Lean.At,yaw*57.29578,gang.Side.At);
        one.at.turn=turn*Rotator(0.,-90.,0.); one.at.x=p.x*100.; one.at.y=p.y*100.; one.at.z=z*100.+rise.At;
        if(wet) { const FVector3f mid(0.f,0.f,float(IslandHero::BodyMiddle)),r=turn.RotateVector(mid); one.at.x-=r.X; one.at.y-=r.Y; one.at.z+=mid.Z-r.Z; }
        gang.Stand(bones,one.at,m.stride,speed,goes,!air && !wet,OwnFeet(a.clip) && !wet,wet,p.vz,dt,floor);
        gang.Halve(bones);
        one.own=OwnFeet(a.clip) && !wet; one.phase=FMath::Frac(m.stride); one.sunk=gang.Feet.sunk; for(int e=0;e<2;e++) one.foot[e]=gang.Feet.foot[e];
#endif
        one.bones=bones;
        for(int e=0;e<2;e++) { const FVector3f k=one.at.Rel(bones.P[e?B::FootR:B::FootL]); one.floor[e]=floor(p.x+k.X*.01,p.y+k.Y*.01,p.z); }
        for(int e=0;e<2;e++) for(int k=0;k<2;k++) { const FVector3f u=Sole(one,e,k); one.under[e][k]=floor(u.X*.01,u.Y*.01,p.z); }
        out.push_back(one);
    }
    return out;
}

struct Told { double slip=0.,slipAll=0.; int steps=0,late=0; double jerk=0.,jerkAt=0.,jerks=0.; int jerkBone=0; double deep=0.,hover=0.,hop=0.,hopAt=0.; double slipAt=0.; };
static FQuat4f Whole(const Sheet& s,int k) { return s.at.turn*s.bones.G[k]; }
static double Angle(const FVector3f& a) { return a.Size()*57.29578; }
static FVector3f Spun(const FQuat4f& now,const FQuat4f& was) { FQuat4f q=now*was.Inverse(); if(q.W<0.f) q=FQuat4f(-q.X,-q.Y,-q.Z,-q.W); const FVector3f u(q.X,q.Y,q.Z); return u*(2.f); }

static Told Count(const std::vector<Sheet>& film,bool say=false)
{
    Told r; const double dt=film.size()>1?film[1].t-film[0].t:1./60.;
    const int main[]={B::Pelvis,B::Spine,B::Chest,B::Head,B::UarmL,B::FarmL,B::UarmR,B::FarmR,B::ThighL,B::ShinL,B::ThighR,B::ShinR};
    double held[2]={0.,0.}; bool on[2]={false,false}; std::vector<double> all;
    for(size_t i=2;i<film.size();i++) {
        const Sheet& a=film[i-1]; const Sheet& b=film[i];
        double low=1.e9;
        for(int e=0;e<2;e++) {
            double slid=1.e9; bool touch=false;
            for(int k=0;k<2;k++) {
                const FVector3f u=Sole(a,e,k),v=Sole(b,e,k); const double own=k?1.2:.4,hu=u.Z-a.under[e][k]*100.-own,hv=v.Z-b.under[e][k]*100.-own;
                low=FMath::Min(low,hv); if(!b.air) r.deep=FMath::Min(r.deep,hv);
                if(hu<.6 && hv<.6) { touch=true; slid=FMath::Min(slid,double(std::hypot(v.X-u.X,v.Y-u.Y))); }
            }
            if(touch && !b.air && b.own && a.own) { held[e]+=slid; on[e]=true; if(say && slid>.2) std::printf("   %s %.2f at %.2f\n",e?"right":"left",slid,b.t); }
            else if(on[e]) { r.slipAll+=held[e]; r.steps++; if(held[e]>2.) { r.late++; if(say) std::printf("   %s slid %.1f cm until %.2f (%.1f m/s%s)\n",e?"right":"left",held[e],b.t,b.speed,b.air?", air":""); } if(held[e]>r.slip) { r.slip=held[e]; r.slipAt=b.t; } held[e]=0.; on[e]=false; }
        }
        if(!b.air) r.hover=FMath::Max(r.hover,low);
        for(int e=0;e<2;e++) if(held[e]>r.slip) { r.slip=held[e]; r.slipAt=b.t; }
        const Sheet& z=film[i-2];
        for(int k:main) {
            const double j=Angle(Spun(Whole(b,k),Whole(a,k))-Spun(Whole(a,k),Whole(z,k)))/dt;
            all.push_back(j); if(say && j>2600.) std::printf("   bone %d leaps %.0f at %.2f (%.1f m/s%s)\n",k,j,b.t,b.speed,b.air?", air":""); if(j>r.jerk) { r.jerk=j; r.jerkAt=b.t; r.jerkBone=k; }
        }
        const FVector3f p0=Spot(z,z.bones.P[B::Head]),p1=Spot(a,a.bones.P[B::Head]),p2=Spot(b,b.bones.P[B::Head]);
        const double hop=std::abs(p2.Z-2.*p1.Z+p0.Z); if(hop>r.hop) { r.hop=hop; r.hopAt=b.t; }
    }
    std::sort(all.begin(),all.end()); if(!all.empty()) r.jerks=all[size_t(double(all.size()-1)*.99)];
    return r;
}

int main(int n,char** v)
{
    const std::string way=n>1?v[1]:"";
    if(way=="film" && n>3) {
        for(const Scene& s:Scenes) if(!std::strcmp(s.name,v[2])) {
            const auto film=Play(s); FILE* f=std::fopen(v[3],"wb"); assert(f);
            const int head[2]={int(film.size()),int(B::Bones)}; std::fwrite(head,4,2,f);
            for(const Sheet& o:film) {
                const float line[]={float(o.t),float(o.at.x),float(o.at.y),float(o.at.z),o.at.turn.X,o.at.turn.Y,o.at.turn.Z,o.at.turn.W,float(o.speed),float(o.z*100.),float(o.yaw),float(o.air),float(o.floor[0]*100.),float(o.floor[1]*100.)};
                std::fwrite(line,4,14,f); std::fwrite(o.bones.G,sizeof(FQuat4f),size_t(B::Bones),f); std::fwrite(o.bones.P,sizeof(FVector3f),size_t(B::Bones),f);
            }
            std::fclose(f); return 0;
        }
        return 2;
    }
    if(way=="spoor" && n>4) {
        for(const Scene& s:Scenes) if(!std::strcmp(s.name,v[2])) for(const Sheet& o:Play(s)) if(o.t>=std::atof(v[3]) && o.t<=std::atof(v[4])) {
            const FVector3f head=Spot(o,o.bones.P[B::Head]),hip=Spot(o,o.bones.P[B::Pelvis]);
            std::printf("%5.2f v%4.1f ph%.2f z%6.1f head%6.1f hip%6.1f sunk%5.1f",o.t,o.speed,o.phase,o.at.z-o.floor[0]*100.,head.Z-o.floor[0]*100.,hip.Z-o.floor[0]*100.,o.sunk*100.);
            for(int e=0;e<2;e++) { const auto& f=o.foot[e]; const double c=std::cos(o.yaw),n2=std::sin(o.yaw),dx=f.x-o.at.x*.01,dy=f.y-o.at.y*.01; const FVector3f k=Spot(o,o.bones.P[e?B::FootR:B::FootL]);
                std::printf(" |%c s%.2f fwd%6.1f side%6.1f z%5.1f tip%4.0f ank%5.1f/%5.1f",f.down?'#':'.',f.s,100.*(dx*c+dy*n2),100.*(-dx*n2+dy*c),100.*(f.z-o.floor[e]),f.tip*57.3,100.*((k.X-o.at.x)*.01*c+(k.Y-o.at.y)*.01*n2),k.Z-o.floor[e]*100.); }
            std::printf("\n");
        }
        return 0;
    }
    if(way=="hills") { Hills=true; for(const Scene& q:Scenes) if(!std::strcmp(q.name,"helling")) for(Hill=0;Hill<24;Hill++) { const Told r=Count(Play(q)); std::printf("slip %.2f at %.2f, mean %.2f, deep %.2f\n",r.slip,r.slipAt,r.steps?r.slipAll/r.steps:0.,r.deep); } return 0; }
    int bad=0;
    std::printf("%-9s %6s %6s %5s %5s  %7s %7s %5s %4s  %6s %6s  %5s %5s\n","scene","slip","mean","steps",">2cm","jerk99","jerk","at","bone","deep","hover","hop","at");
    for(const Scene& s:Scenes) {
        const Told r=Count(Play(s),way=="say");
        std::printf("%-9s %6.2f %6.2f %5d %5d  %7.0f %7.0f %5.2f %4d  %6.2f %6.2f  %5.2f %5.2f  slip at %.2f\n",s.name,r.slip,r.steps?r.slipAll/r.steps:0.,r.steps,r.late,r.jerks,r.jerk,r.jerkAt,r.jerkBone,r.deep,r.hover,r.hop,r.hopAt,r.slipAt);
        if(r.slip>2.) ++bad;
    }
    std::printf(bad?"GANG: %d scenes in which a foot slides\n":"GANG OK\n",bad);
    return bad?1:0;
}
