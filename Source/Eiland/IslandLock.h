// How far the front wheels go round while a ride stands still, as a share of what they do in the others.
#pragma once
#include <cstring>

namespace island
{
// The bars of the big motorbikes go round less: a young child on that saddle has to let go of the far grip otherwise.
inline double LockOf(const char* id)
{
    for(const char* less:{"Motor","Scooter","Zijspan"}) if(id && !std::strcmp(id,less)) return .5;
    return 1.;
}
}
