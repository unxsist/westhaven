// The gulls on his beach, his jetty and the quays. They stand about, peck, and look at him; when he or his dog runs at them, or
// anything drives up, they all go up at once, circle over the spot and come down again a bit further on. Nobody ever touches one.
// No engine types: Tests/Herd.cpp plays with them. One flock is enough: it is wherever he is.
#pragma once
#include <array>
#include <vector>

namespace island
{
class Game;
class Gulls
{
public:
    static constexpr int Count=13, Bones=8, Places=9;       // the order of the bones is that of Tools/pet/gull.py
    enum class Mode : unsigned char { Stand, Rise, Circle, Land };
    struct Gull {
        double x=0.,y=0.,z=0.,yaw=0.,vx=0.,vy=0.,vz=0.,bank=0.,pitch=0.;
        double luck=0.,time=0.,fold=0.,beat=0.,wing=0.,peck=0.,nod=0.,look=0.,step=0.,hop=0.,wait=0.; // fold 0 is wings closed
        int spot=-1; Mode mode=Mode::Stand;
    };
    std::array<Gull,Count> all;
    int place=-1;                    // which of the places they are at now, or none
    bool on=false;                   // Settle() was called: there are gulls in this world
    int rose=0;                      // times that they went up together, for their cry
    double middleX=0.,middleY=0.,middleZ=0.;
    void Settle(const Game& g);      // looks for the spots where one can stand; once, at the start
    void Step(const Game& g,double dt);
    void Bend(int i,float* out) const;   // Bones times three rows of four: how every bone is turned
    int Close(double x,double y,double z,double within) const;   // one that stands near there, or -1
    int Spots(int which) const { return int(spots[size_t(which)].size()); }
private:
    struct Spot { double x,y,z; };
    std::array<std::vector<Spot>,Places> spots;
    unsigned seed=19u;
    double Rand();
    int Free(int which,double x,double y,double near,const double* hazard,int hazards) const;
    void Arrive(int which);
};
}
