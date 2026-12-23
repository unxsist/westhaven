// Made by Tools/stadion/spelers.py. Do not edit by hand.
// The two teams of the stadium: who there are, and the rows of their movements (30 a second).
#pragma once
#include "CoreMinimal.h"

namespace IslandSpelers
{
enum class EPas : uint8 { Sta, Loop, Draf, Sprint, Achteruit, Pass, Schot, Kop, Omhaal, Sliding, Duik, Lig, Vast, Gooi, Juich, Kring, Knie, Klap, Zwaai, Wijs, Rek, Koprol, Beker, Hoog, Buig, Keeper, Dans, Drumrust, Drumr, Druml, Schaats, Glij, Toets, Zing, Passl, Schotl, Count };
struct FRows { int16 First,Frames; bool Loop; float Speed; };                 // metres a second
static const FRows Rows[int(EPas::Count)]={
    {0,120,true,0.0f},          // sta
    {121,26,true,1.02f},          // loop
    {148,18,true,2.9f},          // draf
    {167,15,true,5.2f},          // sprint
    {183,20,true,2.2f},          // achteruit
    {204,14,false,0.0f},          // pass
    {219,22,false,0.0f},          // schot
    {242,20,false,0.0f},          // kop
    {263,48,false,0.0f},          // omhaal
    {312,35,false,0.0f},          // sliding
    {348,14,false,0.0f},          // duik
    {363,60,true,0.0f},          // lig
    {424,90,true,0.0f},          // vast
    {515,18,false,0.0f},          // gooi
    {534,44,true,0.0f},          // juich
    {579,32,true,0.0f},          // kring
    {612,66,false,0.0f},          // knie
    {679,40,true,0.0f},          // klap
    {720,60,true,0.0f},          // zwaai
    {781,70,true,0.0f},          // wijs
    {852,84,false,0.0f},          // rek
    {937,45,false,0.0f},          // koprol
    {983,44,true,0.0f},          // beker
    {1028,36,true,0.0f},          // hoog
    {1065,62,false,0.0f},          // buig
    {1128,60,true,0.0f},          // keeper
    {1189,108,true,0.0f},          // dans
    {1298,64,true,0.0f},          // drumrust
    {1363,11,false,0.0f},          // drumr
    {1375,11,false,0.0f},          // druml
    {1387,44,true,4.2f},          // schaats
    {1432,70,true,0.0f},          // glij
    {1503,64,true,0.0f},          // toets
    {1568,128,true,0.0f},          // zing
    {1697,14,false,0.0f},          // passl
    {1712,22,false,0.0f},          // schotl
};
struct FKind { const TCHAR* Mesh; bool bKeeper; };
static const FKind Kinds[]={
    {TEXT("/Game/Stadion/Meshes/SM_s_noor.SM_s_noor"),false},
    {TEXT("/Game/Stadion/Meshes/SM_s_sami.SM_s_sami"),false},
    {TEXT("/Game/Stadion/Meshes/SM_s_jayden.SM_s_jayden"),false},
    {TEXT("/Game/Stadion/Meshes/SM_s_lisa.SM_s_lisa"),false},
    {TEXT("/Game/Stadion/Meshes/SM_s_teun.SM_s_teun"),false},
    {TEXT("/Game/Stadion/Meshes/SM_s_kim.SM_s_kim"),false},
    {TEXT("/Game/Stadion/Meshes/SM_s_zoe.SM_s_zoe"),false},
    {TEXT("/Game/Stadion/Meshes/SM_s_daan.SM_s_daan"),false},
    {TEXT("/Game/Stadion/Meshes/SM_s_keep.SM_s_keep"),true},
    {TEXT("/Game/Stadion/Meshes/SM_s_keepster.SM_s_keepster"),true},
};
}
