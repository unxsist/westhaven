// Made by Tools/pet/dog.py. Do not edit by hand.
// The skeleton of the dog as it stands: the parent of each bone and its joint, metres; it looks at -Y, its left is +X.
enum class Bone : int { Hips, Loin, Chest, Neck, Nape, Head, Jaw, Tongue, EarL, EarR, TipL, TipR, LidL, LidR, Tail1, Tail2, Tail3, Tail4, Tail5, BladeL, ArmL, ForeL, HandL, ThighL, ShinL, HockL, ToesL, BladeR, ArmR, ForeR, HandR, ThighR, ShinR, HockR, ToesR, Count };
struct Joint { int parent; double x,y,z; };
constexpr Joint Joints[]={
    {-1,0.0000,0.2000,0.4700},   // hips
    {0,0.0000,0.0950,0.4850},   // loin
    {1,0.0000,-0.0400,0.4850},   // chest
    {2,0.0000,-0.1850,0.5150},   // neck
    {3,0.0000,-0.2550,0.5900},   // nape
    {4,0.0000,-0.3150,0.6650},   // head
    {5,0.0000,-0.3850,0.6480},   // jaw
    {6,0.0000,-0.4400,0.6400},   // tongue
    {5,0.0580,-0.3350,0.7450},   // ear_l
    {5,-0.0580,-0.3350,0.7450},   // ear_r
    {8,0.0900,-0.3350,0.7050},   // tip_l
    {9,-0.0900,-0.3350,0.7050},   // tip_r
    {5,0.0410,-0.4270,0.7100},   // lid_l
    {5,-0.0410,-0.4270,0.7100},   // lid_r
    {0,0.0000,0.2850,0.5000},   // tail1
    {14,0.0000,0.3350,0.5250},   // tail2
    {15,0.0000,0.3900,0.5580},   // tail3
    {16,0.0000,0.4400,0.6000},   // tail4
    {17,0.0000,0.4850,0.6520},   // tail5
    {2,0.0620,-0.1400,0.4900},   // blade_l
    {19,0.0780,-0.2000,0.3650},   // arm_l
    {20,0.0780,-0.1220,0.2620},   // fore_l
    {21,0.0740,-0.1350,0.0850},   // hand_l
    {0,0.0660,0.2050,0.4300},   // thigh_l
    {23,0.0780,0.1350,0.2750},   // shin_l
    {24,0.0760,0.2550,0.1550},   // hock_l
    {25,0.0740,0.2360,0.0400},   // toes_l
    {2,-0.0620,-0.1400,0.4900},   // blade_r
    {27,-0.0780,-0.2000,0.3650},   // arm_r
    {28,-0.0780,-0.1220,0.2620},   // fore_r
    {29,-0.0740,-0.1350,0.0850},   // hand_r
    {0,-0.0660,0.2050,0.4300},   // thigh_r
    {31,-0.0780,0.1350,0.2750},   // shin_r
    {32,-0.0760,0.2550,0.1550},   // hock_r
    {33,-0.0740,0.2360,0.0400},   // toes_r
};
constexpr int Breeds=6;
constexpr const char* BreedId[]={"pet_golden","pet_collie","pet_husky","pet_spots","pet_choco","pet_patch"};
