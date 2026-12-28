#include "IslandStory.h"
#include "IslandCityPlan.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <sstream>

namespace island
{
using std::abs;
using std::clamp;
using std::max;
using std::min;
namespace
{
constexpr uint32_t After(std::initializer_list<int> list) { uint32_t out=0; for(int i:list) out|=1u<<i; return out; }
constexpr double WreckX=at::WrakX, WreckY=at::WrakY;
}

const Friend& FriendOf(Who who)
{
    static const Friend friends[int(Who::Count)]={
        {"","",0.,0.,0.},
        {"Opa Kees","vuurtorenwachter",-222.,386.,-.6},
        {"Snelle Noor","autocoureur",at::racebaan.X(-2796.),at::racebaan.Y(276.),-1.2},
        {"Piloot Pim","vlieger",at::VX(-196.),at::VY(-14.),.4},
        {"Fenna","brandweervrouw",StationX+12.,StationY+9.,1.3},
        {"Professor Pluis","raketbouwer",RocketX-152.,RocketY+22.,2.4},
        {"Rikkie Raket","snelste van het eiland",at::PX(-1342.),at::PY(14.),-.4},
        {"Sanne","duiker",PierX+2.2,166.,2.6},
        {"Flip","dolfijn",PierX+24.,230.,1.5}};
    return friends[int(who)];
}

const char* ChapterName(int chapter)
{
    static const char* names[]={"De Gouden Ster","Racen","Vliegen","Helpen","Onder water","Naar de ruimte"};
    return chapter<0?"Klusjes":names[clamp(chapter,0,5)];
}

const std::vector<Quest>& Quests()
{
    const double kx=FriendOf(Who::Kees).x,ky=FriendOf(Who::Kees).y,nx=FriendOf(Who::Noor).x,ny=FriendOf(Who::Noor).y;
    const double px=FriendOf(Who::Pim).x,py=FriendOf(Who::Pim).y,fx=FriendOf(Who::Fenna).x,fy=FriendOf(Who::Fenna).y;
    const double lx=FriendOf(Who::Pluis).x,ly=FriendOf(Who::Pluis).y,rx=FriendOf(Who::Rikkie).x,ry=FriendOf(Who::Rikkie).y;
    const double sx=FriendOf(Who::Sanne).x,sy=FriendOf(Who::Sanne).y;
    using D=Do; using W=Who;
    constexpr int Car=int(Kind::Car), Plane=int(Kind::Plane), Heli=int(Kind::Heli), Boat=int(Kind::Boat);
    constexpr int Track=int(Arena::Grand), Karts=int(Arena::Oval), Bay=int(Arena::Bay), Sky=int(Arena::Sky);
    static const std::vector<Quest> list={
        // ---- 1. The Golden Star
        {"welkom","Welkom in Westhaven",0,W::Kees,100,false,0u,
            "Mooi huis, he? Je mag er altijd komen. Ga nu maar naar Sanne, op de steiger. Zij heeft iets zien glinsteren in het water.",{
            {D::Reach,W::Kees,"Ahoi! Ik ben opa Kees, van de vuurtoren. Wat fijn dat je er bent! Ik heb jouw hulp nodig. Volg de gele pijlen, dan vind je mij.","Rijd naar de vuurtoren",kx,ky,16.},
            {D::Talk,W::Kees,"Daar ben je! Kijk eens omhoog. Vroeger scheen hier de Gouden Ster. Maar in een grote storm brak hij in zes stukken.","Praat met opa Kees",kx,ky},
            {D::Talk,W::Kees,"Zonder de ster vinden de boten de haven niet meer. Wil jij de zes stukken zoeken? Dan word jij de held van Westhaven!","Praat met opa Kees",kx,ky},
            {D::Reach,W::Kees,"En ik heb nog een verrassing! Zie je dat grote witte huis aan de baai? Dat is van jou! Ga maar gauw kijken.","Ga naar jouw huis",HomeX-40.,HomeY,20.},
            {D::Reach,W::None,"Dit is jouw huis! Loop maar naar binnen, de deur gaat vanzelf open.","Ga naar binnen",HomeX-4.,HomeY,6.}}},
        {"zwemmen","Leren zwemmen",0,W::Sanne,150,true,After({0}),
            "Een stuk van de Gouden Ster! Wat goed van jou. Nu nog vijf stukken!",{
            {D::Talk,W::Sanne,"Hoi! Ik ben Sanne, de duiker. Zullen we gaan zwemmen? Spring maar van de steiger af!","Praat met Sanne",sx,sy},
            {D::Swim,W::None,"","Spring in het water",PierX,190.,14.},
            {D::Rings,W::Sanne,"Super! Zwem nu door de gele ringen.","Zwem door de ringen",0.,0.,3.6,1,0,nullptr,{{PierX,199.,0.},{PierX+17.,211.,0.},{PierX-1.,223.,0.},{PierX-18.,209.,0.}}},
            {D::Dive,W::Sanne,"Kijk, daar beneden glinstert iets! Duik naar de bodem, naar de schatkist.","Duik naar de schatkist",PierX-22.,204.,3.2}}},
        // ---- 2. Racing
        {"racebaan","Op de racebaan",1,W::Noor,150,false,After({1}),
            "Wauw, jij kunt sturen! Jij hoort bij mijn team. Hier is je eigen racepak.",{
            {D::Talk,W::Noor,"Hoi, ik ben Snelle Noor! Dit is mijn racebaan. Zin om te racen? Stap maar in mijn raceauto!","Praat met Snelle Noor",nx,ny},
            {D::Race,W::Noor,"Wacht op het groene licht, en dan gas geven!","Rijd een race",nx,ny,20.,Track,1}}},
        {"sprong","Rikkie daagt je uit",1,W::Rikkie,150,false,After({1}),
            "Poeh, niet slecht! Maar in een echte race win ik van jou. Tot op de racebaan!",{
            {D::Talk,W::Rikkie,"Ha! Ik ben Rikkie Raket, de snelste van het hele eiland. Durf jij over de schans?","Praat met Rikkie",rx,ry},
            {D::Board,W::None,"","Stap in een auto",0.,0.,9.,Car},
            {D::Leap,W::Rikkie,"Rijd heel hard op de schans af, en vliegen maar!","Spring over de schans",at::PX(-1300.),at::PY(62.),12.,22},
            {D::Smash,W::Rikkie,"Oke, dat was cool. Maar durf je dit ook? Rijd alles omver op het boemterrein!","Rijd tien dingen omver",BoomX,BoomY,60.,10}}},
        {"beker","De Grote Prijs",1,W::Noor,250,true,After({2,3}),
            "Jij reed geweldig! En kijk eens wat er in mijn beker zat: een stuk van de Gouden Ster. Die is voor jou. Vrienden?",{
            {D::Talk,W::Noor,"Vandaag is de Grote Prijs! Iedereen doet mee, en Rikkie ook. Ben je er klaar voor?","Praat met Snelle Noor",nx,ny},
            {D::Race,W::Rikkie,"Je haalt mij nooit in!","Rijd de Grote Prijs",nx,ny,20.,Track,2}}},
        // ---- 3. Flying
        {"vliegles","Vliegles",2,W::Pim,150,false,After({1}),
            "Wat een mooie landing! Nu ben je een echte piloot. Deze jas is voor jou.",{
            {D::Talk,W::Pim,"Goedemorgen! Ik ben piloot Pim. Wil jij leren vliegen? Dat kan best, het is heel makkelijk.","Praat met piloot Pim",px,py},
            {D::Board,W::Pim,"Stap maar in het vliegtuig.","Stap in het vliegtuig",0.,0.,9.,Plane},
            {D::Rings,W::Pim,"Gas geven, en daar ga je al! Vlieg door de gele ringen.","Vlieg door de ringen",0.,0.,17.,0,0,nullptr,
                {{at::VX(260.),at::VY(0.),42.},{at::VX(470.),at::VY(24.),62.},{at::VX(690.),at::VY(150.),78.},{at::VX(730.),at::VY(380.),92.},{at::VX(540.),at::VY(560.),104.},{at::VX(250.),at::VY(560.),104.},{at::VX(0.),at::VY(420.),92.},{at::VX(-130.),at::VY(180.),76.}}},
            {D::Reach,W::Pim,"Heel goed! Land nu weer op de landingsbaan. Rem maar, dan zakt het vliegtuig vanzelf.","Land op de landingsbaan",at::VX(240.),at::VY(0.),330.,1}}},
        {"parachute","Springen maar!",2,W::Pim,150,false,After({5}),
            "Precies in het midden! Wat een held ben jij.",{
            {D::Talk,W::Pim,"Nu gaan we iets spannends doen. We springen uit het vliegtuig, met een parachute!","Praat met piloot Pim",px,py},
            {D::Climb,W::Pim,"Vlieg eerst maar hoog de lucht in.","Vlieg hoog de lucht in",at::VX(420.),at::VY(0.),400.,130},
            {D::Drop,W::Pim,"Dat is hoog genoeg! Vlieg naar het stadion, spring eruit, en land op het voetbalveld.","Land op het voetbalveld",PitchX,PitchY,62.}}},
        {"bergtop","De hoogste berg",2,W::Pim,200,true,After({6}),
            "Het stuk van de berg! De ster wordt steeds mooier. Goed gevlogen!",{
            {D::Talk,W::Pim,"Boven op de hoogste berg glinstert iets goudkleurigs. Daar kun je alleen met een helikopter komen!","Praat met piloot Pim",px,py},
            {D::Board,W::None,"","Stap in een helikopter",0.,0.,9.,Heli},
            {D::Reach,W::Pim,"Vlieg naar de top van de berg, en land daar heel rustig.","Land op de bergtop",SummitX,SummitY,46.,1},
            {D::Gather,W::None,"","Pak het stuk van de ster",0.,0.,3.4,0,0,nullptr,{{SummitX-14.,SummitY+17.,SummitTop}}}}},
        // ---- 4. Helping
        {"brandweer","Brand!",3,W::Fenna,150,false,After({1}),
            "Het vuur is uit! Jij bent een echte brandweerheld. Dit pak heb je verdiend.",{
            {D::Talk,W::Fenna,"Hallo, ik ben Fenna van de brandweer. Wij kunnen jouw hulp heel goed gebruiken!","Praat met Fenna",fx,fy},
            {D::Board,W::Fenna,"Snel, stap in de brandweerauto!","Stap in de brandweerauto",0.,0.,9.,Car,0,"Brandweer"},
            {D::Rescue,W::None,"","Blus de brand",0.,0.,9.,int(Service::Fire),1}}},
        {"helpen","Iedereen helpen",3,W::Fenna,250,true,After({8}),
            "Wat heb jij veel mensen geholpen! Dit vond ik vanochtend in de kazerne. Is dat geen stuk van jouw ster?",{
            {D::Talk,W::Fenna,"De dokter en de politie hebben het ook druk. Help jij ze allebei een keer?","Praat met Fenna",fx,fy},
            {D::Board,W::None,"","Stap in de ziekenwagen",0.,0.,9.,Car,0,"Ambulance"},
            {D::Rescue,W::None,"","Help de dokter",0.,0.,9.,int(Service::Medic),1},
            {D::Board,W::Fenna,"Goed zo! En nu nog de politie.","Stap in de politieauto",0.,0.,9.,Car,0,"Politie"},
            {D::Rescue,W::None,"","Help de politie",0.,0.,9.,int(Service::Police),1}}},
        // ---- 5. Under water
        {"flip","Flip de dolfijn",4,W::Sanne,200,false,After({1}),
            "Een oude schatkaart! Volgens mij wijst die naar het schateiland.",{
            {D::Talk,W::Sanne,"Dit is Flip, mijn vriend de dolfijn. Hij wil je iets laten zien. Pak een boot, en vaar achter hem aan!","Praat met Sanne",sx,sy},
            {D::Board,W::None,"","Stap in een boot",0.,0.,9.,Boat},
            {D::Follow,W::None,"","Volg Flip de dolfijn",0.,0.,60.,0,0,nullptr,{{PierX+24.,260.,0.},{PierX+30.,520.,0.},{-372.,800.,0.},{-420.,1060.,0.},{-410.,1250.,0.},{WreckX,WreckY,0.}}},
            {D::Dive,W::Sanne,"Hier ligt een oud schip op de bodem! Spring in het water, en duik naar de schatkist.","Duik naar het oude schip",WreckX+7.,WreckY+5.,3.4}}},
        {"botenrace","De botenrace",4,W::Sanne,150,false,After({10}),
            "Wat ging jij snel over het water! Hier is een echte kapiteinspet.",{
            {D::Talk,W::Sanne,"Er is vandaag een botenrace in de baai. Doe je mee?","Praat met Sanne",sx,sy},
            {D::Race,W::Rikkie,"Op het water ben ik ook de snelste!","Vaar een race",sx,sy,20.,Bay,1}}},
        {"schateiland","Het schateiland",4,W::Sanne,250,true,After({10}),
            "Gevonden! De schat was een stuk van de Gouden Ster. Wat een avontuur!",{
            {D::Talk,W::Sanne,"De schatkaart wijst naar een eiland, heel ver weg in zee. Daar staat een groot kruis op de grond. Ga je mee?","Praat met Sanne",sx,sy},
            {D::Reach,W::Sanne,"Vaar of vlieg naar het schateiland.","Ga naar het schateiland",TreasureX,TreasureY-150.,70.},
            {D::Gather,W::Sanne,"Zoek de vijf gouden munten op het strand.","Zoek vijf gouden munten",0.,0.,4.,0,0,nullptr,
                {{TreasureX-70.,TreasureY-66.,0.},{TreasureX+58.,TreasureY-78.,0.},{TreasureX+104.,TreasureY+8.,0.},{TreasureX+30.,TreasureY+82.,0.},{TreasureX-92.,TreasureY+30.,0.}}},
            {D::Gather,W::Sanne,"En nu naar het kruis, boven op de heuvel!","Graaf bij het kruis",0.,0.,4.,0,0,nullptr,{{TreasureX-38.,TreasureY+18.,0.}}}}},
        // ---- 6. To the stars
        {"onderdelen","De raket is kapot",5,W::Pluis,200,false,After({1}),
            "Fantastisch, alle onderdelen zijn er weer! Nu kan de raket de lucht in.",{
            {D::Talk,W::Pluis,"O jee, o jee! Ik ben professor Pluis. Mijn raket is bijna klaar, maar ik ben vier onderdelen kwijt!","Praat met professor Pluis",lx,ly},
            {D::Gather,W::Pluis,"Ze liggen ergens hier in de buurt. Wil jij ze zoeken?","Zoek de vier onderdelen",0.,0.,5.,0,0,nullptr,
                {{RocketX-236.,RocketY-8.,0.},{RocketX-300.,RocketY+62.,0.},{VillageX+20.,VillageY+30.,0.},{VillageX-70.,VillageY+36.,0.}}}}},
        {"ruimte","Naar de sterren",5,W::Pluis,300,true,After({4,7,9,12,13}),
            "Het laatste stuk! Het zweefde gewoon in de ruimte. Breng ze snel naar opa Kees!",{
            {D::Talk,W::Pluis,"Ik heb door mijn telescoop gekeken. Het laatste stuk van de ster zweeft in de ruimte! Durf jij mee in de raket?","Praat met professor Pluis",lx,ly},
            {D::Rocket,W::Pluis,"Ga naar de lift bij de raket, en stap in.","Stap in de raket",Spaceport::LiftX,Spaceport::LiftY,9.}}},
        {"feest","De held van Westhaven",5,W::Kees,500,false,After({14}),
            "De Gouden Ster schijnt weer, en dat komt door jou. Jij bent de held van Westhaven! En het eiland is nu helemaal van jou.",{
            {D::Talk,W::Kees,"Je hebt ze alle zes! Ik wist het wel. Kom, dan zetten we de ster terug op de vuurtoren.","Breng de ster naar opa Kees",kx,ky},
            {D::Party,W::Kees,"Drie, twee, een... kijk eens hoe hij schijnt!","Kijk naar het vuurwerk",kx,ky,400.,16}}},
        // ---- Jobs, as often as he likes
        {"pizza","Pizza bezorgen",-1,W::None,80,false,After({0}),
            "Mmm, dank je wel! Die pizza is nog lekker warm.",{
            {D::Reach,W::None,"Haal de pizza's op bij de pizzabakker.","Haal de pizza's",wijk::Place("pizza").x,wijk::Place("pizza").y,10.},
            {D::Reach,W::None,"Breng de eerste pizza weg.","Breng een pizza weg",wijk::Place("pizza1").x,wijk::Place("pizza1").y,10.},
            {D::Reach,W::None,"En de tweede!","Breng een pizza weg",wijk::Place("pizza2").x,wijk::Place("pizza2").y,10.},
            {D::Reach,W::None,"Nog eentje!","Breng een pizza weg",wijk::Place("pizza3").x,wijk::Place("pizza3").y,10.}}},
        {"grandprix","Racen met Noor",-1,W::Noor,90,false,After({2}),
            "Wat een race! Kom maar gauw terug.",{
            {D::Race,W::Noor,"Daar gaan we weer!","Rijd een race",nx,ny,20.,Track,2}}},
        {"karten","Karten",-1,W::None,90,false,After({2}),
            "Lekker gereden! Nog een keer?",{
            {D::Race,W::None,"","Rijd een kartrace",CircuitX,CircuitY+110.,40.,Karts,3}}},
        {"luchtrace","De luchtrace",-1,W::Pim,90,false,After({5}),
            "Jij vliegt als een vogel!",{
            {D::Race,W::Pim,"Vlieg zo snel als je kunt!","Vlieg een race",px,py,20.,Sky,1}}},
        {"bootrace","Racen in de baai",-1,W::Sanne,90,false,After({11}),
            "Goed gevaren, kapitein!",{
            {D::Race,W::None,"","Vaar een race",sx,sy,20.,Bay,1}}},
        {"schatduiken","Schatten duiken",-1,W::Sanne,90,false,After({1}),
            "Alle schatten gevonden! Jij bent een echte duiker.",{
            {D::Gather,W::Sanne,"Er liggen vijf schatkisten op de bodem van de haven. Vind jij ze allemaal?","Duik naar vijf schatkisten",0.,0.,3.6,1,0,nullptr,
                {{PierX-40.,262.,-99.},{PierX+34.,300.,-99.},{PierX-70.,372.,-99.},{PierX+10.,430.,-99.},{PierX-30.,520.,-99.}}}}},
        {"sprongen","Stuntrijder",-1,W::Rikkie,80,false,After({3}),
            "Jij durft wel, zeg! Respect.",{
            {D::Leap,W::Rikkie,"Laat nog eens zien hoe ver je kunt springen!","Spring dertig meter ver",at::PX(-1290.),at::PY(88.),12.,30},
            {D::Leap,W::Rikkie,"En nu de allergrootste!","Spring veertig meter ver",JumpStart,JumpY,12.,40}}},
        {"eendjes","De badeendjes",-1,W::None,120,false,After({0}),
            "Alle eendjes zijn terug! Dank je wel, matroos.",{
            {D::Gather,W::None,"Er zijn zes gele badeendjes zoek op mijn schip. Vind jij ze allemaal?","Zoek zes badeendjes",LinerX+43.,LinerY+26.,2.6,0,0,nullptr,
                {{LinerX+12.4,LinerY+12.8,9.},{LinerX+12.2,LinerY+25.4,43.},{LinerX,LinerY-98.4,43.},{LinerX,LinerY+170.,21.},{LinerX+4.6,LinerY-130.9,37.5},{LinerX,LinerY+124.6,21.5}}}}},
        {"vliegauto","De vliegauto",-1,W::None,150,false,After({0}),
            "Rijden, vliegen en varen. Deze auto kan alles, en jij ook!",{
            {D::Board,W::Pluis,"Hoi, met Professor Pluis! Ik heb een auto gemaakt die kan vliegen. Echt waar! Stap maar in.","Stap in de vliegauto",at::VX(-531.),at::VY(11.),9.,Car,0,"Vliegauto"},
            {D::Climb,W::Pluis,"Doe je gordel om... en nu springen! Omhoog!","Vlieg omhoog",0.,0.,9.,38},
            {D::Rings,W::Pluis,"Het werkt! Vlieg maar door de ringen, over de baai.","Vlieg door de ringen",0.,0.,17.,0,0,nullptr,
                {{-120.,-985.,52.},{-150.,-800.,80.},{-250.,-420.,150.},{-330.,-60.,120.},{-396.,420.,96.},{-440.,900.,52.}}},
            {D::OnWater,W::Pluis,"En nu komt het mooiste. Land maar op het water!","Land op het water",-430.,760.,60.}}},
        // ---- Added with the railway and the trip to space. New quests only ever go at the end: the save counts them in order.
        {"machinist","Machinist",-1,W::None,100,false,After({0}),
            "Mooi gereden, machinist! Alle reizigers zijn er.",{
            {D::Reach,W::None,"Ga naar het station in het dorp.","Ga naar het station",RailStars()[0].x,RailStars()[0].y,14.},
            {D::Drive,W::None,"Stap voorin de trein. Jij bent de machinist!","Rijd naar het volgende station",0.,0.,9.}}},
        {"astronaut","Astronaut",-1,W::Pluis,150,false,After({0}),
            "Welkom terug op aarde, astronaut! Was het mooi daarboven?",{
            {D::Talk,W::Pluis,"Wil jij astronaut zijn? Trek je ruimtepak aan en druk op de grote rode knop!","Praat met professor Pluis",lx,ly},
            {D::Orbit,W::Pluis,"Stap in de raket. Bij het ruimtestation mag je naar buiten zweven!","Zweef bij het ruimtestation",Spaceport::LiftX,Spaceport::LiftY,9.},
            {D::Rocket,W::Pluis,"Druk op de knop als je naar huis wilt.","Kom weer thuis",Spaceport::LiftX,Spaceport::LiftY,9.}}},
        // ---- Added with the new cities: a race through the streets of each of them.
        {"straatrace","Racen door de oude stad",-1,W::None,100,false,After({0}),
            "Over de kerkheuvel en langs de zee. Wat een race!",{
            {D::Race,W::Rikkie,"De straten zijn leeg! Volg de gele pijlen, de heuvel op. Wie is het snelst?","Race door de oude stad",wijk::Place("oud/race-ring").x,wijk::Place("oud/race-ring").y,20.,int(Arena::Old),2}}},
        {"havenrace","Racen rond de haven",-1,W::None,100,false,After({0}),
            "Over de witte bruggen en langs de torens. Goed gereden!",{
            {D::Race,W::Rikkie,"Een race door de grote stad, over de witte bruggen! Volg de gele pijlen.","Race rond de haven",wijk::Place("nieuw/race-ring").x,wijk::Place("nieuw/race-ring").y,20.,int(Arena::New),2}}},
    };
    return list;
}

const std::vector<Prize>& Prizes()
{
    // The lists of the dressing room run in the same order as the models (IslandHero.inl).
    static const std::vector<Prize> list={
        {Prize::Outfit,0,"Hoodie",1,-1},{Prize::Outfit,1,"T-shirt",1,-1},{Prize::Outfit,8,"Voetbalkleren",1,-1},
        {Prize::Outfit,4,"Zwempak",0,1},{Prize::Outfit,2,"Racepak",0,2},{Prize::Outfit,3,"Pilotenjas",0,5},
        {Prize::Outfit,6,"Brandweerpak",0,8},{Prize::Outfit,5,"Superheld",5,-1},{Prize::Outfit,7,"Ruimtepak",0,14},
        {Prize::Hat,0,"Geen hoed",1,-1},{Prize::Hat,1,"Pet",1,-1},{Prize::Hat,6,"Muts",1,-1},
        {Prize::Hat,4,"Duikbril",0,1},{Prize::Hat,2,"Racehelm",0,2},{Prize::Hat,3,"Pilotenmuts",0,5},
        {Prize::Hat,7,"Brandweerhelm",0,8},{Prize::Hat,9,"Piratenhoed",0,12},{Prize::Hat,8,"Ruimtehelm",0,14},{Prize::Hat,5,"Gouden kroon",0,15}};
    return list;
}

bool Saga::Owns(const Prize& p) const { return p.quest>=0?Done(p.quest):Level()>=p.level; }
bool Saga::Owns(Prize::Sort sort,int index) const
{
    for(const Prize& p:Prizes()) if(p.sort==sort && p.index==index) return Owns(p);
    return true;
}

int Saga::PointsFor(int level) { return 50*level*(level-1); }
int Saga::LevelAt(int points)
{
    int level=1;
    while(level<99 && points>=PointsFor(level+1)) level++;
    return level;
}
const char* Saga::Rank(int level)
{
    static const char* ranks[]={"Nieuwkomer","Ontdekker","Bestuurder","Durfal","Coureur","Piloot","Kapitein","Avonturier","Superster","Held van Westhaven"};
    return ranks[clamp(level-1,0,9)];
}

void Saga::Earn(int points)
{
    const int before=Level();
    xp+=points;
    news.push_back({News::Earned,points,Who::None,"",""});
    if(Level()>before) news.push_back({News::LevelUp,Level(),Who::None,Rank(Level()),""});
}

bool Saga::Open(int index) const
{
    if(index<0 || index>=int(Quests().size())) return false;
    const Quest& q=Quests()[index];
    return (q.needs&done)==q.needs && (index>=StoryQuests || !Done(index));
}
int Saga::Next() const
{
    for(int i=0;i<StoryQuests;i++) if(Open(i)) return i;
    return -1;
}
int Saga::OfferOf(Who who) const
{
    if(resting) return -1;
    for(int i=0;i<int(Quests().size());i++) if(Quests()[i].giver==who && Open(i)) return i;
    return -1;
}
int Saga::Stars() const
{
    int n=0;
    for(int i=0;i<StoryQuests;i++) n+=Done(i) && Quests()[i].piece;
    return n;
}

void Saga::Tell(Who who,const char* text,const std::string& key)
{
    if(text && *text) news.push_back({News::Say,quest,who,text,key});
}

void Saga::Start(int index,Game& g)
{
    if(!Open(index)) return;
    resting=false; kept=-1; keptGoal=0; shared=false; own=-1; others=0;             // whoever begins something is in the story again
    quest=index; goal=0; wish=-1; told=-1; started=true;
    Enter(g);
}
void Saga::Skip(Game& g,int to)
{
    if(quest<0) return;
    goal=clamp(to,0,int(Quests()[quest].goals.size())-1);
    Enter(g);
}

void Saga::Share(int index,int to,Game& g)
{
    if(index<0 || index>=int(Quests().size())) return;
    if(!shared) { own=resting?kept:quest; ownGoal=resting?keptGoal:quest>=0?goal:0; if(own==index) own=-1; }
    resting=false; kept=-1; keptGoal=0; shared=true; others=0; started=true;
    if(quest==index && goal>=to) return;
    quest=index; goal=clamp(to,0,int(Quests()[size_t(index)].goals.size())-1); wish=-1; told=-1;
    Enter(g);
}
void Saga::Along(int to,Game& g)
{
    if(quest<0 || to<=goal) return;
    const int all=int(Quests()[size_t(quest)].goals.size());
    if(to>=all) { goal=all-1; Finish(g); return; }
    goal=to; Enter(g);
}
void Saga::Take(uint32_t what,Game& g)
{
    const Goal* now=Now();
    if(!now || (now->what!=Do::Rings && now->what!=Do::Gather)) return;
    bool all=!got.empty();
    for(size_t i=0;i<got.size();i++) {
        if(i<32 && what>>i&1u && !got[i]) { got[i]=1; news.push_back({News::Got,int(i),now->who,"",""}); }
        all&=got[i]!=0;
    }
    if(all) Pass(g);
}
void Saga::Listen()
{
    const Goal* now=Now();
    if(!now || now->what!=Do::Talk || told==goal) return;
    Tell(now->who,now->say,std::string("q_")+Quests()[size_t(quest)].id+"_"+std::to_string(goal)); told=goal; hold=0.;
}
void Saga::Unshare(Game& g)
{
    if(!shared) return;
    shared=false; others=0;
    if(own>=0 && quest<0 && Open(own)) { kept=own; keptGoal=ownGoal; resting=true; Rest(false,g); }
    own=-1; ownGoal=0;
}

void Saga::Stop()
{
    quest=-1; goal=0; got.clear(); told=-1; wish=-1;
}

void Saga::Rest(bool on,Game& g)
{
    if(on==resting) return;
    if(on) {
        kept=own>=0?own:quest; keptGoal=own>=0?ownGoal:quest>=0?goal:0;
        shared=false; own=-1; others=0;
        quest=-1; goal=0; got.clear(); told=-1; party=0.; near=0.; last=Who::None;
        // What was just going to be said about it is not said any more. What he earned and found stays.
        std::erase_if(news,[](const News& n) { return n.type==News::Say || n.type==News::NewGoal || n.type==News::Offer || n.type==News::Miss; });
        resting=true;
        return;
    }
    resting=false; near=0.; last=Who::None;
    if(kept>=0 && Open(kept)) {
        const auto& goals=Quests()[size_t(kept)].goals;
        quest=kept; goal=clamp(keptGoal,0,int(goals.size())-1); wish=-1; started=true;
        // He may have left the ride that goes with it somewhere else: then he is asked to get in again first.
        if(goal>0 && goals[size_t(goal-1)].what==Do::Board) {
            const Goal& seat=goals[size_t(goal-1)];
            const int needs=seat.ride?FindModel(seat.ride):-1;
            if(g.active==Foot || (needs>=0?g.model[g.active]!=needs:int(g.KindOf(g.active))!=seat.a)) --goal;
        }
        Enter(g);
    }
    kept=-1; keptGoal=0;
}

// A new goal begins.
void Saga::Enter(Game& g)
{
    const Goal& now=*Now();
    got.assign(now.spots.size(),0);
    clock=along=hold=near=0.; count=others=0; chute=false; warm=false; apart=0.;
    base=g.smashed+g.crash.broken;
    wasJumps=0; wasShow=g.show;
    if(now.what==Do::Rescue) base=g.rescues[now.a];
    if(now.what==Do::Rocket) base=g.space.trips;
    if(now.what==Do::Drive) base=g.rail.rides;
    if(now.what==Do::Party) party=now.a;
    if(now.what==Do::Follow) { const Waypoint& p=now.spots[0]; leader={p.x,p.y,0.,0.}; }
    news.push_back({News::NewGoal,goal,now.who,now.task,""});
    if(now.what!=Do::Talk) { Tell(now.who,now.say,std::string("q_")+Quests()[quest].id+"_"+std::to_string(goal)); told=goal; }
}

void Saga::Pass(Game& g)
{
    if(goal+1<int(Quests()[quest].goals.size())) { goal++; Enter(g); }
    else Finish(g);
}

void Saga::Finish(Game& g)
{
    if(quest<0) return;
    const int index=quest;
    const Quest& q=Quests()[index];
    const bool first=index<StoryQuests && !Done(index);
    if(index<StoryQuests) done|=1u<<index;
    if(index<int(again.size())) again[index]++;
    Tell(q.giver,q.thanks,std::string("q_")+q.id+"_klaar");
    quest=-1; goal=0; got.clear(); told=-1;
    news.push_back({News::QuestDone,index,q.giver,q.title,""});
    if(first && q.piece) news.push_back({News::Piece,Stars(),q.giver,"",""});
    Earn(q.xp);
    (void)g;
}

Waypoint Saga::Place(size_t i) const
{
    const Goal* now=Now();
    if(!now) return {};
    Waypoint p{now->x,now->y,0.};
    if(i<now->spots.size()) p=now->spots[i];
    if(now->what==Do::Dive || p.z<-90.) p.z=Surface(p.x,p.y);
    else if(now->what==Do::Gather) p.z=max(Surface(p.x,p.y),p.z);
    return p;
}

bool Saga::Target(const Game& g,Waypoint& at,double& reach) const
{
    if(resting) return false;
    const Goal* now=Now();
    if(!now) {
        const int next=wish>=0?wish:Next();
        if(next<0) return false;
        const Quest& q=Quests()[next];
        const Goal& first=q.goals[0];
        at={first.x,first.y,Surface(first.x,first.y)}; reach=8.;
        if(first.what==Do::Gather && !first.spots.empty() && first.x==0.) { at=first.spots[0]; at.z=0.; }
        return true;
    }
    const Pose& p=g.Player();
    reach=now->r;
    switch(now->what) {
    case Do::Board: {
        // The nearest ride that will do.
        const int model=now->ride?FindModel(now->ride):-1;
        double best=1.e18; bool found=false;
        for(int i=1;i<VehicleCount;i++) {
            if(!g.present[i] || (model>=0?g.model[i]!=model:int(g.KindOf(Vehicle(i)))!=now->a)) continue;
            const double d=std::hypot(g.fleet[i].x-p.x,g.fleet[i].y-p.y)+(i==Garage?-4.:0.);
            if(d<best) { best=d; at={g.fleet[i].x,g.fleet[i].y,g.fleet[i].z}; found=true; }
        }
        reach=6.;
        return found;
    }
    case Do::Rings: for(size_t i=0;i<got.size();i++) if(!got[i]) { at=Place(i); return true; } return false;
    case Do::Gather: {
        double best=1.e18; bool found=false;
        for(size_t i=0;i<got.size();i++) if(!got[i]) {
            const Waypoint q=Place(i);
            const double d=std::hypot(q.x-p.x,q.y-p.y);
            if(d<best) { best=d; at=q; found=true; }
        }
        return found;
    }
    case Do::Rescue: {
        if(g.call.stage<1 || g.call.stage>3) return false;       // the call has its own beacon
        const Pose& q=g.call.Target(); at={q.x,q.y,q.z}; reach=8.; return true;
    }
    case Do::Follow: at={leader.x,leader.y,0.}; return true;
    case Do::Party: case Do::Wait: return false;
    case Do::Drive: {
        // In the train it shows nothing; on foot it points to the nearest platform.
        if(g.Hauled()) return false;
        double best=1.e18;
        for(const Station& st:Stations()) {
            const RailPoint r=RailAt(st.at);
            const double out=st.side*(Rail::Edge+2.5),x=r.x-std::sin(r.yaw)*out,y=r.y+std::cos(r.yaw)*out;
            const double d=std::hypot(x-p.x,y-p.y);
            if(d<best) { best=d; at={x,y,r.z+Rail::Floor}; }
        }
        reach=10.;
        return true;
    }
    case Do::Orbit: if(g.space.Busy()) return false; at={now->x,now->y,Surface(now->x,now->y)}; return true;
    default: at={now->x,now->y,now->what==Do::Dive?Surface(now->x,now->y):Surface(now->x,now->y)}; return true;
    }
}

// Walking up to a friend who has something for him is enough to begin.
void Saga::Meet(const Game& g,double dt)
{
    const Pose& p=g.Player();
    Who close=Who::None;
    for(int i=1;i<int(Who::Flip);i++) {
        const Friend& f=FriendOf(Who(i));
        if(std::hypot(f.x-p.x,f.y-p.y)<9. && abs(p.z-Surface(f.x,f.y))<5. && abs(p.speed)<7.) close=Who(i);
    }
    greeted=max(0.,greeted-dt);
    if(close==Who::None) { near=0.; last=Who::None; return; }
    near+=dt;
    if(near<.35 || last==close) return;
    last=close;
    const int offer=OfferOf(close);
    if(offer>=0 && (wish<0 || wish==offer || Quests()[wish].giver!=close)) news.push_back({News::Offer,offer,close,"",""});
    else if(!resting && wish>=0 && Quests()[wish].giver==close) news.push_back({News::Offer,wish,close,"",""});
    else if(greeted<=0.) { news.push_back({News::Say,-1,close,"","hallo_"+std::string(FriendOf(close).name)}); greeted=40.; }
}

// Points for everything else he does.
void Saga::Watch(const Game& g,const Contest& race)
{
    const int rescued=g.rescues[1]+g.rescues[2]+g.rescues[3];
    if(!offered) { wasStars=g.stars; wasRings=g.rings; wasRescues=rescued; wasRaces=race.finished; offered=true; }
    if(g.stars>wasStars) Earn(15*(g.stars-wasStars));
    if(g.rings>wasRings) xp+=2*(g.rings-wasRings);
    if(rescued>wasRescues) Earn(40*(rescued-wasRescues));
    if(race.finished>wasRaces) Earn(20+10*max(0,race.starters-race.result));
    wasStars=g.stars; wasRings=g.rings; wasRescues=rescued; wasRaces=race.finished;
    const auto& spots=Atlas::Spots();
    const Pose& p=g.Player();
    for(size_t i=0;i<spots.size();i++) {
        if(Found(spots[i].mark)) continue;
        const double d=std::hypot(spots[i].x-p.x,spots[i].y-p.y);
        if(d>(g.Aloft()?60.:38.) || p.z-max(0.,Surface(p.x,p.y))>50.) continue;
        Find(spots[i].mark);
        // The very first place is where he wakes up: no need to make a fuss about that.
        if(i==0 && !started) continue;
        news.push_back({News::Found,int(i),Who::None,spots[i].name,""});
        Earn(10);
    }
}

void Saga::Step(Game& g,Contest& race,const Atlas& atlas,double dt,bool talking)
{
    (void)atlas;
    if(dt<=0.) return;
    Watch(g,race);
    party=max(0.,party-dt);
    const Goal* now=Now();
    if(!now) { if(!race.Active()) Meet(g,dt); return; }
    clock+=dt;
    const Pose& p=g.Player();
    const double away=std::hypot(now->x-p.x,now->y-p.y);
    const bool grounded=!g.airborne && !g.Swimming();
    const std::string key=std::string("q_")+Quests()[quest].id+"_"+std::to_string(goal);
    switch(now->what) {
    case Do::Talk:
        if(told!=goal) {
            if(away<now->r+3. && abs(p.speed)<8. && p.z-Surface(p.x,p.y)<4. && !talking) { Tell(now->who,now->say,key); told=goal; hold=0.; }
        } else {
            hold+=dt;
            // The picture stays at least as long as it takes to say it out loud.
            const double least=max(1.4,std::strlen(now->say)*.028);
            if(!talking && hold>least) Pass(g);
        }
        break;
    case Do::Reach:
        if(away<now->r && (now->a==0 || (grounded && abs(p.speed)<3.)) && (now->a || p.z-Surface(p.x,p.y)<30.)) Pass(g);
        break;
    case Do::Board: {
        const int model=now->ride?FindModel(now->ride):-1;
        if(g.active!=Foot && (model>=0?g.model[g.active]==model:int(g.KindOf(g.active))==now->a)) Pass(g);
        break;
    }
    case Do::Race:
        hold+=dt;
        if(!warm) {
            // The story moves him onto the grid, after the sentence that comes before.
            if(shared) {
                // Then the two of them race each other: the same lights for both (the server says when).
                if(race.Active()) { warm=true; hold=0.; base=race.finished-(race.stage==Contest::Finished?1:0); }
                else if(hold>.8 && (!talking || hold>6.)) { base=race.finished; news.push_back({News::Grid,now->a,now->who,"",std::to_string(now->b)}); hold=-9.; }
            } else if(hold>.8 && (!talking || hold>6.)) {
                if(race.Active()) race.Quit(g);
                base=race.finished;
                warm=race.Begin(g,Arena(now->a),now->b,now->b>1 && now->a==0?.45:.25);
                hold=0.;
            }
        } else if(race.finished>base) {
            count=race.result;
            // With a friend there is a stage first, and a cup for both; that ends by itself.
            if(race.stage!=Contest::Finished || (race.since>5.5 && !race.Shared())) { race.Quit(g); Pass(g); }
        } else if(!race.Active()) {
            // He stepped out. The grid is ready whenever he comes back to it.
            if(away<now->r && hold>4.) { warm=false; hold=0.; }
        } else hold=0.;
        break;
    case Do::Rings:
        for(size_t i=0;i<got.size();i++) {
            if(got[i]) continue;
            const Waypoint q=Place(i);
            const double up=now->a?max(0.,abs(q.z-(p.z+1.))-1.2):abs(q.z-p.z);
            if(std::hypot(q.x-p.x,q.y-p.y)<now->r && up<now->r) {
                got[i]=1;
                news.push_back({News::Got,int(i),now->who,"",""});
                if(std::find(got.begin(),got.end(),uint8_t(0))==got.end()) { Pass(g); return; }
            }
            if(!shared) break;                      // with a friend each may take another one
        }
        break;
    case Do::Gather: {
        bool all=true;
        for(size_t i=0;i<got.size();i++) {
            if(got[i]) continue;
            const Waypoint q=Place(i);
            const double reach=now->r+(g.active==Foot?0.:2.);
            if(std::hypot(q.x-p.x,q.y-p.y)<reach && abs(q.z-p.z)<3.2) { got[i]=1; news.push_back({News::Got,int(i),now->who,"",""}); }
            else all=false;
        }
        if(all) Pass(g);
        break;
    }
    case Do::Dive: {
        const Waypoint q=Place(0);
        if(g.Swimming() && away<now->r && p.z<q.z+1.9) { news.push_back({News::Got,0,now->who,"",""}); Pass(g); }
        break;
    }
    case Do::Swim: if(g.Swimming()) Pass(g); break;
    case Do::OnWater: if(g.Shifter() && g.Sailing()) Pass(g); break;
    case Do::Smash:
        count=g.smashed+g.crash.broken-base;
        if(count<0) base=g.smashed+g.crash.broken;
        if(count+others>=now->a) Pass(g);
        break;
    case Do::Leap:
        if(g.show>wasShow && g.result==Jump) {
            count=int(g.score);
            if(g.score>=now->a) { Pass(g); return; }
            news.push_back({News::Miss,count,now->who,"",""});
        }
        wasShow=g.show;
        break;
    case Do::Climb: if(g.Aloft() && p.z-max(0.,Surface(p.x,p.y))>now->a) Pass(g); break;
    case Do::Drop:
        if(g.chute) chute=true;
        else if(chute && !g.airborne) {
            chute=false;
            if(away<now->r) Pass(g);
            else news.push_back({News::Miss,int(away),now->who,"",""});
        }
        break;
    case Do::Rescue:
        // Once he is in the right ride, the next call comes in by itself.
        if(g.call.stage==0 && int(g.Duty())==now->a) { hold+=dt; if(hold>2. && !talking) { g.siren=true; g.Dispatch(); hold=-3.; } }
        count=g.rescues[now->a]-base;
        if(count>=now->b) Pass(g);
        break;
    case Do::Follow: {
        // Swims ahead of him, and waits when he falls behind.
        double run=0.,total=0.;
        for(size_t i=1;i<now->spots.size();i++) total+=std::hypot(now->spots[i].x-now->spots[i-1].x,now->spots[i].y-now->spots[i-1].y);
        apart=std::hypot(leader.x-p.x,leader.y-p.y);
        const double pace=g.Sailing() || g.Swimming() || g.Aloft()?clamp(26.-(apart-34.)*.5,0.,34.):0.;
        hold+=(pace-hold)*(1.-std::exp(-dt*2.));
        along=min(total,along+hold*dt);
        for(size_t i=1;i<now->spots.size();i++) {
            const Waypoint &a=now->spots[i-1],&b=now->spots[i];
            const double d=std::hypot(b.x-a.x,b.y-a.y);
            if(along<=run+d || i+1==now->spots.size()) {
                const double t=clamp((along-run)/d,0.,1.);
                leader.x=a.x+(b.x-a.x)*t; leader.y=a.y+(b.y-a.y)*t;
                leader.yaw+=Wrap(std::atan2(b.y-a.y,b.x-a.x)-leader.yaw)*(1.-std::exp(-dt*2.));
                break;
            }
            run+=d;
        }
        leader.speed=hold;
        if(along>=total-1. && apart<now->r) Pass(g);
        break;
    }
    case Do::Rocket: if(g.space.trips>base && !g.space.Busy() && grounded) Pass(g); break;
    case Do::Drive: if(g.rail.cab && g.rail.rides>base) Pass(g); break;
    case Do::Orbit: if(g.space.trip==Spaceport::Floating) Pass(g); break;
    case Do::Party: if(party<=0. && !talking) Pass(g); break;
    case Do::Wait: if(clock>now->a && !talking) Pass(g); break;
    }
}

std::string Saga::Pack() const
{
    std::ostringstream out;
    out<<"2 "<<done<<' '<<xp<<' '<<seen<<' '<<(guiding?1:0)<<' '<<(started?1:0)<<' '<<look.head<<' '<<look.outfit<<' '<<look.hat<<' '<<look.skin<<' '<<look.hair
       <<' '<<look.top<<' '<<look.lower<<' '<<look.shoes<<' '<<look.hatTint<<' '<<(own>=0?own:resting?kept:quest);
    for(int n:again) out<<' '<<n;
    out<<' '<<(resting?1:0)<<' '<<(resting?keptGoal:0);
    return out.str();
}
void Saga::Unpack(const std::string& line)
{
    std::istringstream in(line);
    int version=0,guide=1,begun=0,on=-1;
    if(!(in>>version) || version!=2) return;
    in>>done>>xp>>seen>>guide>>begun>>look.head>>look.outfit>>look.hat>>look.skin>>look.hair>>look.top>>look.lower>>look.shoes>>look.hatTint>>on;
    for(int& n:again) if(!(in>>n)) n=0;
    done&=(1u<<StoryQuests)-1u;
    xp=max(0,xp); guiding=guide!=0; started=begun!=0;
    const auto hold01=[](int& v,int n) { v=clamp(v,0,n); };
    hold01(look.head,31); hold01(look.outfit,31); hold01(look.hat,31); hold01(look.skin,31); hold01(look.hair,31);
    hold01(look.top,31); hold01(look.lower,31); hold01(look.shoes,31); hold01(look.hatTint,31);
    // Saves from before 22 December 2026 have nothing here: then the story simply goes on.
    int rest=0,where=0;
    if(!(in>>rest>>where)) rest=where=0;
    resting=rest==1; kept=-1; keptGoal=0;
    // A quest that was under way starts again at its friend. One he put aside goes on where it was.
    wish=!resting && Open(on)?on:-1;
    if(resting && Open(on)) { kept=on; keptGoal=clamp(where,0,int(Quests()[size_t(on)].goals.size())-1); }
}
}
