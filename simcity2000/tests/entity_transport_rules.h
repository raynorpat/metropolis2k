#pragma once
#include "sim/OriginalTables.h"
// Deliberately distinct fixture rules, not copies of original lookup bytes.
inline sc2k::sim::EntityTransportTables SyntheticRules()
{
    return {{-2,3,0,0},{0,0,-2,3},{0,3,0,-2},{-2,0,3,0},{-65,301,-511,32767},{300,-1000,513,-32768},{1,2,3,0},{3,2,0,1},{2,-2,0,0},{0,0,2,-2}};
}
