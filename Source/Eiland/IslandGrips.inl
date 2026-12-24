// What he holds in every ride: see FGrasp in IslandZit.inl. Measured in the models (Tools/hero/rit/wiel.py, zit.py plan), at the size they have in the game.
static constexpr FGrasp Grasps[]={
    // Open, so he is seen from head to foot: his feet have a place too.

    {"Buggy",EGrasp::Wheel,.150f,-.360f,1.100f,.170f,27.f},      // IslandCockpit.inl
    {"Dinojeep",EGrasp::Wheel,.200f,-.400f,1.130f,.170f,27.f},

    // Boats

    {"Duikboot",EGrasp::Wheel,.800f,-.400f,.270f,.160f,35.6f},
    // Standing at the wheel of a ship
    {"Ferry",EGrasp::Wheel,7.470f,0.f,5.870f,.390f,0.f},
    {"Sail",EGrasp::Wheel,-3.050f,0.f,1.210f,.400f,0.f},
    // Two levers, or the two reins of the reindeer
    {"Graafmachine",EGrasp::Levers,.660f,-.790f,1.140f,.320f,0.f},
    {"Arrenslee",EGrasp::Levers,-2.960f,-.080f,1.330f,.130f,40.f},
    // Behind glass
    {"Hijskraan",EGrasp::Wheel,3.740f,-.560f,1.920f,.205f,-30.f},

    // In the air: the horns of a yoke, or a stick

    // the stick itself is at .72: he would leave his seat for it, and his head the roof
    // At the fair: the little car of the bumper cars, from where he sits in it (Park::Place, Tools/park/rides.py)
    {"Botsauto",EGrasp::Wheel,.455f,0.f,.325f,.155f,50.f},
#include "IslandWagensGrips.inl"
};
