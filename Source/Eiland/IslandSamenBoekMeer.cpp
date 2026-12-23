// The second half of the book of the two of them (IslandSamenBoek.h): what the others made for two, on the mountain, in the harbour, at home and
// on the rails. When is it done together, what is its picture, and where do they go when he presses on it?
#include "IslandSamenGame.h"
#include "IslandPaint.h"
#include "IslandDorp.h"
using namespace island;

namespace samenboek
{
using D=Gedaan;
Dash::Part PictureToo(int Which)
{
    namespace P=Dash::Play;
    switch(Which) {
    case D::Cable: return P::Height; case D::Sledge: return P::Sleigh; case D::Mine: return P::Coaster; case D::Pencil: return P::Brush; case D::Sleep: return P::Night; case D::Pancake: return P::Smile;
    case D::Stoke: return P::Gas; case D::Gold: return P::Coin; case D::Sail: return P::Wave; case D::Duck: return P::Swan; case D::Lifeboat: return P::Lens; case D::Fire: return P::Flame;
    case D::Volcano: return P::Volcano; case D::Chute: return P::Chute; case D::Swim: return P::Swimmer; default: return P::Moon;
    }
}

// Are they doing it now, he and that friend, so many metres apart? Asked twice a second; `Long1`: how many seconds it has to last.
bool DoneToo(const Game& G,const samen::State& F,int Which,int Who,double Least,double& Long1)
{
    const Pose& P=G.Player(); const auto& Rail=G.rail; const auto& Werf=G.werf;
    const bool bFoot=G.active==Foot && !G.company.Busy() && F.mode==samen::Mode::Foot; Long1=2.;
    const auto Drives=[&](int Train) { return Rail.Driver(Train)>=0 || (Rail.aboard==Train && Rail.trains[size_t(Train)].driven); };
    switch(Which) {
    case D::Cable: Long1=6.; return G.dorp.on==Dorp::Cabin && G.dorp.lift.way!=0 && Least<5.;
    case D::Sledge: if(G.dorp.on==Dorp::Behind) return true; if(G.dorp.on==Dorp::Sledge) for(const auto& One:G.dorp.anderen) if(One.rijdt && One.achterop && One.age<.6 && One.bij==G.words.me) return true; return false;
    case D::Mine: Long1=5.; return G.dorp.on==Dorp::Train && G.dorp.trein.out && Least<10.;
    case D::Pencil: { const auto* Line=G.pencil.Riding(); bool bMe=false,bHim=false; if(Line) for(int One:Line->taken) { bMe|=One==100; bHim|=One==Who; } return bMe && bHim; }
    case D::Sleep: { Long1=4.; bool bTaken=false; for(bool b:G.slaap.taken) bTaken|=b; return G.slaap.On() && bTaken && Least<12.; }
    case D::Stoke: return Rail.aboard>=0 && Rail.friends[size_t(Who)].train==Rail.aboard && (Rail.mate || Rail.friends[size_t(Who)].mate) && Rail.trains[size_t(Rail.aboard)].Hot()>.8;
    case D::Gold: Long1=1.; return Rail.pour>0. && Least<60. && (Drives(3) || Drives(7));
    case D::Sail: Long1=.4; for(int i=0;i<Jachten::Yachts;i++) if(Werf.jachten.sails[size_t(i)].two && Least<12. && FMath::Abs(Jachten::Lies(i).x-P.x)<12. && FMath::Abs(Jachten::Lies(i).y-P.y)<14.) return true; return false;
    case D::Duck: return Werf.on==Werf::Eend && Werf.jachten.Other(1-Werf.jachten.place);
    case D::Lifeboat: return Werf.on==Werf::Plons && Werf.redding.Other(1-Werf.redding.place);
    case D::Fire: { Long1=6.; const bool bHome=G.nook>=0 && !std::strcmp(G.spots[size_t(G.nook)].id,"kampvuur"), bGold=G.dorp.thing>=0 && G.dorp.things[size_t(G.dorp.thing)].kind==Dorp::Kind::Vuur; return bFoot && Least<6. && FMath::Abs(P.speed)<.6 && (bHome || bGold); }
    case D::Volcano: Long1=8.; return Least<130. && FMath::Square(P.x-VolcanoX)+FMath::Square(P.y-VolcanoY)<420.*420.;
    case D::Chute: return bFoot && Least<250. && (G.chute || G.skydive) && (F.flags&(samen::Flag::Aloft|samen::Flag::Hangs))!=0;
    case D::Swim: Long1=6.; return bFoot && G.swim && Least<16. && (F.flags&samen::Flag::Swims)!=0;
    case D::Space: Long1=4.; return G.space.trip==Spaceport::Floating && Least<160.;
    default: return false;
    }
}

// Where that is, if it has a place of its own: he comes to stand there, on foot. A name: the place on the map of that name.
const TCHAR* PlaceToo(const Game& G,int Which,FVector& At)
{
    const auto Here=[&](double X,double Y,double Z) { At=FVector(X,Y,Z); return TEXT(""); };
    switch(Which) {
    case D::Cable: { const auto& Foot1=dorp::Rope()[0].foot; return Here(Foot1.x,Foot1.y,Foot1.z+3.2); }
    case D::Sledge: { const auto Top=dorp::Slee().At(1.5); return Here(Top.x,Top.y,Top.z); }
    case D::Mine: { const auto Side1=G.dorp.InCart(1,1.9,0.,0.).at; return Here(Side1.x,Side1.y,Side1.z); }
    case D::Sail: return Here(Jachten::Lies(4).x,Jachten::JettyY(1),Jachten::JettyZ);
    case D::Duck: return Here(Jachten::StepX,Jachten::StepY+1.6,Jachten::JettyZ);
    case D::Lifeboat: return Here(RigX+Redding::HatchX-2.4,RigY+Redding::LieY,RigDeck+Redding::Platform);
    case D::Fire: for(const Spot3& Each:G.spots) if(!std::strcmp(Each.id,"kampvuur")) return Here(Each.x-1.6,Each.y,Each.z); return nullptr;
    case D::Sleep: case D::Pancake: return TEXT("Mijn huis"); case D::Gold: return TEXT("Goudstad"); case D::Volcano: return TEXT("Vulkaan"); case D::Chute: return TEXT("Vliegveld");
    case D::Swim: return TEXT("Strand"); case D::Space: return TEXT("Raketbasis"); default: return nullptr;
    }
}
}
