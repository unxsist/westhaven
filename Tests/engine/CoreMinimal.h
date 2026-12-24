// Just enough of the engine's own names to play IslandGang.inl without it: only for Tests/Gang.cpp.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#define TEXT(x) x
using TCHAR=char; using int8=std::int8_t; using uint8=std::uint8_t; using int16=std::int16_t; using uint16=std::uint16_t; using uint32=std::uint32_t; using int32=std::int32_t;
#define PI 3.1415926535897932
#define UE_ARRAY_COUNT(a) (sizeof(a)/sizeof((a)[0]))
struct FMath {
    template<class T> static T Max(T a,T b) { return a>b?a:b; }
    template<class T> static T Min(T a,T b) { return a<b?a:b; }
    template<class T> static T Clamp(T v,T a,T b) { return v<a?a:v>b?b:v; }
    template<class T> static T Abs(T v) { return v<0?-v:v; }
    template<class T> static T Lerp(T a,T b,float k) { return a+(b-a)*k; }
    static double Lerp(double a,double b,double k) { return a+(b-a)*k; }
    static double Fmod(double a,double b) { return std::fmod(a,b); }
    static double Frac(double a) { return a-std::floor(a); }
    static int FloorToInt(double a) { return int(std::floor(a)); }
    static int CeilToInt(double a) { return int(std::ceil(a)); }
    static double FloorToDouble(double a) { return std::floor(a); }
    static double SmoothStep(double a,double b,double v) { const double t=Clamp((v-a)/(b-a),0.,1.); return t*t*(3.-2.*t); }
    static float SmoothStep(float a,float b,float v) { return float(SmoothStep(double(a),double(b),double(v))); }
    static double Exp(double a) { return std::exp(a); } static double Sin(double a) { return std::sin(a); } static double Cos(double a) { return std::cos(a); } static double Sqrt(double a) { return std::sqrt(a); }
    static float Sqrt(float a) { return std::sqrt(a); } static float Atan2(float a,float b) { return std::atan2(a,b); } static double Square(double a) { return a*a; }
    static double DegreesToRadians(double a) { return a*PI/180.; } static double RadiansToDegrees(double a) { return a*180./PI; }
};
struct FVector3f {
    float X=0.f,Y=0.f,Z=0.f;
    FVector3f()=default; explicit constexpr FVector3f(float a):X(a),Y(a),Z(a) {} constexpr FVector3f(float a,float b,float c):X(a),Y(b),Z(c) {}
    float operator[](int i) const { return i==0?X:i==1?Y:Z; } float& operator[](int i) { return i==0?X:i==1?Y:Z; } FVector3f operator-() const { return {-X,-Y,-Z}; }
    static const FVector3f ZeroVector;
    FVector3f operator+(const FVector3f& o) const { return {X+o.X,Y+o.Y,Z+o.Z}; } FVector3f operator-(const FVector3f& o) const { return {X-o.X,Y-o.Y,Z-o.Z}; }
    FVector3f operator*(float k) const { return {X*k,Y*k,Z*k}; } FVector3f operator/(float k) const { return *this*(1.f/k); }
    FVector3f& operator+=(const FVector3f& o) { *this=*this+o; return *this; } FVector3f& operator*=(float k) { *this=*this*k; return *this; }
    float operator|(const FVector3f& o) const { return X*o.X+Y*o.Y+Z*o.Z; } FVector3f operator^(const FVector3f& o) const { return {Y*o.Z-Z*o.Y,Z*o.X-X*o.Z,X*o.Y-Y*o.X}; }
    float Size() const { return std::sqrt(*this|*this); } bool Normalize() { const float s=Size(); if(s<1.e-6f) return false; *this*=1.f/s; return true; }
    static float Dist(const FVector3f& a,const FVector3f& b) { return (a-b).Size(); }
};
inline const FVector3f FVector3f::ZeroVector{0.f,0.f,0.f};
struct FQuat4f {
    float X=0.f,Y=0.f,Z=0.f,W=1.f;
    FQuat4f()=default; FQuat4f(float a,float b,float c,float d):X(a),Y(b),Z(c),W(d) {} FQuat4f(const FVector3f& a,float r):X(a.X*std::sin(r*.5f)),Y(a.Y*std::sin(r*.5f)),Z(a.Z*std::sin(r*.5f)),W(std::cos(r*.5f)) {}
    float operator|(const FQuat4f& o) const { return X*o.X+Y*o.Y+Z*o.Z+W*o.W; }
    void Normalize() { const float s=1.f/std::sqrt(*this|*this); X*=s; Y*=s; Z*=s; W*=s; }
    FQuat4f operator*(const FQuat4f& b) const { const auto& a=*this; return {a.W*b.X+a.X*b.W+a.Y*b.Z-a.Z*b.Y,a.W*b.Y-a.X*b.Z+a.Y*b.W+a.Z*b.X,a.W*b.Z+a.X*b.Y-a.Y*b.X+a.Z*b.W,a.W*b.W-a.X*b.X-a.Y*b.Y-a.Z*b.Z}; }
    FQuat4f Inverse() const { return {-X,-Y,-Z,W}; }
    FVector3f RotateVector(const FVector3f& v) const { const FVector3f u(X,Y,Z),t=(u^v)*2.f; return v+t*W+(u^t); }
    static FQuat4f FindBetweenVectors(const FVector3f& a,const FVector3f& b) { const float n=std::sqrt((a|a)*(b|b)),w=n+(a|b); FVector3f c=a^b; if(w<1.e-6f*n) return FQuat4f(0.f,0.f,1.f,0.f); FQuat4f q(c.X,c.Y,c.Z,w); q.Normalize(); return q; }
};
struct FLinearColor { float R=0.f,G=0.f,B=0.f,A=1.f; constexpr FLinearColor(float r=1.f,float g=1.f,float b=1.f,float a=1.f):R(r),G(g),B(b),A(a) {} static const FLinearColor White; };
inline const FLinearColor FLinearColor::White{};
