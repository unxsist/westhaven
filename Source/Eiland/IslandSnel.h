// Quick lengths for the files that work out the land. Include it after everything else, and end the file with `#undef hypot`.
// The library's hypot is careful with numbers of three hundred digits and ten times as slow; the land is asked for ten million places before the first picture, and in every step of every ride.
#pragma once
#include <cmath>
namespace island { inline double Both(double a,double b) { return a*a+b*b; } }
#define hypot(a,b) sqrt(island::Both((a),(b)))
