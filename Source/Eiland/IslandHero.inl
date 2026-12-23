// Made by Tools/hero/table.py (blender -b --python Tools/hero/build.py). Do not edit by hand.
//
// The hero, the people of the story and the animals of the sea: which mesh, which rows, which colours.
//
// HOW TO DRAW. Every part is a static mesh that moves in its material (M_Hero), so it goes in an instanced static mesh component with
// SEVEN custom data floats, the same seven as the figures in IslandFolk:
//   0 random 0..1   1 shade (1 = as it is)   2 row A   3 row A last frame   4 row B   5 row B last frame   6 blend 0 (A) .. 1 (B)
// A row is FClip::First + frame; frames may be broken (a half is halfway). A clip has one row more than Frames: for a loop the copy of its first
// frame, so First+Frac(phase)*Frames runs round without a seam; for a clip that does not loop use First+Min(frame,Frames-1).
// Going round a loop: give "last frame" the new row too when it jumps back (as AnimateHero does), or the figure is blurred for one frame.
// A row below zero (-1) is the rest pose.
//
// THE HERO is three components (head, outfit, hat) with the SAME transform and the SAME seven floats. They share one table, Clips[].
//   - the pivot is on the ground between the feet, he looks along +Y of the mesh: FRotator(0,Face-90,0), like the old figure. Scale 1 = 1.30 m tall
//   - skin: SetVectorParameterValue(TintA) of the head is the skin. Give the outfit the same colour in TintD (bare hands, arms, legs)
//   - with a hat on: set HideHair of the HEAD's material to the hat's HideHair (0 when bareheaded); the hair then fits under it
// PEOPLE have their own rows (their own seven floats), colours are baked in. ANIMALS too; the fish can be tinted (TintA, TintB).
#pragma once
#include "CoreMinimal.h"

