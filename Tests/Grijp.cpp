// His arms, without the engine: both palms on the crate he pushes, the ice cream in his fist and at his mouth, a throw that goes ahead.
//   Grijp                                   the test
//   Grijp bones <push|low|cone|bite|flat|string|toss> <seconds> <file>
#undef NDEBUG
#include "CoreMinimal.h"
#include "IslandHouse.inl"
#include "IslandTred.h"
#include "IslandHero.inl"
#include "IslandPoses.inl"
#include "IslandGang.inl"
#include "IslandFittings.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <string>
#include "IslandZit.inl"
#include "IslandGrijp.inl"
using namespace alive;

struct Case { const char* name; FHandsWant w; double speed; bool toss; };
static Case Of(const std::string& s)
{
    Case c{"",{},0.,false};
    if(s=="push") { c.w.bPush=true; c.w.Face[0]=c.w.Face[1]=31.f; c.w.High=74.f; c.speed=2.; }
    if(s=="low") { c.w.bPush=true; c.w.Face[0]=c.w.Face[1]=33.f; c.w.High=48.f; c.speed=1.5; }
    if(s=="schuin") { c.w.bPush=true; c.w.Face[0]=26.f; c.w.Face[1]=36.f; c.w.High=70.f; c.speed=3.; }
    if(s=="cone" || s=="bite") c.w.Holds=EHolds::Stick;
    if(s=="loop") { c.w.Holds=EHolds::Stick; c.speed=5.; }
    if(s=="flat") c.w.Holds=EHolds::Flat;
    if(s=="string") c.w.Holds=EHolds::String;
    if(s=="pan" || s=="pangooi") c.w.Holds=EHolds::Pan;
    if(s=="panloop") { c.w.Holds=EHolds::Pan; c.speed=5.; }
    if(s=="aai") { c.w.bPat=true; c.w.Spot=FVector3f(-4.f,46.f,56.f); }
    if(s=="flank") { c.w.bPat=c.w.bFlank=true; c.w.Spot=FVector3f(-12.f,34.f,84.f); }
    if(s=="ster" || s=="sterlinks" || s=="sterijs") c.speed=5.;
    if(s=="sterijs") c.w.Holds=EHolds::Stick;
    if(s=="aaieend") { c.w.bPat=true; c.w.Spot=FVector3f(4.f,46.f,56.f); c.w.Holds=EHolds::Flat; }
    if(s=="tosseend") { c.toss=true; c.w.Holds=EHolds::Flat; }
    if(s=="toss" || s=="heave" || s=="put") c.toss=true;
    return c;
}
int main(int n,char** v)
{
    const bool bones=n>4 && !std::strcmp(v[1],"bones"); int bad=0,cases=0;
    for(const char* name:{"push","low","schuin","cone","bite","loop","flat","string","pan","panloop","pangooi","toss","heave","put","aai","flank","ster","sterlinks","sterijs","aaieend","tosseend","klim","klimhoog"}) {
        if(bones && std::strcmp(v[2],name)) continue;
        Case c=Of(name); FHands h; FBody was,older; static FBody b; int have=0; double when=0.; int which=0; double leap=0.,off=0.,mouth=0.,ahead=-99.,fast=0.,slack=0.,panlow=999.,panhigh=0.,panaside=0.,pannear=999.,panbent=0.; ++cases;
        const double end=bones?std::atof(v[3]):3.; FHandsWant none; FVector3f before(0.f,0.f,0.f);
        for(double t=0.;t<end;t+=1./60.) {
            FStance s; if(c.speed>0.) Read(c.speed>4.?EClip::Run:EClip::Walk,t*30.*(c.speed>4.?1.:c.speed/1.2),s); else if(!std::strncmp(name,"aai",3)) Read(EClip::Land,.30*Film(EClip::Land).Frames,s); else Read(EClip::Idle,t*30.,s);
            FHandsWant w=t<.3 || (t>2. && !bones)?none:c.w; w.Bite=!std::strcmp(name,"bite")?t-1.2:9.; if(!std::strcmp(name,"pangooi")) { w.Flick=t<1.?9.:t-1.; w.Plop=t<1.5?9.:t-1.5; }
            if(c.toss && t>=.5 && t-1./60.<.5) h.Throw(!std::strcmp(name,"heave")?1:!std::strcmp(name,"put")?2:0);
            const bool star=!std::strncmp(name,"ster",4); const float left=!std::strcmp(name,"sterlinks")?1.f:-1.f;
            if(star && t>=1. && t-1./60.<1.) h.Grab(FVector3f(left*60.f,90.f,50.f));
            const bool climbs=!std::strncmp(name,"klim",4); double edge=0.; bool on=false;
            if(climbs) {                                        // as Game::Step pulls him up
                const double from=!std::strcmp(name,"klim")?125.:330.,take=.65+.001*from,k=(t-.8)/take; on=k>=0. && k<1.; const double e=std::min(1.,std::max(0.,k*1.45)); edge=from*(1.-e*e*(3.-2.*e));
                Read(EClip::Idle,t*30.,s);
            }
            h.Do(w,1./60.,s,b); h.Climb(on,edge,0.,edge<8.?(8.-edge)*.05:0.,1./60.,s,b);
            if(on && edge>60. && edge<84. && t>1.) off=std::max(off,h.Off);
            FSeated::All(s,b); h.Held(b);
            for(int k:{int(B::Chest),int(B::Head),int(B::UarmL),int(B::FarmL),int(B::HandL),int(B::UarmR),int(B::FarmR),int(B::HandR)}) if(have>1) {
                const auto spun=[](const FQuat4f& now,const FQuat4f& old) { FQuat4f q=now*old.Inverse(); if(q.W<0.f) q=FQuat4f(-q.X,-q.Y,-q.Z,-q.W); return FVector3f(q.X,q.Y,q.Z)*2.f; };
                const double l=double((spun(b.G[k],was.G[k])-spun(was.G[k],older.G[k])).Size())*57.3*60.; if(l>leap) { leap=l; when=t; which=k; }
            }
            if(w.bPush && t>.8) for(int e=0;e<2;e++) {
                const int H=e?B::HandR:B::HandL; const FVector3f palm=b.P[H]+b.G[H].RotateVector(FHands::Fingers(e)*5.5f+FHands::Palm(e)*2.2f);
                off=std::max(off,std::fabs(double(palm.Y)-w.Face[e])); slack=std::max(slack,1.-double(b.G[H].RotateVector(FHands::Palm(e)).Y));
            }
            if(star && t>1.12 && t<1.16) {                      // his arm points at it
                const int A=h.Arm?B::UarmR:B::UarmL,H=h.Arm?B::HandR:B::HandL; FVector3f arm=b.P[H]-b.P[A]; const float along=arm.Size(); arm.Normalize();
                off=std::max(off,std::acos(std::min(1.,double(arm|h.Way)))*57.3); slack=std::max(slack,34.-double(along)); if(h.Arm!=(!std::strcmp(name,"ster")?1:0)) off=99.;
            }
            if(star && t>1.45 && t<1.6) mouth=std::max(mouth,16.-double((b.P[h.Arm?B::HandR:B::HandL]-b.P[B::Head]).Size()));      // his fist stays out of his face
            if(w.bPat && t>1.) off=std::max(off,h.Off);
            if(w.Holds==EHolds::Pan && t>.8) {                   // the middle of the pan: level, before his belly, clear of him; and his wrist
                const FVector3f mid=h.Grip+h.Axis*34.f; FVector3f arm=b.P[B::HandR]-b.P[B::FarmR]; arm.Normalize(); const double bent=std::acos(std::min(1.,std::max(-1.,double(arm|b.G[B::HandR].RotateVector(FHands::Fingers(1))))))*57.3;
                panlow=std::min(panlow,double(mid.Z)); panhigh=std::max(panhigh,double(mid.Z)); panaside=std::max(panaside,std::fabs(double(mid.X))); pannear=std::min(pannear,double(mid.Y)); slack=std::max(slack,std::fabs(std::asin(double(h.Axis.Z)))*57.3); panbent=std::max(panbent,bent);
            }
            if(w.Holds==EHolds::Stick && t>.8) { const double tilt=std::acos(std::min(1.,double(h.Axis.Z)))*57.3; slack=std::max(slack,tilt); }
            if(!std::strcmp(name,"bite") && t>1.44 && t<1.50) { const FVector3f top=h.Grip+h.Axis*37.f,lips=b.P[B::Head]+b.G[B::Head].RotateVector(FVector3f(0.f,11.f,6.f)); mouth=std::max(mouth,double((top-lips).Size())); }
            if(c.toss) { const FVector3f ball=h.Ball(b); if(std::fabs(t-.5-(h.How?.05:FHands::Leaves))<.009) { ahead=ball.Y; fast=double(ball.Y-before.Y)*60.; } before=ball; }
            older=was; was=b; ++have;
        }
        if(bones) {
            for(const auto& k:B::Halves) { b.G[k.Bone]=Nlerp(b.G[k.From],b.G[k.To],.5f); b.P[k.Bone]=b.P[k.To]; }
            FILE* f=std::fopen(v[4],"wb"); assert(f); std::fwrite(b.G,sizeof(FQuat4f),size_t(B::Bones),f); std::fwrite(b.P,sizeof(FVector3f),size_t(B::Bones),f); std::fclose(f);
            std::printf("%s grip %.1f %.1f %.1f axis %.2f %.2f %.2f\n",name,h.Grip.X,h.Grip.Y,h.Grip.Z,h.Axis.X,h.Axis.Y,h.Axis.Z); return 0;
        }
        bool wrong=leap>(c.toss?4200.:!std::strcmp(name,"bite")?2600.:c.speed>4.?2200.:1500.);
        if(c.w.bPush) wrong|=off>3.2 || slack>.35;
        if(!std::strcmp(name,"bite")) wrong|=mouth>9.;
        if(!std::strncmp(name,"klim",4)) { wrong=off>3. || leap>3600.; std::printf("%-8s hands at most %.1f cm off the edge\n",name,off); }
        if(!std::strncmp(name,"ster",4)) { wrong=leap>4200. || off>12. || mouth>0.; std::printf("%-9s points %.0f degrees past it, arm %.1f cm short, fist %.1f\n",name,off,slack,mouth); }
        if(c.w.Holds==EHolds::Pan) wrong|=panaside>14. || pannear<34. || slack>(std::strcmp(name,"pangooi")?12.:45.) || panlow<50.;
        if(c.w.bPat) { wrong|=off>2.; std::printf("%-7s hand at most %.1f cm off\n",name,off); }
        if(c.toss && std::strcmp(name,"put")) wrong|=ahead<5. || fast<150.;
        bad+=wrong;
        std::printf("%-7s leap %5.0f (bone %d at %.2f)",name,leap,which,when);
        if(c.w.bPush) std::printf(", palms at most %.1f cm from it, turned away %.2f",off,slack);
        if(c.w.Holds==EHolds::Pan) std::printf(", pan %.0f to %.0f cm high, %.0f cm aside, never nearer than %.0f cm, tilts %.0f degrees, wrist bent %.0f",panlow,panhigh,panaside,pannear,slack,panbent);
        if(c.w.Holds==EHolds::Stick) std::printf(", tilts at most %.0f degrees",slack);
        if(!std::strcmp(name,"bite")) std::printf(", %.1f cm from his lips",mouth);
        if(c.toss) std::printf(", leaves his hand %.0f cm ahead at %.0f cm/s",ahead,fast);
        std::printf("%s\n",wrong?"  <<":"");
    }
    std::printf(bad?"GRIJP: %d of %d are wrong\n":"GRIJP OK, %d of %d\n",bad?bad:cases,cases); return bad?1:0;
}
