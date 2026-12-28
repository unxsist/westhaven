// Plays the poses of IslandHeldPose.inl along a path of Tests/Held.cpp (tmp/pad/<name>.csv), without the engine and without the world: seconds on a Linux PC.
//   pose <in.csv> <out.bin>     per picture: 14 numbers and his bones, as Tests/Gang.cpp writes them (Tools/held/poppetje.py draws them), and how much a bone jerks
#undef NDEBUG
#include "CoreMinimal.h"
#include "IslandTred.h"
#include "IslandHero.inl"
#include "IslandPoses.inl"
#include "IslandGang.inl"
#include "IslandFittings.h"
#include "IslandZit.inl"
#include "IslandGrijp.inl"
#include "IslandHeldPose.inl"
#include <cstdio>
#include <map>
#include <string>
#include <vector>
using namespace alive;
int main(int argc,char** argv)
{
    if(argc<3) return 2; std::FILE* f=std::fopen(argv[1],"rb"); if(!f) return 2; std::vector<char> line(4000); std::vector<std::string> names; std::vector<std::map<std::string,double>> rows;
    while(std::fgets(line.data(),int(line.size()),f)) { std::vector<std::string> w; std::string c; for(char* p=line.data();*p;p++) { if(*p==',' || *p=='\n' || *p=='\r') { w.push_back(c); c.clear(); if(*p!=',') break; } else c+=*p; } if(names.empty()) { names=w; continue; } std::map<std::string,double> r; for(size_t i=0;i<w.size() && i<names.size();i++) r[names[i]]=std::atof(w[i].c_str()); rows.push_back(r); }
    std::fclose(f); std::FILE* o=std::fopen(argv[2],"wb"); int n=int(rows.size()),k=B::Bones; std::fwrite(&n,4,1,o); std::fwrite(&k,4,1,o);
    FHeldPose H; FHeldCape Cape; FGang Gang; static FStance S; static FBody Bones,Was,Before; double phase=0.,x0=0.,y0=0.; constexpr double Dt=1./60.; double worst[12]={},when[12]={}; int bone[12]={}; FQuat4f WasTurn; FVector3f WasOff(0.f,0.f,0.f);
    for(int i=0;i<n;i++) {
        auto& r=rows[size_t(i)]; const double gait=i?std::hypot(r["x"]-x0,r["y"]-y0)/Dt:0.; x0=r["x"]; y0=r["y"]; const int does=int(r["does"]); const double v=std::min(gait,9.); phase=phase+(v>.1?Dt*v/island::tred::Stride(v):0.); phase-=std::floor(phase);
        const bool air=does!=Loopt || r["ruimte"]>.2; const EClip Which=air?EClip::Air:v<.12?EClip::Idle:v<2.1?EClip::Walk:v<4.2?EClip::Run:EClip::Sprint; Gang.Play(Which,i*.5,air?-1.:v,phase,Dt,.2,S); Gang.Fly(S,r["vz"],r["ruimte"],air,Dt);
        FHeldWant W; W.Does=does; W.Suit=int(r["pak"]); W.Turns=int(r["beurt"]); W.Since=r["sinds"]; W.Yaw=r["koers"]; W.Up=r["op"]; W.Along=r["langs"]; W.Swing=r["hoek"]; W.Bank=r["bank"]; W.Steep=r["helling"]; W.Fast=r["snel"]; W.Beat=r["klapt"]; W.Arc=r["boog"]; W.Gap=r["ruimte"]; W.Air=r["lucht"];
        W.V=FVector3f(float(r["vx"]),float(r["vy"]),float(r["vz"])); W.Wall=FVector3f(float(r["wx"]),float(r["wy"]),0.f); W.Hook=FVector3f(float(r["kx"]),float(r["ky"]),float(r["kz"])); W.bThread=r["draad"]>.5; W.bTight=r["strak"]>.5; W.bRope=r["touw"]>.5; W.bWants=r["knop"]>.5;
        H.Step(W,Dt,1.); H.Pose(W,Dt,1.,S,Bones); FSeated::All(S,Bones); Gang.Halve(Bones);
        // Into the world: the figure of the suit, or him on his feet, and the way from the one into the other.
        const FQuat4f Plain=FHeldPose::Stands(FVector3f(float(std::cos(W.Yaw)),float(std::sin(W.Yaw)),0.f),FVector3f(0.f,0.f,1.f)); const float K=float(FMath::SmoothStep(0.,1.,H.In)); const FQuat4f T=H.In>0.?Nlerp(Plain,H.Turn,K):Plain; const FVector3f Off=H.In>0.?H.Off*K:FVector3f::ZeroVector;
        Cape.Lay(Bones,T,W.V,Dt,W.Does==Zweeft?1.:0.);
        FBody Out; for(int b=0;b<k;b++) { Out.G[b]=T*Bones.G[b]; Out.P[b]=T.RotateVector(Bones.P[b])+Off; }
        if(i>1) for(int b:{int(B::Head),int(B::HandL),int(B::HandR),int(B::FootL),int(B::FootR),int(B::Pelvis)}) { const double jerk=((Out.P[b]-Was.P[b])-(Was.P[b]-Before.P[b])).Size()*36.; if(does>=0 && does<11 && jerk>worst[does]) { worst[does]=jerk; when[does]=r["t"]; bone[does]=b; } }
        if(argc>4 && r["t"]>=std::atof(argv[3]) && r["t"]<=std::atof(argv[4])) { std::printf("%.2f %s thread %d tight %d side %d K %.2f hook %.1f %.1f %.1f",r["t"],std::to_string(does).c_str(),W.bThread,W.bTight,H.Side,H.ReachingNow(),W.Hook.X,W.Hook.Y,W.Hook.Z); for(int b:{int(B::HandL),int(B::HandR),int(B::FootL),int(B::FootR)}) { const FVector3f q=Out.P[b]-Out.P[B::Pelvis]; std::printf(" | %.0f %.0f %.0f",q.X,q.Y,q.Z); } std::printf("\n"); }
        Before=Was; Was=Out;
        const float L[14]={float(r["t"]),float(r["x"]*100.),float(r["y"]*100.),float(r["z"]*100.),T.X,T.Y,T.Z,T.W,float(gait),float(does),float(r["koers"]),W.bThread || W.bRope?1.f:0.f,float((r["grond"]-r["z"])*100.),0.f};
        std::fwrite(L,4,14,o); for(int b=0;b<k;b++) { const float q[4]={Bones.G[b].X,Bones.G[b].Y,Bones.G[b].Z,Bones.G[b].W}; std::fwrite(q,4,4,o); } for(int b=0;b<k;b++) { const FVector3f P=Bones.P[b]; const float q[3]={P.X,P.Y,P.Z}; std::fwrite(q,4,3,o); }
        const FVector3f Hh=H.World(H.Hold[H.Side],1.),Hk=W.Hook*100.f; const float E[8]={Off.X,Off.Y,Off.Z,Hh.X,Hh.Y,Hh.Z,float(H.Side),0.f}; std::fwrite(E,4,8,o); const float Z1[3]={Hk.X,Hk.Y,Hk.Z}; std::fwrite(Z1,4,3,o);
    }
    std::fclose(o); static const char* N[]={"loopt","vliegt","muur","plafond","zit","zwaai","zweeft","boog","hangt","knielt","zeilt"}; for(int i=0;i<11;i++) if(worst[i]>0.) std::printf("  %-8s hardest jerk %.0f m/s2, bone %d at %.2f\n",N[i],worst[i],bone[i],when[i]); return 0;
}