namespace IslandHero
{
struct FClip { const TCHAR* Name; int16 First,Frames; bool Loop; float Speed; };                    // speed in m/s at scale 1; 0 = on the spot
struct FPart                                                                                         // low and high: the bounds over all clips, in cm
{
    const TCHAR* Id; const TCHAR* Dutch; const TCHAR* Mesh;
    FVector3f Low,High; float HideHair;
    FLinearColor Tint[4];                                                                            // good first colours for TintA..TintD (linear)
};
enum class EHead : uint8 { Short, Curly, Spiky, Wavy, Ponytail, Plaits, Afro, Buzz, Bob, Count };
enum class EOutfit : uint8 { Hoodie, Tee, Racing, Pilot, Swim, Superhero, Firefighter, Astronaut, Football, Count };
enum class EHat : uint8 { None, Cap, Racing, Pilot, Snorkel, Crown, Beanie, Fire, Astronaut, Pirate, Santa, Count };
enum class EClip : uint8 { Idle, Walk, Run, Sprint, Jump, Air, Land, Fall, Chute, Tread, Crawl, Dive, Wave, Cheer, Dance, Point, Talk, Drive, Steer, Ride, Pockets, Hop, Stretch, Wipe, Skid, Balance, Hips, Clap, Kick, Whistle, Five, Hug, Duet, Selfie, Toss, Catch, Shove, Carry, Cling, Thumb, Come, Laugh, Peep, Sneak, Tag, Scoop, Heels, Arms, Scratch, Peer, Squat, Shiver, Drops, Plane, Stone, Guitar, Count };
enum class ECharacter : uint8 { Kees, Noor, Pim, Fenna, Pluis, Rikkie, Sanne, Count };
enum class ECast : uint8 { Idle, Talk, Wave, Cheer, Walk, Point, Count };                       // the clips of a person, in this order
enum class EAnimal : uint8 { Dolphin, Whale, Turtle, Clown, Tang, Butterfly, Manta, Crab, Seal, Shark, Whaleshark, Hammerhead, Count };

// TintA..TintD: huid, haar, ogen, strik of elastiek
static const FPart Heads[]={
    {TEXT("short"),TEXT("Kort haar"),TEXT("/Game/Generated/Hero/Meshes/SM_head_short.SM_head_short"),FVector3f(-26.4f,-32.5f,56.3f),FVector3f(30.9f,61.9f,147.9f),0.0f,{FLinearColor(0.7678f,0.42f,0.2633f),FLinearColor(0.0732f,0.0245f,0.0085f),FLinearColor(0.022f,0.1065f,0.3185f),FLinearColor(0.6038f,0.0331f,0.0331f)}},
    {TEXT("curly"),TEXT("Krullen"),TEXT("/Game/Generated/Hero/Meshes/SM_head_curly.SM_head_curly"),FVector3f(-29.6f,-36.2f,56.5f),FVector3f(31.4f,63.2f,149.6f),0.0f,{FLinearColor(0.7874f,0.448f,0.2957f),FLinearColor(0.233f,0.0509f,0.01f),FLinearColor(0.0397f,0.1789f,0.0637f),FLinearColor(0.6038f,0.0331f,0.0331f)}},
    {TEXT("spiky"),TEXT("Stekels"),TEXT("/Game/Generated/Hero/Meshes/SM_head_spiky.SM_head_spiky"),FVector3f(-25.8f,-35.3f,56.5f),FVector3f(30.6f,65.4f,151.5f),0.0f,{FLinearColor(0.8276f,0.4919f,0.3185f),FLinearColor(0.7484f,0.3931f,0.0732f),FLinearColor(0.0331f,0.1626f,0.448f),FLinearColor(0.6038f,0.0331f,0.0331f)}},
    {TEXT("wavy"),TEXT("Lang haar"),TEXT("/Game/Generated/Hero/Meshes/SM_head_wavy.SM_head_wavy"),FVector3f(-28.3f,-33.1f,54.5f),FVector3f(30.0f,60.0f,145.9f),0.0f,{FLinearColor(0.7874f,0.4339f,0.2738f),FLinearColor(0.1473f,0.0432f,0.0134f),FLinearColor(0.1065f,0.047f,0.0134f),FLinearColor(0.7874f,0.1329f,0.3185f)}},
    {TEXT("ponytail"),TEXT("Paardenstaart"),TEXT("/Game/Generated/Hero/Meshes/SM_head_ponytail.SM_head_ponytail"),FVector3f(-27.0f,-40.6f,56.5f),FVector3f(28.4f,59.6f,145.4f),0.0f,{FLinearColor(0.8481f,0.5071f,0.3424f),FLinearColor(0.7106f,0.3424f,0.0637f),FLinearColor(0.0331f,0.1789f,0.3931f),FLinearColor(0.8276f,0.0509f,0.1706f)}},
    {TEXT("plaits"),TEXT("Vlechten"),TEXT("/Game/Generated/Hero/Meshes/SM_head_plaits.SM_head_plaits"),FVector3f(-35.6f,-32.0f,56.5f),FVector3f(35.6f,59.3f,144.9f),0.0f,{FLinearColor(0.8276f,0.477f,0.3185f),FLinearColor(0.448f,0.0637f,0.01f),FLinearColor(0.055f,0.214f,0.0946f),FLinearColor(0.0331f,0.3424f,0.6038f)}},
    {TEXT("afro"),TEXT("Afro"),TEXT("/Game/Generated/Hero/Meshes/SM_head_afro.SM_head_afro"),FVector3f(-31.0f,-37.1f,56.3f),FVector3f(32.6f,59.7f,147.4f),0.0f,{FLinearColor(0.1706f,0.0593f,0.0245f),FLinearColor(0.01f,0.0054f,0.0039f),FLinearColor(0.055f,0.0174f,0.006f),FLinearColor(0.89f,0.5225f,0.0331f)}},
    {TEXT("buzz"),TEXT("Heel kort"),TEXT("/Game/Generated/Hero/Meshes/SM_head_buzz.SM_head_buzz"),FVector3f(-25.9f,-31.2f,56.3f),FVector3f(27.3f,57.9f,144.2f),0.0f,{FLinearColor(0.3424f,0.1329f,0.0593f),FLinearColor(0.01f,0.006f,0.0044f),FLinearColor(0.0637f,0.022f,0.0072f),FLinearColor(0.6038f,0.0331f,0.0331f)}},
    {TEXT("bob"),TEXT("Pagekop"),TEXT("/Game/Generated/Hero/Meshes/SM_head_bob.SM_head_bob"),FVector3f(-28.0f,-33.0f,56.5f),FVector3f(30.0f,60.3f,146.0f),0.0f,{FLinearColor(0.8073f,0.4919f,0.2957f),FLinearColor(0.006f,0.0044f,0.0049f),FLinearColor(0.0397f,0.0134f,0.006f),FLinearColor(0.89f,0.0732f,0.1005f)}},
};
// TintA..TintD: hoofdkleur, tweede kleur, schoenen, huid
static const FPart Outfits[]={
    {TEXT("hoodie"),TEXT("Trui en spijkerbroek"),TEXT("/Game/Generated/Hero/Meshes/SM_outfit_hoodie.SM_outfit_hoodie"),FVector3f(-60.4f,-83.5f,-7.7f),FVector3f(60.4f,66.5f,148.8f),0.0f,{FLinearColor(0.6038f,0.0116f,0.01f),FLinearColor(0.0432f,0.0918f,0.214f),FLinearColor(0.01f,0.047f,0.3424f),FLinearColor(0.7678f,0.42f,0.2633f)}},
    {TEXT("tee"),TEXT("T-shirt en korte broek"),TEXT("/Game/Generated/Hero/Meshes/SM_outfit_tee.SM_outfit_tee"),FVector3f(-60.2f,-83.5f,-7.7f),FVector3f(60.4f,66.5f,148.8f),0.0f,{FLinearColor(0.0153f,0.214f,0.5071f),FLinearColor(0.0331f,0.0397f,0.0637f),FLinearColor(0.7106f,0.0397f,0.022f),FLinearColor(0.7678f,0.42f,0.2633f)}},
    {TEXT("racing"),TEXT("Racepak"),TEXT("/Game/Generated/Hero/Meshes/SM_outfit_racing.SM_outfit_racing"),FVector3f(-60.7f,-82.6f,-6.8f),FVector3f(60.7f,66.7f,149.0f),0.0f,{FLinearColor(0.6921f,0.0134f,0.01f),FLinearColor(0.89f,0.89f,0.8481f),FLinearColor(0.01f,0.01f,0.0134f),FLinearColor(0.7678f,0.42f,0.2633f)}},
    {TEXT("pilot"),TEXT("Pilotenjas"),TEXT("/Game/Generated/Hero/Meshes/SM_outfit_pilot.SM_outfit_pilot"),FVector3f(-60.4f,-82.8f,-6.9f),FVector3f(60.4f,66.5f,148.6f),0.0f,{FLinearColor(0.1473f,0.0509f,0.0174f),FLinearColor(0.0397f,0.0637f,0.1329f),FLinearColor(0.0732f,0.0272f,0.01f),FLinearColor(0.7678f,0.42f,0.2633f)}},
    {TEXT("swim"),TEXT("Zwempak"),TEXT("/Game/Generated/Hero/Meshes/SM_outfit_swim.SM_outfit_swim"),FVector3f(-60.4f,-83.2f,-7.6f),FVector3f(60.4f,66.5f,148.7f),0.0f,{FLinearColor(0.01f,0.022f,0.055f),FLinearColor(0.01f,0.2633f,0.42f),FLinearColor(0.9551f,0.3424f,0.0134f),FLinearColor(0.7678f,0.42f,0.2633f)}},
    {TEXT("superhero"),TEXT("Superheld"),TEXT("/Game/Generated/Hero/Meshes/SM_outfit_superhero.SM_outfit_superhero"),FVector3f(-60.7f,-82.6f,-6.8f),FVector3f(60.7f,66.7f,149.0f),0.0f,{FLinearColor(0.0331f,0.022f,0.233f),FLinearColor(0.9114f,0.1473f,0.0072f),FLinearColor(0.9114f,0.1473f,0.0072f),FLinearColor(0.7678f,0.42f,0.2633f)}},
    {TEXT("firefighter"),TEXT("Brandweerpak"),TEXT("/Game/Generated/Hero/Meshes/SM_outfit_firefighter.SM_outfit_firefighter"),FVector3f(-60.4f,-82.8f,-7.0f),FVector3f(60.4f,66.5f,148.6f),0.0f,{FLinearColor(0.0116f,0.0174f,0.047f),FLinearColor(0.8481f,0.7484f,0.0272f),FLinearColor(0.0072f,0.0072f,0.0085f),FLinearColor(0.7678f,0.42f,0.2633f)}},
    {TEXT("astronaut"),TEXT("Ruimtepak"),TEXT("/Game/Generated/Hero/Meshes/SM_outfit_astronaut.SM_outfit_astronaut"),FVector3f(-60.7f,-83.2f,-7.3f),FVector3f(60.7f,66.7f,149.0f),0.0f,{FLinearColor(0.8689f,0.8689f,0.8481f),FLinearColor(0.7874f,0.0835f,0.01f),FLinearColor(0.477f,0.5071f,0.5705f),FLinearColor(0.7678f,0.42f,0.2633f)}},
    {TEXT("football"),TEXT("Voetbaltenue"),TEXT("/Game/Generated/Hero/Meshes/SM_outfit_football.SM_outfit_football"),FVector3f(-60.4f,-82.5f,-6.7f),FVector3f(60.4f,66.5f,148.7f),0.0f,{FLinearColor(0.89f,0.1706f,0.0072f),FLinearColor(0.0134f,0.0174f,0.0397f),FLinearColor(0.0134f,0.0174f,0.022f),FLinearColor(0.7678f,0.42f,0.2633f)}},
};
// TintA..TintD: hoofdkleur, tweede kleur
static const FPart Hats[]={
    {TEXT(""),TEXT("Geen"),nullptr,FVector3f(0.f),FVector3f(0.f),0.f,{FLinearColor::White,FLinearColor::White,FLinearColor::White,FLinearColor::White}},
    {TEXT("cap"),TEXT("Pet"),TEXT("/Game/Generated/Hero/Meshes/SM_hat_cap.SM_hat_cap"),FVector3f(-26.2f,-33.0f,62.5f),FVector3f(28.3f,62.1f,145.6f),1.0f,{FLinearColor(0.6921f,0.022f,0.0153f),FLinearColor(0.89f,0.89f,0.8481f),FLinearColor(0.214f,0.214f,0.214f),FLinearColor(0.214f,0.214f,0.214f)}},
    {TEXT("racing"),TEXT("Racehelm"),TEXT("/Game/Generated/Hero/Meshes/SM_hat_racing.SM_hat_racing"),FVector3f(-35.6f,-38.9f,49.7f),FVector3f(37.0f,64.8f,151.0f),2.0f,{FLinearColor(0.6921f,0.0134f,0.01f),FLinearColor(0.0134f,0.0153f,0.022f),FLinearColor(0.214f,0.214f,0.214f),FLinearColor(0.214f,0.214f,0.214f)}},
    {TEXT("pilot"),TEXT("Pilotenmuts"),TEXT("/Game/Generated/Hero/Meshes/SM_hat_pilot.SM_hat_pilot"),FVector3f(-31.9f,-37.7f,56.7f),FVector3f(34.0f,65.4f,151.1f),2.0f,{FLinearColor(0.1329f,0.047f,0.0174f),FLinearColor(0.022f,0.0153f,0.0134f),FLinearColor(0.214f,0.214f,0.214f),FLinearColor(0.214f,0.214f,0.214f)}},
    {TEXT("snorkel"),TEXT("Duikbril en snorkel"),TEXT("/Game/Generated/Hero/Meshes/SM_hat_snorkel.SM_hat_snorkel"),FVector3f(-30.9f,-36.2f,48.9f),FVector3f(40.6f,61.8f,154.5f),0.0f,{FLinearColor(0.9551f,0.5382f,0.01f),FLinearColor(0.0072f,0.01f,0.0153f),FLinearColor(0.214f,0.214f,0.214f),FLinearColor(0.214f,0.214f,0.214f)}},
    {TEXT("crown"),TEXT("Kroon"),TEXT("/Game/Generated/Hero/Meshes/SM_hat_crown.SM_hat_crown"),FVector3f(-28.4f,-36.5f,67.1f),FVector3f(31.8f,64.9f,149.1f),1.0f,{FLinearColor(0.3424f,0.0049f,0.0134f),FLinearColor(0.01f,0.1005f,0.6921f),FLinearColor(0.214f,0.214f,0.214f),FLinearColor(0.214f,0.214f,0.214f)}},
    {TEXT("beanie"),TEXT("Muts"),TEXT("/Game/Generated/Hero/Meshes/SM_hat_beanie.SM_hat_beanie"),FVector3f(-27.0f,-34.0f,69.0f),FVector3f(29.3f,59.9f,150.8f),1.0f,{FLinearColor(0.022f,0.1329f,0.3424f),FLinearColor(0.89f,0.89f,0.8276f),FLinearColor(0.214f,0.214f,0.214f),FLinearColor(0.214f,0.214f,0.214f)}},
    {TEXT("fire"),TEXT("Brandweerhelm"),TEXT("/Game/Generated/Hero/Meshes/SM_hat_fire.SM_hat_fire"),FVector3f(-30.5f,-35.1f,66.3f),FVector3f(31.9f,63.3f,147.7f),1.0f,{FLinearColor(0.6739f,0.01f,0.0072f),FLinearColor(0.89f,0.6921f,0.0196f),FLinearColor(0.214f,0.214f,0.214f),FLinearColor(0.214f,0.214f,0.214f)}},
    {TEXT("astronaut"),TEXT("Ruimtehelm"),TEXT("/Game/Generated/Hero/Meshes/SM_hat_astronaut.SM_hat_astronaut"),FVector3f(-38.3f,-40.0f,49.1f),FVector3f(42.6f,67.1f,152.6f),3.0f,{FLinearColor(0.89f,0.89f,0.8689f),FLinearColor(0.7874f,0.0835f,0.01f),FLinearColor(0.214f,0.214f,0.214f),FLinearColor(0.214f,0.214f,0.214f)}},
    {TEXT("pirate"),TEXT("Piratenhoed"),TEXT("/Game/Generated/Hero/Meshes/SM_hat_pirate.SM_hat_pirate"),FVector3f(-37.5f,-42.9f,68.4f),FVector3f(44.6f,71.9f,158.7f),1.0f,{FLinearColor(0.01f,0.01f,0.0153f),FLinearColor(0.6921f,0.0134f,0.0134f),FLinearColor(0.214f,0.214f,0.214f),FLinearColor(0.214f,0.214f,0.214f)}},
    {TEXT("santa"),TEXT("Kerstmuts"),TEXT("/Game/Generated/Hero/Meshes/SM_hat_santa.SM_hat_santa"),FVector3f(-28.0f,-42.2f,68.1f),FVector3f(41.2f,64.5f,158.0f),1.0f,{FLinearColor(0.6038f,0.0039f,0.0031f),FLinearColor(0.89f,0.89f,0.8276f),FLinearColor(0.214f,0.214f,0.214f),FLinearColor(0.214f,0.214f,0.214f)}},
};

// The hero's clips, 30 rows a second at their own speed; for another speed play them speed/Speed times as fast.
static const FClip Clips[]={
    {TEXT("idle"),0,180,true,0.0f},
    {TEXT("walk"),181,26,true,1.02f},
    {TEXT("run"),208,18,true,2.9f},
    {TEXT("sprint"),227,15,true,5.2f},
    {TEXT("jump"),243,10,false,0.0f},          // leaves the ground at frame 7, then blend to Air
    {TEXT("air"),254,24,true,0.0f},          // hangs in the air
    {TEXT("land"),279,16,false,0.0f},          // starts as the feet touch
    {TEXT("fall"),296,48,true,0.0f},          // arms and legs spread, belly down
    {TEXT("chute"),345,90,true,0.0f},          // hangs under a parachute
    {TEXT("tread"),436,54,true,0.0f},          // upright in the water, the head out
    {TEXT("crawl"),491,34,true,1.35f},          // on the surface, level
    {TEXT("dive"),526,46,true,1.3f},          // under water, level, frog kick
    {TEXT("wave"),573,60,true,0.0f},
    {TEXT("cheer"),634,44,true,0.0f},          // jumps, off the ground at frames 5..16
    {TEXT("dance"),679,108,true,0.0f},
    {TEXT("point"),788,70,true,0.0f},          // the arm is out from frame 15 to 56
    {TEXT("talk"),859,150,true,0.0f},
    {TEXT("drive"),1010,60,true,0.0f},          // hands on a wheel
    {TEXT("steer"),1071,31,false,0.0f},          // not for playing: frame 0 = wheel full left, 15 = straight, 30 = full right
    {TEXT("ride"),1103,90,true,0.0f},          // a passenger, holds on
    {TEXT("pockets"),1194,150,true,0.0f},
    {TEXT("hop"),1345,66,true,0.0f},
    {TEXT("stretch"),1412,84,false,0.0f},
    {TEXT("wipe"),1497,64,false,0.0f},
    {TEXT("skid"),1562,16,false,0.0f},
    {TEXT("balance"),1579,48,true,0.0f},
    {TEXT("hips"),1628,150,true,0.0f},
    {TEXT("clap"),1779,40,true,0.0f},
    {TEXT("kick"),1820,22,false,0.0f},
    {TEXT("whistle"),1843,30,false,0.0f},
    {TEXT("five"),1874,36,false,0.0f},          // clap at row 14
    {TEXT("hug"),1911,84,false,0.0f},          // holds from row 21 to 64
    {TEXT("duet"),1996,72,true,0.0f},          // face to face, both hands held: four beats; whoever is opposite runs 18 rows behind
    {TEXT("selfie"),2069,96,true,0.0f},          // the camera in his right hand, two fingers up
    {TEXT("toss"),2166,30,false,0.0f},          // with both hands: leaves them at row 12
    {TEXT("catch"),2197,30,false,0.0f},          // closes his hands at row 10, and stays with the ball in them
    {TEXT("shove"),2228,44,false,0.0f},          // pushes a swing: against it from row 8 to 22
    {TEXT("carry"),2273,60,true,0.0f},          // somebody on his back
    {TEXT("cling"),2334,60,true,0.0f},          // on somebody's back; the pivot under the seat, as in Ride
    {TEXT("thumb"),2395,48,false,0.0f},          // thumb up
    {TEXT("come"),2444,62,false,0.0f},          // come along!
    {TEXT("laugh"),2507,84,false,0.0f},
    {TEXT("peep"),2592,90,true,0.0f},          // counts with his hands over his eyes
    {TEXT("sneak"),2683,44,true,0.341f},          // on tiptoe
    {TEXT("tag"),2728,26,false,0.0f},          // the tap at row 9
    {TEXT("scoop"),2755,62,false,0.0f},          // snow from the ground; the ball is round at row 50
    {TEXT("heels"),2818,120,true,0.0f},          // hands behind his back, rocking on his heels
    {TEXT("arms"),2939,90,true,0.0f},          // swings his arms: waiting is boring
    {TEXT("scratch"),3030,84,false,0.0f},          // scratches his head, and then he knows
    {TEXT("peer"),3115,110,false,0.0f},          // a hand over his eyes: what is over there?
    {TEXT("squat"),3226,140,false,0.0f},          // on his haunches, a finger that dares to touch it
    {TEXT("shiver"),3367,96,true,0.0f},          // brrr: rubbing his arms
    {TEXT("drops"),3464,104,false,0.0f},          // a hand out: it rains, it snows
    {TEXT("plane"),3569,100,false,0.0f},          // arms wide: he is an aeroplane
    {TEXT("stone"),3670,70,false,0.0f},          // kicks a little stone away; off his foot at row 36
    {TEXT("guitar"),3741,120,false,0.0f},          // a guitar that is not there
};
constexpr int Rows=3862;
constexpr int JumpOff=7;                                  // frame of Jump in which the feet leave the ground
constexpr float Tall=130.0f;                         // cm, at scale 1
// Heights above the pivot, in cm at scale 1.
constexpr float WaterLine=90.0f;                     // Tread and Crawl: put the pivot this far BELOW the surface of the water
constexpr float BodyMiddle=65.0f;                    // Dive, Fall, Crawl: the middle of the body (turn and bank about this point)
constexpr float SeatHeight=25.0f;                    // Drive, Steer, Ride: the top of the seat
static const FVector3f WheelAt(0.0f,26.2f,59.0f);         // the middle of the steering wheel his hands hold, in the space of the mesh (he looks along +Y)
constexpr float WheelRadius=10.0f,WheelTilt=28.0f;       // cm, degrees away from upright
static const FVector3f ChuteGrip(17.5f,3.0f,120.5f);     // Chute: the left hand, the right one is at -X

struct FCharacter { const TCHAR* Id; const TCHAR* Dutch; const TCHAR* Mesh; FVector3f Low,High; float Tall; FClip Clips[int(ECast::Count)]; };
static const FCharacter Characters[]={
    {TEXT("kees"),TEXT("Opa Kees"),TEXT("/Game/Generated/Hero/Meshes/SM_char_kees.SM_char_kees"),FVector3f(-50.1f,-37.4f,-3.2f),FVector3f(50.1f,70.2f,216.2f),174.0f,
        {{TEXT("idle"),0,200,true,0.0f},{TEXT("talk"),201,168,true,0.0f},{TEXT("wave"),370,60,true,0.0f},{TEXT("cheer"),431,44,true,0.0f},{TEXT("walk"),476,34,true,0.95f},{TEXT("point"),511,70,true,0.0f}}},
    {TEXT("noor"),TEXT("Snelle Noor"),TEXT("/Game/Generated/Hero/Meshes/SM_char_noor.SM_char_noor"),FVector3f(-53.8f,-47.6f,-8.1f),FVector3f(74.7f,71.1f,241.5f),167.0f,
        {{TEXT("idle"),0,180,true,0.0f},{TEXT("talk"),181,150,true,0.0f},{TEXT("wave"),332,60,true,0.0f},{TEXT("cheer"),393,44,true,0.0f},{TEXT("walk"),438,29,true,1.3f},{TEXT("point"),468,70,true,0.0f}}},
    {TEXT("pim"),TEXT("Piloot Pim"),TEXT("/Game/Generated/Hero/Meshes/SM_char_pim.SM_char_pim"),FVector3f(-58.7f,-47.1f,-7.9f),FVector3f(56.3f,76.3f,226.1f),178.0f,
        {{TEXT("idle"),0,190,true,0.0f},{TEXT("talk"),191,150,true,0.0f},{TEXT("wave"),342,60,true,0.0f},{TEXT("cheer"),403,44,true,0.0f},{TEXT("walk"),448,31,true,1.2f},{TEXT("point"),480,70,true,0.0f}}},
    {TEXT("fenna"),TEXT("Brandweervrouw Fenna"),TEXT("/Game/Generated/Hero/Meshes/SM_char_fenna.SM_char_fenna"),FVector3f(-49.7f,-41.5f,-3.1f),FVector3f(46.2f,63.6f,207.4f),170.0f,
        {{TEXT("idle"),0,180,true,0.0f},{TEXT("talk"),181,150,true,0.0f},{TEXT("wave"),332,60,true,0.0f},{TEXT("cheer"),393,44,true,0.0f},{TEXT("walk"),438,30,true,1.22f},{TEXT("point"),469,70,true,0.0f}}},
    {TEXT("pluis"),TEXT("Professor Pluis"),TEXT("/Game/Generated/Hero/Meshes/SM_char_pluis.SM_char_pluis"),FVector3f(-54.7f,-44.3f,-8.1f),FVector3f(56.7f,74.2f,218.6f),172.0f,
        {{TEXT("idle"),0,160,true,0.0f},{TEXT("talk"),161,126,true,0.0f},{TEXT("wave"),288,50,true,0.0f},{TEXT("cheer"),339,44,true,0.0f},{TEXT("walk"),384,27,true,1.15f},{TEXT("point"),412,70,true,0.0f}}},
    {TEXT("rikkie"),TEXT("Rikkie Raket"),TEXT("/Game/Generated/Hero/Meshes/SM_char_rikkie.SM_char_rikkie"),FVector3f(-36.9f,-32.1f,-2.7f),FVector3f(35.5f,49.6f,156.9f),136.0f,
        {{TEXT("idle"),0,170,true,0.0f},{TEXT("talk"),171,138,true,0.0f},{TEXT("wave"),310,60,true,0.0f},{TEXT("cheer"),371,44,true,0.0f},{TEXT("walk"),416,25,true,1.05f},{TEXT("point"),442,70,true,0.0f}}},
    {TEXT("sanne"),TEXT("Duikster Sanne"),TEXT("/Game/Generated/Hero/Meshes/SM_char_sanne.SM_char_sanne"),FVector3f(-54.1f,-45.6f,-7.9f),FVector3f(50.4f,67.9f,210.2f),168.0f,
        {{TEXT("idle"),0,180,true,0.0f},{TEXT("talk"),181,150,true,0.0f},{TEXT("wave"),332,60,true,0.0f},{TEXT("cheer"),393,44,true,0.0f},{TEXT("walk"),438,30,true,1.2f},{TEXT("point"),469,70,true,0.0f}}},
};

// The pivot of an animal is the middle of its body; it looks along +Y, like the people. Lengths in metres: they have their real size.
// Water: how far the surface lies above the pivot when it plays its last clip upright (the dolphin's Nod). Ground: where its belly or feet are (below the pivot).
struct FAnimal { const TCHAR* Id; const TCHAR* Dutch; const TCHAR* Mesh; FVector3f Low,High; float Length,Water,Ground; int Count; FClip Clips[3]; };
static const FAnimal Animals[]={
    {TEXT("dolphin"),TEXT("Dolfijn"),TEXT("/Game/Generated/Hero/Meshes/SM_sea_dolphin.SM_sea_dolphin"),FVector3f(-48.8f,-131.7f,-119.1f),FVector3f(49.0f,124.3f,108.5f),2.6f,55.0f,0.0f,3,{{TEXT("swim"),0,36,true,3.0f},{TEXT("jump"),37,44,false,5.0f},{TEXT("nod"),82,72,true,0.0f}}},
    {TEXT("whale"),TEXT("Bultrug"),TEXT("/Game/Generated/Hero/Meshes/SM_sea_whale.SM_sea_whale"),FVector3f(-461.8f,-649.8f,-304.4f),FVector3f(462.0f,646.6f,153.8f),13.0f,0.0f,0.0f,1,{{TEXT("swim"),0,150,true,1.7f},{nullptr,0,1,true,0.f},{nullptr,0,1,true,0.f}}},
    {TEXT("turtle"),TEXT("Zeeschildpad"),TEXT("/Game/Generated/Hero/Meshes/SM_sea_turtle.SM_sea_turtle"),FVector3f(-78.3f,-59.1f,-41.6f),FVector3f(78.3f,67.0f,30.5f),1.1f,0.0f,0.0f,1,{{TEXT("swim"),0,78,true,0.7f},{nullptr,0,1,true,0.f},{nullptr,0,1,true,0.f}}},
    {TEXT("clown"),TEXT("Anemoonvis"),TEXT("/Game/Generated/Hero/Meshes/SM_sea_clown.SM_sea_clown"),FVector3f(-4.9f,-7.0f,-5.0f),FVector3f(4.7f,7.4f,5.4f),0.115f,0.0f,0.0f,1,{{TEXT("swim"),0,16,true,0.35f},{nullptr,0,1,true,0.f},{nullptr,0,1,true,0.f}}},
    {TEXT("tang"),TEXT("Doktersvis"),TEXT("/Game/Generated/Hero/Meshes/SM_sea_tang.SM_sea_tang"),FVector3f(-7.3f,-13.2f,-8.5f),FVector3f(7.0f,14.4f,9.2f),0.25f,0.0f,0.0f,1,{{TEXT("swim"),0,18,true,0.8f},{nullptr,0,1,true,0.f},{nullptr,0,1,true,0.f}}},
    {TEXT("butterfly"),TEXT("Koraalvlinder"),TEXT("/Game/Generated/Hero/Meshes/SM_sea_butterfly.SM_sea_butterfly"),FVector3f(-5.3f,-10.8f,-8.3f),FVector3f(5.0f,11.3f,9.0f),0.19f,0.0f,0.0f,1,{{TEXT("swim"),0,20,true,0.5f},{nullptr,0,1,true,0.f},{nullptr,0,1,true,0.f}}},
    {TEXT("manta"),TEXT("Reuzenmanta"),TEXT("/Game/Generated/Hero/Meshes/SM_sea_manta.SM_sea_manta"),FVector3f(-216.2f,-196.6f,-64.9f),FVector3f(216.2f,113.3f,82.6f),2.0f,0.0f,0.0f,1,{{TEXT("swim"),0,96,true,1.5f},{nullptr,0,1,true,0.f},{nullptr,0,1,true,0.f}}},
    {TEXT("crab"),TEXT("Krab"),TEXT("/Game/Generated/Hero/Meshes/SM_sea_crab.SM_sea_crab"),FVector3f(-21.3f,-13.5f,-7.4f),FVector3f(21.2f,20.0f,16.1f),0.14f,0.0f,-5.8f,2,{{TEXT("idle"),0,120,true,0.0f},{TEXT("walk"),121,20,true,0.12f},{nullptr,0,1,true,0.f}}},
    {TEXT("seal"),TEXT("Zeehond"),TEXT("/Game/Generated/Hero/Meshes/SM_sea_seal.SM_sea_seal"),FVector3f(-39.0f,-95.1f,-32.9f),FVector3f(39.0f,86.1f,38.5f),1.75f,0.0f,-20.5f,2,{{TEXT("idle"),0,180,true,0.0f},{TEXT("swim"),181,48,true,1.8f},{nullptr,0,1,true,0.f}}},
    {TEXT("shark"),TEXT("Haai"),TEXT("/Game/Generated/Hero/Meshes/SM_sea_shark.SM_sea_shark"),FVector3f(-71.2f,-141.2f,-67.0f),FVector3f(74.6f,131.2f,80.4f),2.6f,0.0f,0.0f,2,{{TEXT("swim"),0,54,true,1.4f},{TEXT("roll"),55,216,false,1.4f},{nullptr,0,1,true,0.f}}},
    {TEXT("whaleshark"),TEXT("Walvishaai"),TEXT("/Game/Generated/Hero/Meshes/SM_sea_whaleshark.SM_sea_whaleshark"),FVector3f(-248.6f,-470.7f,-99.3f),FVector3f(242.2f,452.5f,195.9f),9.0f,0.0f,0.0f,1,{{TEXT("swim"),0,126,true,1.3f},{nullptr,0,1,true,0.f},{nullptr,0,1,true,0.f}}},
    {TEXT("hammerhead"),TEXT("Hamerhaai"),TEXT("/Game/Generated/Hero/Meshes/SM_sea_hammerhead.SM_sea_hammerhead"),FVector3f(-69.3f,-140.2f,-32.2f),FVector3f(69.1f,137.7f,67.1f),2.7f,0.0f,0.0f,1,{{TEXT("swim"),0,54,true,1.4f},{nullptr,0,1,true,0.f},{nullptr,0,1,true,0.f}}},
};

// Good colours to choose from (linear).
static const FLinearColor SkinColours[]={FLinearColor(0.9331f,0.6559f,0.5071f),FLinearColor(0.8481f,0.5071f,0.3424f),FLinearColor(0.7678f,0.42f,0.2633f),FLinearColor(0.6038f,0.2957f,0.1549f),FLinearColor(0.448f,0.196f,0.089f),FLinearColor(0.3424f,0.1329f,0.0593f),FLinearColor(0.1706f,0.0593f,0.0245f),FLinearColor(0.089f,0.0331f,0.0153f)};
static const FLinearColor HairColours[]={FLinearColor(0.006f,0.0044f,0.0049f),FLinearColor(0.0331f,0.0134f,0.0066f),FLinearColor(0.1065f,0.0331f,0.0116f),FLinearColor(0.233f,0.0509f,0.01f),FLinearColor(0.5225f,0.0732f,0.01f),FLinearColor(0.7484f,0.3931f,0.0732f),FLinearColor(0.89f,0.6739f,0.2738f),FLinearColor(0.022f,0.1706f,0.6921f),FLinearColor(0.0331f,0.42f,0.1473f),FLinearColor(0.8276f,0.1065f,0.3424f),FLinearColor(0.214f,0.0732f,0.5705f)};
static const FLinearColor EyesColours[]={FLinearColor(0.022f,0.1065f,0.3185f),FLinearColor(0.0331f,0.1789f,0.448f),FLinearColor(0.0397f,0.1789f,0.0637f),FLinearColor(0.1065f,0.047f,0.0134f),FLinearColor(0.0397f,0.0134f,0.006f),FLinearColor(0.1473f,0.1789f,0.214f)};
static const FLinearColor ClothColours[]={FLinearColor(0.7106f,0.0174f,0.0134f),FLinearColor(0.89f,0.1706f,0.0072f),FLinearColor(0.9331f,0.5705f,0.0134f),FLinearColor(0.1329f,0.448f,0.0331f),FLinearColor(0.01f,0.214f,0.0946f),FLinearColor(0.01f,0.3185f,0.448f),FLinearColor(0.0174f,0.1329f,0.5705f),FLinearColor(0.022f,0.0331f,0.1789f),FLinearColor(0.1789f,0.055f,0.42f),FLinearColor(0.8689f,0.1789f,0.3931f),FLinearColor(0.1473f,0.055f,0.022f),FLinearColor(0.89f,0.89f,0.8481f),FLinearColor(0.2633f,0.2846f,0.3185f),FLinearColor(0.01f,0.01f,0.0134f)};

static_assert(UE_ARRAY_COUNT(Heads)==int(EHead::Count)&&UE_ARRAY_COUNT(Outfits)==int(EOutfit::Count)&&UE_ARRAY_COUNT(Hats)==int(EHat::Count),"IslandHero: parts");
static_assert(UE_ARRAY_COUNT(Clips)==int(EClip::Count)&&UE_ARRAY_COUNT(Characters)==int(ECharacter::Count)&&UE_ARRAY_COUNT(Animals)==int(EAnimal::Count),"IslandHero: clips");
}
