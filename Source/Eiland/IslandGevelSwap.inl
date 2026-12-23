// Which building stands where. The plan of the cities names old models of the library, and six or seven kinds of houses by the hundred; this says what stands there
// instead. After IslandGevelVorm.inl, in the game (IslandGevel.inl) and in the tests (Tests/Flank.cpp), so without anything of the engine.
// The old models are boxes beside these: whoever still asks for one gets a building with a face that fits on the same ground (front, depth), never the same one
// twice within sight when it can be helped. First match wins; the names are the beginning of what comes after "building/".
#include <algorithm>
#include <cmath>
#include <vector>
namespace gevel
{
struct FSwap { const TCHAR* Old; const TCHAR* New[9]; };
static const FSwap Swaps[]={
    {TEXT("house_cottage"),{TEXT("Berg4"),TEXT("Berg1"),TEXT("Berg7"),TEXT("Berg9"),TEXT("Berg13"),TEXT("Berg10"),TEXT("Klein1"),TEXT("Klein3")}},{TEXT("house_timber"),{TEXT("Berg13"),TEXT("Berg6"),TEXT("Kade3"),TEXT("Berg12"),TEXT("Berg8"),TEXT("Klein1"),TEXT("Klein3")}},
    {TEXT("house_terrace"),{TEXT("Berg3"),TEXT("Berg5"),TEXT("Gracht5"),TEXT("Gracht3")}},{TEXT("house_corner"),{TEXT("Berg3"),TEXT("Berg6")}},{TEXT("house_2032"),{TEXT("Berg1"),TEXT("Berg2"),TEXT("Klein2"),TEXT("Klein3"),TEXT("Berg7"),TEXT("Berg9")}},{TEXT("house_2005_detached"),{TEXT("Berg2"),TEXT("Berg4"),TEXT("Klein2"),TEXT("Klein1"),TEXT("Berg13"),TEXT("Berg9")}},
    {TEXT("farmhouse"),{TEXT("Huis9"),TEXT("Huis1"),TEXT("Berg3")}},{TEXT("smithy"),{TEXT("Berg3"),TEXT("Berg6")}},{TEXT("shop_a"),{TEXT("Berg6"),TEXT("Kade3")}},{TEXT("shop_b"),{TEXT("Berg3"),TEXT("Kade3")}},
    {TEXT("house_villa"),{TEXT("Huis4"),TEXT("Huis2"),TEXT("Huis1"),TEXT("Huis9")}},{TEXT("inn_a"),{TEXT("Huis2"),TEXT("Huis1"),TEXT("Huis4")}},
    {TEXT("house_1880"),{TEXT("Huis2"),TEXT("Huis10"),TEXT("Huis4"),TEXT("Heren2")}},{TEXT("house_1890"),{TEXT("Gracht3"),TEXT("Berg5"),TEXT("Gracht5"),TEXT("Gracht2"),TEXT("Gracht4")}},{TEXT("shop_1890_corner"),{TEXT("Hoek1"),TEXT("Hoek2"),TEXT("Punt120")}},
    {TEXT("shop_1890"),{TEXT("Gracht3"),TEXT("Gracht5"),TEXT("Berg5"),TEXT("Gracht2")}},{TEXT("house_1925"),{TEXT("Huis11"),TEXT("Huis5"),TEXT("Huis7")}},{TEXT("house_1930_semi"),{TEXT("Huis11"),TEXT("Huis7"),TEXT("Huis12")}},
    {TEXT("house_1930"),{TEXT("Huis4"),TEXT("Huis9"),TEXT("Huis1"),TEXT("Huis10")}},{TEXT("house_1975"),{TEXT("Huis12"),TEXT("Huis6"),TEXT("Huis9")}},{TEXT("house_1985"),{TEXT("Huis9"),TEXT("Huis6"),TEXT("Huis1"),TEXT("Huis7"),TEXT("Huis11"),TEXT("Huis3"),TEXT("Huis10")}},{TEXT("house_1995"),{TEXT("Huis6"),TEXT("Huis5"),TEXT("Huis12"),TEXT("Huis3"),TEXT("Huis11"),TEXT("Huis7"),TEXT("Huis2")}},
    {TEXT("house_2005"),{TEXT("Rijhuis"),TEXT("Rijhuis2"),TEXT("Rijhuis3"),TEXT("Rijhuis4")}},{TEXT("house_2012"),{TEXT("Huis3"),TEXT("Huis12"),TEXT("Huis5"),TEXT("Huis7"),TEXT("Huis11"),TEXT("Huis1"),TEXT("Huis10"),TEXT("Huis2")}},{TEXT("house_2040_detached"),{TEXT("Huis8"),TEXT("Huis6"),TEXT("Huis9"),TEXT("Huis5"),TEXT("Huis1"),TEXT("Huis10"),TEXT("Huis4")}},{TEXT("house_2040"),{TEXT("Rijhuis"),TEXT("Rijhuis2"),TEXT("Rijhuis3"),TEXT("Rijhuis4")}},{TEXT("house_1960"),{TEXT("Rijhuis"),TEXT("Rijhuis2"),TEXT("Rijhuis3"),TEXT("Rijhuis4")}},
    {TEXT("bank_"),{TEXT("Heren1"),TEXT("Heren2")}},{TEXT("post_"),{TEXT("Heren2"),TEXT("Heren1")}},{TEXT("library_19"),{TEXT("Bibliotheek")}},{TEXT("library_"),{TEXT("Rijhuis"),TEXT("Rijhuis2"),TEXT("Rijhuis3"),TEXT("Rijhuis4")}},{TEXT("cinema_"),{TEXT("Bioscoop")}},{TEXT("civic_1880"),{TEXT("Stadhuis")}},
    {TEXT("church_a"),{TEXT("Kerk")}},{TEXT("market_1880"),{TEXT("Markthal")}},{TEXT("school_"),{TEXT("School")}},{TEXT("hotel_"),{TEXT("Hotel")}},{TEXT("store_"),{TEXT("Warenhuis")}},{TEXT("pub_1935"),{TEXT("Rijhuis"),TEXT("Huis2")}},
    {TEXT("flats_1900"),{TEXT("Flatrond")}},{TEXT("flats_1935"),{TEXT("Flatrond")}},{TEXT("flats_2015"),{TEXT("Kleur"),TEXT("Taart"),TEXT("Golf"),TEXT("Robot")}},{TEXT("flats_2038"),{TEXT("Golf"),TEXT("Robot"),TEXT("Kleur"),TEXT("Taart")}},{TEXT("flats_1995"),{TEXT("Golf"),TEXT("Flatrond"),TEXT("Kleur"),TEXT("Taart"),TEXT("Robot")}},{TEXT("block_1965"),{TEXT("Golf"),TEXT("Kleur")}},
    {TEXT("flats_2000_infill"),{TEXT("Bocht"),TEXT("Punt120"),TEXT("Kaas"),TEXT("Blokken"),TEXT("Aqua")}},{TEXT("flats_2035_infill"),{TEXT("Bocht"),TEXT("Punt120"),TEXT("Kaas"),TEXT("Blokken"),TEXT("Aqua")}},{TEXT("flats_1960_slab"),{TEXT("Terrasblok"),TEXT("Twee"),TEXT("Golf")}},{TEXT("flats_"),{TEXT("Trap"),TEXT("Rijhuis"),TEXT("Bocht"),TEXT("Rijhuis2"),TEXT("Rijhuis3"),TEXT("Rijhuis4")}},
    {TEXT("building_2050_corner"),{TEXT("Balk1"),TEXT("Hoek2"),TEXT("Punt120"),TEXT("Balk2"),TEXT("Smal2")}},{TEXT("building_2050_terrace"),{TEXT("Klein4"),TEXT("Klein5"),TEXT("Bocht"),TEXT("Smal1")}},{TEXT("building_2050_infill"),{TEXT("Smal1"),TEXT("Smal2"),TEXT("Smal3"),TEXT("Smal4")}},{TEXT("building_2050"),{TEXT("Bocht"),TEXT("Punt120"),TEXT("Hoek1"),TEXT("Aqua"),TEXT("Kaas"),TEXT("Blokken")}},
    {TEXT("office_1968"),{TEXT("Deco"),TEXT("Potlood"),TEXT("Draai")}},{TEXT("office_1975"),{TEXT("Draai"),TEXT("Deco"),TEXT("Potlood")}},{TEXT("office_1962"),{TEXT("Golf"),TEXT("Kleur"),TEXT("Muziek")}},{TEXT("office_1970"),{TEXT("Kleur"),TEXT("Golf"),TEXT("Muziek")}},{TEXT("office_1998"),{TEXT("Kristal"),TEXT("Muziek")}},
    {TEXT("office_"),{TEXT("Vin"),TEXT("Stapel"),TEXT("Kristal"),TEXT("Kiezel"),TEXT("Muziek"),TEXT("Terras")}},{TEXT("tower_1965"),{TEXT("Deco"),TEXT("Terras"),TEXT("Draai")}},{TEXT("tower_1972"),{TEXT("Potlood"),TEXT("Draai"),TEXT("Tuin")}},
    {TEXT("tower_2015"),{TEXT("Bol"),TEXT("Kiezel"),TEXT("Zeil")}},{TEXT("tower_2042"),{TEXT("Naald"),TEXT("Zeil"),TEXT("Bol"),TEXT("Kiezel")}},{TEXT("tower_2045_white"),{TEXT("Zeil"),TEXT("Bol"),TEXT("Kiezel")}},
    {TEXT("tower_"),{TEXT("Terras"),TEXT("Draai"),TEXT("Tuin"),TEXT("Deco"),TEXT("Potlood"),TEXT("Raket"),TEXT("Slank"),TEXT("Regen")}},
    {TEXT("garage_"),{TEXT("Garage")}},{TEXT("unit_1965"),{TEXT("Loods")}},{TEXT("depot_road"),{TEXT("Garage")}},{TEXT("mall_"),{TEXT("Terrasblok"),TEXT("Poortflat")}},{TEXT("leisure_"),{TEXT("Terrasblok"),TEXT("Museum"),TEXT("Muziek")}},{TEXT("civic_1970"),{TEXT("Poortflat"),TEXT("Museum")}},
    {TEXT("block_2040"),{TEXT("Poortflat"),TEXT("Terrasblok"),TEXT("Twee")}},{TEXT("carpark_"),{TEXT("Twee"),TEXT("Terrasblok")}},{TEXT("data_"),{TEXT("Kristal"),TEXT("Museum"),TEXT("Loods")}},{TEXT("baths_"),{TEXT("Museum"),TEXT("Muziek")}},{TEXT("farm_2040"),{TEXT("Tuin"),TEXT("Slank")}}};
// The houses in a row: whoever would stand too near its double is a sister of the same width.
static const FSwap Kin[]={
    {TEXT("Berg1"),{TEXT("Berg1"),TEXT("Berg7"),TEXT("Gracht6"),TEXT("Berg4")}},{TEXT("Berg2"),{TEXT("Berg2"),TEXT("Berg9"),TEXT("Gracht4"),TEXT("Gracht1")}},{TEXT("Berg3"),{TEXT("Berg3"),TEXT("Berg8"),TEXT("Gracht5"),TEXT("Berg6"),TEXT("Gracht2")}},{TEXT("Berg4"),{TEXT("Berg4"),TEXT("Berg13")}},
    {TEXT("Berg5"),{TEXT("Berg5"),TEXT("Berg12"),TEXT("Gracht3")}},{TEXT("Berg6"),{TEXT("Berg6"),TEXT("Gracht2"),TEXT("Berg2"),TEXT("Gracht4")}},{TEXT("Stap1"),{TEXT("Stap1"),TEXT("Stap4")}},{TEXT("Stap2"),{TEXT("Stap2"),TEXT("Stap5")}},{TEXT("Rijhuis"),{TEXT("Rijhuis"),TEXT("Rijhuis2"),TEXT("Rijhuis3"),TEXT("Rijhuis4")}},{TEXT("Bocht"),{TEXT("Bocht"),TEXT("Aqua"),TEXT("Kaas"),TEXT("Blokken")}}};
#ifndef GEVEL_TAKEN
struct FTaken { const FShape* Shape; double X,Y; };
#endif
inline bool Begins(const TCHAR* Text,const TCHAR* With,bool bWhole) { for(;*With;Text++,With++) if(*Text!=*With) return false; return !bWhole || !*Text; }
// `Old`: the name in the plan, "building/..." or "gevel/...". Null: nothing of ours fits, or it is not ours to change. `Taken`: what stands already.
// `Behind`: how much room there is behind the lot before a path or a street begins.
inline const FShape* Pick(const TCHAR* Old,double Wide,double Deep_,double X,double Y,const std::vector<FTaken>& Taken,double Behind=99.)
{
    const bool bKin=Begins(Old,TEXT("gevel/"),false); if(!bKin && !Begins(Old,TEXT("building/"),false)) return nullptr;
    Old+=bKin?6:9;
    const FSwap* List=bKin?Kin:Swaps; const size_t Many=bKin?std::size(Kin):std::size(Swaps);
    for(size_t k=0;k<Many;k++) {
        if(!Begins(Old,List[k].Old,bKin)) continue;
        const FShape* Best=nullptr; double Most=-1.e9; int Nth=0;
        for(const TCHAR* Name:List[k].New) {
            if(!Name) break;
            const FShape* S=nullptr; for(const FShape& Each:Shapes) if(Begins(Each.Id,Name,true)) S=&Each;
            Nth++;
            // It may be a little broader than what it takes the place of; to the back there is mostly a garden.
            if(!S || S->Front>Wide+(bKin?.02:Wide<12.?.25:1.) || S->Deep>Deep_+std::max(.55,std::min(Behind,Wide<16.?3.6:1.8)) || (bKin && S->Front<Wide-.61)) continue;
            double Near=400.; for(const FTaken& T:Taken) if(T.Shape==S) Near=std::min(Near,std::hypot(T.X-X,T.Y-Y));
            const double Score=Near-(Wide-S->Front)*(Wide<12.?9.:3.)+double((int(std::abs(X*7.+Y*3.))+Nth*5)%11)*2.;
            if(Score>Most) { Most=Score; Best=S; }
        }
        return Best;
    }
    return nullptr;
}
}
