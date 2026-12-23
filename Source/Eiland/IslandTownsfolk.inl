// Made by Tools/hero/town.py (blender -b --python Tools/hero/build.py). Do not edit by hand.
// The people of the town: who there are, and the rows of their movements (the same for a man, a woman and a child but for the numbers).
#pragma once
#include "CoreMinimal.h"

namespace IslandTown
{
enum class EDo : uint8 { Idle, Stand, Hips, Talk, Phone, Photo, Eat, Wave, Cheer, Clap, Dance, Point, Hop, Walk, Jog, Push, Sit, Sittalk, Scatter, Swing, Kick, Pedal, Skate, Seatdrive, Seatride, Brolly, Brollystand, Juggle, Strum, Bow, Soap, Rug, Kite, Count };
enum class ERole : uint8 { Town, Fan, Jog, Baker, Bike, Post, Build, Photo, West, Farm, Kerst };
struct FRows { int16 First,Frames; bool Loop; float Speed; };                 // metres a second at size 1
static const FRows Rows[3][int(EDo::Count)]={
    {{0,180,true,0.0f},{181,170,true,0.0f},{352,150,true,0.0f},{503,150,true,0.0f},{654,160,true,0.0f},{815,150,true,0.0f},{966,130,true,0.0f},{1097,60,true,0.0f},{1158,44,true,0.0f},{1203,40,true,0.0f},{1244,108,true,0.0f},{1353,70,true,0.0f},{1424,66,true,0.0f},{1491,31,true,1.18f},{1523,21,true,2.55f},{1545,32,true,1.05f},{1578,160,true,0.0f},{1739,140,true,0.0f},{1880,100,true,0.0f},{1981,72,true,0.0f},{2054,22,false,0.0f},{2077,30,true,0.0f},{2108,48,true,0.0f},{2157,120,true,0.0f},{2278,170,true,0.0f},{2449,31,true,1.18f},{2481,170,true,0.0f},{2652,180,true,0.0f},{2833,144,true,0.0f},{2978,66,false,0.0f},{3045,156,true,0.0f},{3202,168,true,0.0f},{3371,150,true,0.0f}},
    {{0,180,true,0.0f},{181,170,true,0.0f},{352,150,true,0.0f},{503,150,true,0.0f},{654,160,true,0.0f},{815,150,true,0.0f},{966,130,true,0.0f},{1097,60,true,0.0f},{1158,44,true,0.0f},{1203,40,true,0.0f},{1244,108,true,0.0f},{1353,70,true,0.0f},{1424,66,true,0.0f},{1491,31,true,1.18f},{1523,21,true,2.55f},{1545,32,true,1.05f},{1578,160,true,0.0f},{1739,140,true,0.0f},{1880,100,true,0.0f},{1981,72,true,0.0f},{2054,22,false,0.0f},{2077,30,true,0.0f},{2108,48,true,0.0f},{2157,120,true,0.0f},{2278,170,true,0.0f},{2449,31,true,1.18f},{2481,170,true,0.0f},{2652,180,true,0.0f},{2833,144,true,0.0f},{2978,66,false,0.0f},{3045,156,true,0.0f},{3202,168,true,0.0f},{3371,150,true,0.0f}},
    {{0,180,true,0.0f},{181,170,true,0.0f},{352,150,true,0.0f},{503,150,true,0.0f},{654,160,true,0.0f},{815,150,true,0.0f},{966,130,true,0.0f},{1097,60,true,0.0f},{1158,44,true,0.0f},{1203,40,true,0.0f},{1244,108,true,0.0f},{1353,70,true,0.0f},{1424,66,true,0.0f},{1491,25,true,1.05f},{1517,21,true,2.04f},{1539,32,true,0.945f},{1572,160,true,0.0f},{1733,140,true,0.0f},{1874,100,true,0.0f},{1975,72,true,0.0f},{2048,22,false,0.0f},{2071,30,true,0.0f},{2102,48,true,0.0f},{2151,120,true,0.0f},{2272,170,true,0.0f},{2443,25,true,1.05f},{2469,170,true,0.0f},{2640,180,true,0.0f},{2821,144,true,0.0f},{2966,66,false,0.0f},{3033,156,true,0.0f},{3190,168,true,0.0f},{3359,150,true,0.0f}},
};
struct FPerson { const TCHAR* Mesh; uint8 Rig; ERole Role; float Tall; };       // Rig: 0 man, 1 woman, 2 child
static const FPerson People[]={
    {TEXT("/Game/Generated/Hero/Meshes/SM_town_lotte.SM_town_lotte"),2,ERole::Town,1.3f},
    {TEXT("/Game/Generated/Hero/Meshes/SM_town_sem.SM_town_sem"),2,ERole::Town,1.3f},
    {TEXT("/Game/Generated/Hero/Meshes/SM_town_emma.SM_town_emma"),2,ERole::Town,1.3f},
    {TEXT("/Game/Generated/Hero/Meshes/SM_town_daan.SM_town_daan"),2,ERole::Town,1.3f},
    {TEXT("/Game/Generated/Hero/Meshes/SM_town_mila.SM_town_mila"),2,ERole::Town,1.3f},
    {TEXT("/Game/Generated/Hero/Meshes/SM_town_bram.SM_town_bram"),2,ERole::Fan,1.3f},
    {TEXT("/Game/Generated/Hero/Meshes/SM_town_zoey.SM_town_zoey"),2,ERole::Town,1.3f},
    {TEXT("/Game/Generated/Hero/Meshes/SM_town_sofie.SM_town_sofie"),1,ERole::Town,1.68f},
    {TEXT("/Game/Generated/Hero/Meshes/SM_town_amira.SM_town_amira"),1,ERole::Town,1.68f},
    {TEXT("/Game/Generated/Hero/Meshes/SM_town_roos.SM_town_roos"),1,ERole::Jog,1.68f},
    {TEXT("/Game/Generated/Hero/Meshes/SM_town_oma.SM_town_oma"),1,ERole::Town,1.68f},
    {TEXT("/Game/Generated/Hero/Meshes/SM_town_yara.SM_town_yara"),1,ERole::Town,1.68f},
    {TEXT("/Game/Generated/Hero/Meshes/SM_town_eva.SM_town_eva"),1,ERole::Town,1.68f},
    {TEXT("/Game/Generated/Hero/Meshes/SM_town_bakker.SM_town_bakker"),1,ERole::Baker,1.68f},
    {TEXT("/Game/Generated/Hero/Meshes/SM_town_noa.SM_town_noa"),1,ERole::Bike,1.68f},
    {TEXT("/Game/Generated/Hero/Meshes/SM_town_fien.SM_town_fien"),1,ERole::Fan,1.68f},
    {TEXT("/Game/Generated/Hero/Meshes/SM_town_tom.SM_town_tom"),0,ERole::Town,1.76f},
    {TEXT("/Game/Generated/Hero/Meshes/SM_town_karim.SM_town_karim"),0,ERole::Town,1.76f},
    {TEXT("/Game/Generated/Hero/Meshes/SM_town_opa.SM_town_opa"),0,ERole::Town,1.76f},
    {TEXT("/Game/Generated/Hero/Meshes/SM_town_post.SM_town_post"),0,ERole::Post,1.76f},
    {TEXT("/Game/Generated/Hero/Meshes/SM_town_bouw.SM_town_bouw"),0,ERole::Build,1.76f},
    {TEXT("/Game/Generated/Hero/Meshes/SM_town_luuk.SM_town_luuk"),0,ERole::Jog,1.76f},
    {TEXT("/Game/Generated/Hero/Meshes/SM_town_henk.SM_town_henk"),0,ERole::Fan,1.76f},
    {TEXT("/Game/Generated/Hero/Meshes/SM_town_toer.SM_town_toer"),0,ERole::Photo,1.76f},
    {TEXT("/Game/Generated/Hero/Meshes/SM_town_jay.SM_town_jay"),0,ERole::Town,1.76f},
    {TEXT("/Game/Generated/Hero/Meshes/SM_town_cowboy.SM_town_cowboy"),0,ERole::West,1.76f},
    {TEXT("/Game/Generated/Hero/Meshes/SM_town_sheriff.SM_town_sheriff"),0,ERole::West,1.76f},
    {TEXT("/Game/Generated/Hero/Meshes/SM_town_dame.SM_town_dame"),1,ERole::West,1.68f},
    {TEXT("/Game/Generated/Hero/Meshes/SM_town_boer.SM_town_boer"),0,ERole::Farm,1.76f},
    {TEXT("/Game/Generated/Hero/Meshes/SM_town_piet.SM_town_piet"),0,ERole::Town,1.76f},
    {TEXT("/Game/Generated/Hero/Meshes/SM_town_kerstman.SM_town_kerstman"),0,ERole::Kerst,1.76f},
    {TEXT("/Game/Generated/Hero/Meshes/SM_town_elfpip.SM_town_elfpip"),2,ERole::Kerst,1.3f},
    {TEXT("/Game/Generated/Hero/Meshes/SM_town_elfsaar.SM_town_elfsaar"),2,ERole::Kerst,1.3f},
    {TEXT("/Game/Generated/Hero/Meshes/SM_town_elfjip.SM_town_elfjip"),2,ERole::Kerst,1.3f},
    {TEXT("/Game/Generated/Hero/Meshes/SM_town_directeur.SM_town_directeur"),0,ERole::Kerst,1.76f},
    {TEXT("/Game/Generated/Hero/Meshes/SM_town_clown.SM_town_clown"),0,ERole::Kerst,1.76f},
    {TEXT("/Game/Generated/Hero/Meshes/SM_town_clownin.SM_town_clownin"),1,ERole::Kerst,1.68f},
};
enum class EHold : uint8 { Phone, Ice, Camera, Cup, Bag, Brolly, Wol, Das, Guitar, Hoop, Count };
struct FHold { const TCHAR* Mesh; uint8 Rig; EHold What; };
static const FHold Holds[]={
    {TEXT("/Game/Generated/Hero/Meshes/SM_hold_man_phone.SM_hold_man_phone"),0,EHold::Phone},
    {TEXT("/Game/Generated/Hero/Meshes/SM_hold_man_ice.SM_hold_man_ice"),0,EHold::Ice},
    {TEXT("/Game/Generated/Hero/Meshes/SM_hold_woman_phone.SM_hold_woman_phone"),1,EHold::Phone},
    {TEXT("/Game/Generated/Hero/Meshes/SM_hold_woman_ice.SM_hold_woman_ice"),1,EHold::Ice},
    {TEXT("/Game/Generated/Hero/Meshes/SM_hold_child_phone.SM_hold_child_phone"),2,EHold::Phone},
    {TEXT("/Game/Generated/Hero/Meshes/SM_hold_child_ice.SM_hold_child_ice"),2,EHold::Ice},
    {TEXT("/Game/Generated/Hero/Meshes/SM_hold_man_camera.SM_hold_man_camera"),0,EHold::Camera},
    {TEXT("/Game/Generated/Hero/Meshes/SM_hold_man_cup.SM_hold_man_cup"),0,EHold::Cup},
    {TEXT("/Game/Generated/Hero/Meshes/SM_hold_woman_cup.SM_hold_woman_cup"),1,EHold::Cup},
    {TEXT("/Game/Generated/Hero/Meshes/SM_hold_woman_bag.SM_hold_woman_bag"),1,EHold::Bag},
    {TEXT("/Game/Generated/Hero/Meshes/SM_hold_man_bag.SM_hold_man_bag"),0,EHold::Bag},
    {TEXT("/Game/Generated/Hero/Meshes/SM_hold_woman_camera.SM_hold_woman_camera"),1,EHold::Camera},
    {TEXT("/Game/Generated/Hero/Meshes/SM_hold_man_brolly.SM_hold_man_brolly"),0,EHold::Brolly},
    {TEXT("/Game/Generated/Hero/Meshes/SM_hold_woman_brolly.SM_hold_woman_brolly"),1,EHold::Brolly},
    {TEXT("/Game/Generated/Hero/Meshes/SM_hold_child_brolly.SM_hold_child_brolly"),2,EHold::Brolly},
    {TEXT("/Game/Generated/Hero/Meshes/SM_hold_man_wol.SM_hold_man_wol"),0,EHold::Wol},
    {TEXT("/Game/Generated/Hero/Meshes/SM_hold_man_das.SM_hold_man_das"),0,EHold::Das},
    {TEXT("/Game/Generated/Hero/Meshes/SM_hold_woman_wol.SM_hold_woman_wol"),1,EHold::Wol},
    {TEXT("/Game/Generated/Hero/Meshes/SM_hold_woman_das.SM_hold_woman_das"),1,EHold::Das},
    {TEXT("/Game/Generated/Hero/Meshes/SM_hold_child_wol.SM_hold_child_wol"),2,EHold::Wol},
    {TEXT("/Game/Generated/Hero/Meshes/SM_hold_child_das.SM_hold_child_das"),2,EHold::Das},
    {TEXT("/Game/Generated/Hero/Meshes/SM_hold_man_guitar.SM_hold_man_guitar"),0,EHold::Guitar},
    {TEXT("/Game/Generated/Hero/Meshes/SM_hold_woman_hoop.SM_hold_woman_hoop"),1,EHold::Hoop},
};
enum class EGear : uint8 { Pram, Bike, Bikered, Terrace, Icecart, Swing, Swingseat, Board, Stage, Postbag, Count };
static const TCHAR* const Gear[]={
    TEXT("/Game/Generated/Hero/Meshes/SM_gear_pram.SM_gear_pram"),
    TEXT("/Game/Generated/Hero/Meshes/SM_gear_bike.SM_gear_bike"),
    TEXT("/Game/Generated/Hero/Meshes/SM_gear_bikered.SM_gear_bikered"),
    TEXT("/Game/Generated/Hero/Meshes/SM_gear_terrace.SM_gear_terrace"),
    TEXT("/Game/Generated/Hero/Meshes/SM_gear_icecart.SM_gear_icecart"),
    TEXT("/Game/Generated/Hero/Meshes/SM_gear_swing.SM_gear_swing"),
    TEXT("/Game/Generated/Hero/Meshes/SM_gear_swingseat.SM_gear_swingseat"),
    TEXT("/Game/Generated/Hero/Meshes/SM_gear_board.SM_gear_board"),
    TEXT("/Game/Generated/Hero/Meshes/SM_gear_stage.SM_gear_stage"),
    TEXT("/Game/Generated/Hero/Meshes/SM_gear_postbag.SM_gear_postbag"),
};
constexpr float Bench=0.42f;             // the height of a seat, in metres
}
