// The regions of the island by ear: see IslandStreken.h.
#include "IslandStreken.h"
#include "IslandGehoor.h"
#include "IslandAtlas.h"
#include "IslandSites.h"
#include <algorithm>
#include <string_view>
#include <vector>
#if __has_include("IslandZuidHart.h")
#include "IslandZuidHart.h"
#endif

namespace gehoor
{
// So many metres from a place that has a name on the map, wherever that place lies. Without it: nowhere, and nobody hears it.
static Region Beside(const char* place,double dx,double dy,Region r)
{
    for(const auto& s:island::Atlas::Spots()) if(std::string_view(s.name)==place) { r.x=s.x+dx; r.y=s.y+dy; return r; }
    r.x=r.y=1.e9; return r;
}
// In the middle of the rocks that stand in the sea, where the south has put them.
static Region Rocky(Region r)
{
#if __has_include("IslandZuidHart.h")
    std::vector<double> x,y; for(const auto& w:island::zuid::Wonders()) if(std::string_view(w.name).find("karst")!=std::string_view::npos) { x.push_back(w.x); y.push_back(w.y); }
    if(x.size()>4) { std::sort(x.begin(),x.end()); std::sort(y.begin(),y.end()); r.x=x[x.size()/2]; r.y=y[y.size()/2]; }
#endif
    return r;
}
const std::vector<Region>& Regions()
{
    using W=When;
    static const std::vector<Region> all=[] {
        std::vector<Region> r{
        {"vliegveld",island::at::VX(140.),island::at::VY(0.),400.,130.,bed_vliegveld,.32,W::Always,{{vlag,13.,.34,15.,50.,8.,W::Windy},{ontluchting,58.,.2,90.,200.,2.,W::Day}},.5},
        {"containerhaven",1450.,-430.,0.,200.,-1,0.,W::Always,{{container,15.,.5,50.,150.,4.,W::Always},{kraan,21.,.36,40.,130.,20.,W::Always},{staal_kreun,44.,.26,40.,120.,6.,W::Always}}},
        {"jachthaven",1363.,273.,0.,140.,bed_jachthaven,.36,W::Always,{{mast,7.,.38,8.,40.,6.,W::Windy},{houtkraak,17.,.3,6.,26.,0.,W::Always}}},
        {"goudstad",1600.,-1700.,0.,150.,bed_goud,.34,W::Always,{{uithangbord,13.,.36,8.,34.,4.,W::Windy},{houweel,17.,.42,50.,130.,3.,W::Day},{horse_whinny,52.,.3,40.,110.,1.,W::Day},{raaf,40.,.32,40.,110.,16.,W::Day},{houtkraak,21.,.3,6.,24.,2.,W::Always},{krekel,5.,.26,5.,18.,0.,W::Night}},.55},
        {"winterdorp",-520.,-1930.,0.,155.,bed_winterdorp,.42,W::Always,{{schaats,8.,.4,14.,60.,0.,W::Day},{schaats,13.,.36,14.,60.,0.,W::Evening},{hak,24.,.42,40.,110.,0.,W::Day},{sleigh_bells,38.,.2,50.,130.,0.,W::Always},{sneeuw_val,24.,.4,8.,34.,4.,W::Winter},{klok_ver,29.,.34,50.,130.,14.,W::Night},{hond_ver,23.,.3,50.,140.,0.,W::Night},{uil,27.,.34,40.,110.,10.,W::Night}},.55},
        {"dorp",3040.,-300.,0.,190.,bed_dorp,.32,W::Always,{{kip,14.,.34,14.,60.,0.,W::Day},{maaier,64.,.3,70.,160.,0.,W::Summer},{fietsbel,30.,.3,14.,60.,0.,W::Day},{hak,52.,.34,50.,130.,0.,W::Day},{windgong,30.,.26,10.,40.,2.,W::Windy},{hond_ver,38.,.32,40.,120.,0.,W::Always},{krekel,5.,.26,5.,18.,0.,W::Night},{kat_ver,40.,.26,14.,50.,0.,W::Night}},.45},
        {"boerderij",-1150.,-470.,0.,200.,-1,0.,W::Always,{{kip,11.,.38,10.,50.,0.,W::Day},{koebel,16.,.34,30.,120.,0.,W::Day},{maaier,80.,.26,90.,190.,0.,W::Summer},{houtkraak,26.,.3,8.,30.,2.,W::Always}}},
        {"raketbasis",3500.,20.,0.,300.,bed_basis,.32,W::Always,{{ontluchting,24.,.46,50.,190.,12.,W::Always},{staal_kreun,50.,.24,40.,140.,20.,W::Always}}},
        {"booreiland",-4150.,-900.,0.,120.,bed_boor,.5,W::Always,{{staal_kreun,15.,.42,15.,60.,-6.,W::Always},{container,34.,.32,20.,60.,2.,W::Day},{misthoorn,70.,.3,10.,40.,10.,W::Fog}}},
        {"schateiland",-80.,3380.,0.,230.,bed_palm,.34,W::Always,{{parrot,17.,.34,20.,80.,8.,W::Day},{houtkraak,24.,.32,10.,50.,2.,W::Always},{oervogel,48.,.26,60.,150.,9.,W::Day}}},
        {"dinoeiland",-960.,3225.,0.,430.,bed_oerwoud,.4,W::Always,{{dino_ver,22.,.5,120.,320.,4.,W::Always},{oervogel,13.,.4,40.,140.,12.,W::Day},{dino_chirp,20.,.24,50.,140.,2.,W::Day},{kikker,9.,.3,8.,36.,0.,W::Night}}},
        {"vulkaanstrand",2935.,2300.,0.,150.,bed_palm,.28,W::Always,{{parrot,30.,.28,30.,90.,8.,W::Day}}},
        {"racebaan",-3120.,-100.,200.,330.,bed_paddock,.3,W::Day,{{moer,13.,.4,20.,80.,1.,W::Day},{race_ver,14.,.46,90.,260.,0.,W::Day}}},
        {"kartbaan",-3050.,2450.,130.,190.,bed_kart,.34,W::Day,{{kart_ver,11.,.42,40.,130.,0.,W::Day},{moer,34.,.28,20.,70.,1.,W::Day}}},
        {"schip",-250.,712.,0.,190.,bed_zwembad,.32,W::Summer,{{hoorn_ver,75.,.36,60.,120.,20.,W::Day},{vlag,12.,.3,20.,60.,14.,W::Windy}}},
        {"vuurtoren",-240.,383.,0.,620.,-1,0.,W::Always,{{misthoorn,23.,.62,0.,0.,16.,W::Fog}}},
        {"kasteel",1200.,2400.,0.,165.,bed_kasteel,.36,W::Always,{{raaf,15.,.42,25.,90.,26.,W::Day},{uil,24.,.4,30.,90.,16.,W::Night},{vlag,9.,.34,15.,50.,18.,W::Windy},{houtkraak,34.,.3,10.,40.,2.,W::Always}}},
        {"mijn huis",-715.,520.,0.,75.,bed_tuin,.3,W::Day,{{windgong,17.,.34,6.,22.,3.,W::Windy},{merel,14.,.34,10.,40.,5.,W::Day},{nachtegaal,24.,.34,24.,60.,5.,W::Night}}},
        {"oude stadje",-1060.,335.,0.,180.,bed_winkelstraat,.3,W::Day,{{winkelbel,19.,.3,8.,34.,1.,W::Day},{duif,12.,.34,8.,40.,8.,W::Day},{uithangbord,34.,.24,8.,30.,4.,W::Windy},{uithangbord,21.,.24,8.,30.,4.,W::Night},{kat_ver,26.,.3,10.,40.,0.,W::Night},{klok_ver,47.,.34,60.,160.,20.,W::Night}}},
        };
        for(Region& one:r) { const Point to=Moved(one.x,one.y); one.x=to.x; one.y=to.y; }
        // The places that only the archipelago has, where they lie there.
        if(Archipelago) r.insert(r.end(),{
        {"blokkeneiland",1150.,1112.,0.,150.,bed_tuin,.3,W::Always,{{merel,15.,.3,14.,60.,8.,W::Day},{parrot,34.,.24,30.,90.,8.,W::Day},{windgong,30.,.26,10.,40.,6.,W::Windy},{kikker,14.,.26,10.,44.,0.,W::Night}}},      // IslandBlok.h
        {"wad",-2300.,-1050.,260.,430.,bed_wad,.44,W::Always,{{scholekster,15.,.4,50.,170.,6.,W::Day},{wulp,27.,.4,80.,260.,6.,W::Always},{modderbel,6.,.3,2.,9.,0.,W::Always},{gans,60.,.34,120.,300.,40.,W::Day},{meeuw,17.,.34,40.,120.,12.,W::Day}}},
        {"pakijs",0.,-4750.,6300.,900.,bed_pakijs,.42,W::Always,{{ijs_zing,29.,.4,60.,240.,0.,W::Always},{ijs_dreun,47.,.4,150.,420.,0.,W::Always},{ijs_dreun,19.,.4,120.,380.,0.,W::Night}},.5},
        Beside("Pinguineiland",-230.,-372.,{"pinguins",0.,0.,260.,330.,-1,0.,W::Always,{{pinguin,8.,.42,20.,90.,0.,W::Day},{pinguin,26.,.34,40.,120.,0.,W::Night},{zeehond,24.,.38,40.,120.,0.,W::Always}}}),
        Beside("Gletsjerhaven",-404.,56.,{"gletsjer",0.,0.,90.,480.,-1,0.,W::Always,{{ijs_dreun,23.,.48,120.,380.,10.,W::Always},{ijs_zing,31.,.36,60.,180.,0.,W::Always},{druppel,2.2,.36,3.,14.,2.,W::Day}}}),
        Beside("Papegaaiduikereiland",-454.,336.,{"papegaaiduikers",0.,0.,60.,430.,bed_kolonie,.4,W::Day,{{papegaaiduiker,7.,.44,6.,40.,2.,W::Day},{papegaaiduiker,21.,.36,12.,50.,2.,W::Night},{meeuw_klif,15.,.36,30.,90.,24.,W::Day},{zeehond,37.,.32,60.,160.,0.,W::Always}}}),
        Beside("Stenen Woud",-223.,373.,{"stenen woud",0.,0.,60.,480.,bed_fluitrots,.42,W::Always,{{canyonvogel,21.,.38,50.,170.,18.,W::Day},{steentje,19.,.34,8.,30.,5.,W::Always},{raaf,37.,.34,40.,140.,24.,W::Day}}}),
        Rocky({"duizend rotsen",-2350.,2560.,260.,620.,-1,0.,W::Always,{{zwaluw,15.,.34,15.,60.,24.,W::Day},{golf_rots,9.,.4,30.,90.,0.,W::Always},{druppel,3.4,.32,6.,30.,5.,W::Always},{gibbon,58.,.34,160.,420.,20.,W::Day}}}),
        Beside("Goudstad",344.,-419.,{"zoutmeer",0.,0.,60.,330.,-1,0.,W::Always,{{lava_tik,7.,.3,3.,14.,0.,W::Always},{steentje,31.,.26,8.,30.,0.,W::Always}}}),
        Beside("Atol",126.,-564.,{"atol",0.,0.,300.,620.,bed_atol,.46,W::Always,{{meeuw,26.,.32,40.,130.,14.,W::Day},{golf_rots,11.,.3,120.,300.,0.,W::Always}}}),
        Beside("Palmenring",213.,313.,{"palmenring",0.,0.,120.,480.,bed_atol,.16,W::Always,{{parrot,16.,.34,20.,70.,8.,W::Day},{kokosnoot,24.,.4,8.,40.,0.,W::Always}}}),
        Beside("Zuidmeer",565.,685.,{"lagune",0.,0.,260.,560.,bed_atol,.32,W::Always,{{houtkraak,33.,.26,8.,30.,0.,W::Always}}}),
        });
        return r;
    }();
    return all;
}

const std::vector<Nature>& Natures()
{
    using W=When;
    static const std::vector<Nature> all={
        /* sea     */ {-1,-1,0.,0.,.4,{}},
        /* meadow  */ {-1,-1,0.,0.,1.,{}},
        /* wood    */ {-1,-1,0.,0.,1.,{}},
        /* pine    */ {-1,-1,0.,0.,.6,{{raaf,41.,.32,60.,180.,24.,W::Day},{tak,24.,.34,8.,30.,3.,W::Always}}},
        /* snow    */ {bed_sneeuw,bed_sneeuw_nacht,.44,.44,.05,{{sneeuw_val,29.,.34,8.,30.,3.,W::Always},{raaf,63.,.28,90.,240.,40.,W::Day},{uil,58.,.28,110.,280.,16.,W::Night}}},
        /* desert  */ {-1,-1,0.,0.,0.,{{canyonvogel,18.,.42,40.,160.,14.,W::Day},{steentje,20.,.38,8.,40.,6.,W::Always},{roofvogel,41.,.36,80.,200.,60.,W::Day},{krekel,5.,.28,4.,16.,0.,W::Night}}},
        /* jungle  */ {bed_oerwoud,bed_jungle_nacht,.4,.4,0.,{{oerwoudvogel,10.,.42,14.,70.,14.,W::Day},{gibbon,43.,.42,120.,380.,24.,W::Day},{parrot,24.,.34,20.,80.,14.,W::Day},{kikker_groot,8.,.36,6.,34.,0.,W::Night},{druppel,3.2,.32,3.,14.,5.,W::Always},{tak,27.,.34,8.,30.,4.,W::Always}}},
        /* swamp   */ {bed_moeras,bed_kikkers,.42,.4,.1,{{kikker_groot,19.,.34,8.,40.,0.,W::Day},{kikker_groot,7.,.36,6.,40.,0.,W::Night},{eend,23.,.34,14.,60.,0.,W::Day},{modderbel,9.,.34,3.,12.,0.,W::Always},{gans,71.,.32,120.,300.,50.,W::Day}}},
        /* lava    */ {bed_lavaveld,bed_lavaveld_nacht,.4,.44,0.,{{lava_tik,5.,.36,2.,12.,0.,W::Always},{steentje,14.,.38,8.,40.,6.,W::Always}}},
        /* heath   */ {bed_heide,bed_heide_nacht,.36,.4,.3,{{nachtzwaluw,19.,.36,40.,150.,3.,W::Night},{wulp,31.,.36,90.,260.,14.,W::Day},{leeuwerik,17.,.32,30.,90.,30.,W::Day},{schaap_ver,38.,.34,50.,150.,0.,W::Day},{ritsel,11.,.32,3.,12.,0.,W::Always}}},
        /* flowers */ {bed_bloesem,-1,.4,0.,.8,{{bij,7.,.34,2.,7.,1.,W::Summer}}},
        /* town    */ {-1,-1,0.,0.,1.,{}},
        /* savanna */ {bed_savanne,bed_savanne_nacht,.4,.38,.1,{{parelhoen,22.,.38,30.,110.,0.,W::Day},{roofvogel,46.,.34,80.,200.,60.,W::Day},{krekel,4.,.28,4.,18.,0.,W::Night},{ritsel,9.,.34,3.,14.,0.,W::Always},{oervogel,57.,.26,90.,240.,14.,W::Evening}}},
        /* giants  */ {bed_reuzen,bed_reuzen_nacht,.42,.44,.15,{{reus_kraak,25.,.46,15.,60.,30.,W::Always},{druppel,4.2,.36,3.,16.,8.,W::Always},{raaf,37.,.36,50.,160.,50.,W::Day},{specht,31.,.36,60.,160.,30.,W::Day},{uil,19.,.42,40.,140.,24.,W::Night},{roodborst,21.,.34,10.,40.,4.,W::Day}}},
        /* palms   */ {bed_palm,bed_palm_nacht,.36,.38,.05,{{kokosnoot,37.,.36,6.,30.,0.,W::Always},{parrot,33.,.3,30.,110.,12.,W::Day},{ritsel,14.,.3,3.,12.,0.,W::Always}}},
        /* tundra  */ {bed_toendra,bed_toendra_nacht,.36,.44,.05,{{uil,43.,.3,90.,260.,14.,W::Night},{marmot,21.,.4,40.,150.,4.,W::Day},{raaf,43.,.34,60.,200.,40.,W::Day},{steentje,24.,.34,8.,30.,4.,W::Always}}},
        /* steppe  */ {bed_steppe,bed_steppe_nacht,.38,.38,.3,{{leeuwerik,14.,.34,30.,100.,34.,W::Day},{marmot,44.,.32,60.,180.,2.,W::Day},{roofvogel,38.,.36,80.,200.,60.,W::Day},{krekel,5.,.26,4.,18.,0.,W::Night}}},
    };
    return all;
}
}
