#pragma once
// Many rides wear the model of a vehicle mod. Everybody imports those for himself (Tools/Mods), so on most PCs a part of them is not there.
// Such a ride goes out in a body of our own: it keeps its name, its place in the saves and the way it drives, and has the measures of the body
// it borrows. It leaves the garage when its stand-in is there already under its own name. Where every model is there, nothing here does anything.
#include "IslandFittings.h"
#include "IslandSim.h"
#include <cstring>
#include <vector>

namespace island::standin
{
// like: one of the rides that always had a body of our own (BuildRig in IslandPlay.inl), or one of round six (IslandWagens.inl). stays: in the garage as well.
struct Row { const char *id,*like; bool stays; };
inline constexpr Row Rows[]={
    {"Sport","Sport",true},{"SportGT","Sport",true},{"Rio","Suv",true},{"Taxi","Suv",true},{"Suv","Suv",true},{"Van","Van",true},{"Bus","Bus",true},{"FireVan","Van",true},{"PoliceSuv","Suv",true},
    {"Plane","Plane",true},{"Liner","Liner",true},{"Chopper","Chopper",true},{"Balloon","Balloon",true},{"Boat","Boat",true},{"Yacht","Yacht",true},
    // The flying car, the ice cream van and the plane on floats do something of their own.
    {"Vliegauto","Sport",true},{"IJscowagen","Van",true},{"Watervliegtuig","Plane",true},{"Vuilniswagen","Roadtrain",true},
    {"Aventador","Sport",false},{"Chiron","Sport",false},{"LaFerrari","Sport",false},{"McLarenP1","Sport",false},{"Porsche911","Sport",false},{"HotRod","Zilverpijl",false},{"RedBullF1","Zilverpijl",false},
    {"Rally","Sport",false},{"Mini","Suv",false},{"Kever","Suv",false},{"GKlasse","Suv",false},{"Raptor","Suv",false},{"Politie","Suv",false},{"MonsterTruck","Buggy",false},{"Tractor","Buggy",false},
    {"Kart","Bed",false},{"Quad","Ballonquad",false},{"Crossmotor","Ballonquad",false},{"Ambulance","Van",false},{"Brandweer","Van",false},{"LadderTruck","Van",false},{"Scania","Roadtrain",false},
    {"Schoolbus","Bus",false},{"Borismaster","Bus",false},{"Ecureuil","Chopper",false},{"AW139","Chopper",false},{"Boeing747","Liner",false},{"Gulfstream","Liner",false},{"F16","Liner",false},
    {"Cessna172","Plane",false},{"Canadair","Plane",false},{"SeaRay","Yacht",false},{"Tecnomar","Boat",false},{"Waverunner","Boat",false},
};
inline const Row* Of(const char* id) { for(const Row& r:Rows) if(id && !std::strcmp(r.id,id)) return &r; return nullptr; }

// Where he stands in a stand-in that is open: ahead, right, up. The windows of all others are dark.
inline bool Stands(const Model& m,double* at) { if(std::strcmp(m.look,"Balloon")) return false; at[0]=-.05; at[1]=0.; at[2]=.65; at[3]=0.; return true; }

inline void Dress(std::vector<Model>& all)
{
    for(Model& m:all) {
        if(std::strcmp(m.look,"Mod") || FittingOf(m.body?m.body:m.id)) continue;       // a body of our own, or the model is here
        const Row* const r=Of(m.id);
        if(!r) continue;
        const Model* own=nullptr; for(const Model& each:all) if(!std::strcmp(each.id,r->like)) own=&each;
        if(!own) continue;
        const bool round6=!std::strcmp(own->look,"Wagen");
        m.length=own->length; m.width=own->width; m.wheelbase=own->wheelbase; m.track=own->track; m.wheel=own->wheel; m.rearWheel=own->rearWheel;
        m.thirdAxle=own->thirdAxle; for(int k=0;k<3;k++) { m.rotor[k]=own->rotor[k]; m.tail[k]=own->tail[k]; }
        m.beacon[2]=!std::strcmp(r->like,"Suv")?1.93:2.5;
        m.look=round6?"Wagen":r->like; m.body=round6?own->id:nullptr;
        if(!r->stays) m.garage=false;
    }
}
}
