#pragma once
// The shoals of the warm reef and the white lagoon (natuur-zuid). No engine types: Tests/Vissen.cpp drives them too; IslandZuid.cpp draws them.
// Gold fish hang over a coral head by the dozen, blue ones go past in a long stream, yellow ones potter about in twos, silver ones turn as one slow ring that he can float in the middle
// of, striped ones come to have a look at him when he keeps still, and parrot fish nibble at the coral. Whoever swims into a shoal sees it open before him and close again behind him.
// Nobody is touched, nobody is caught, and nothing here has teeth.
#include "IslandZuidHart.h"
#include <array>
#include <span>
#include <unordered_map>
#include <vector>
namespace island::zuid
{
enum class Fin : uint8_t { Gold, Blue, Yellow, Silver, Striped, Parrot, Sorts };
class Shoals
{
public:
    static constexpr int Groups=9,Crowd=60,Most=340; static constexpr double Cell=34.,Come=46.,Go=56.;
    struct Swimmer { double x=0.,y=0.,z=0.,vx=0.,vy=0.,vz=0.,yaw=0.,pitch=0.,beat=0.,fright=0.,size=1.; };
    // Where a shoal lives: found once, the same every time.
    struct Home { bool good=false; Fin sort=Fin::Gold; double x=0.,y=0.,z=0.,deep=0.; uint32_t seed=0; };
    struct Shoal
    {
        bool on=false,goes=false,fresh=true; Home home; int n=0,known=0; double t=0.,grow=0.,mx=0.,my=0.,mz=0.,shy=0.; std::array<float,19*19> floor{}; std::array<Swimmer,Crowd> fish;
        double Floor(double x,double y) const;                    // how high the coral comes there, from a net of a metre and a half
    };
    std::array<Shoal,Groups> all;
    struct Burst { double x,y,z,much; bool nibble; }; std::vector<Burst> bursts;      // for the ears: a shoal that opens, a beak on the coral
    // here: does the reef count at all where he is; x, y, z: the eye that looks.
    void Step(double dt,const Sky& sky,std::span<const Hand> hands,double x,double y,double z,bool here);
    int Count() const { int n=0; for(const Shoal& s:all) if(s.on) n+=s.n; return n; }
    static int Many(Fin sort); static double Size(Fin sort);
    static Home Find(int cx,int cy);
private:
    std::unordered_map<int64_t,Home> homes; int look=0; double still=0.,nibble=0.;
    bool Learn(Shoal& s); void Swim(Shoal& s,double dt,const Sky& sky,std::span<const Hand> hands);
};
}
