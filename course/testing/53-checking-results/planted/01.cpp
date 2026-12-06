// Lesson 53's planted bug 01. Read it after the judge has named it, not before: your tests are meant to find it.
// It truncates each code instead of rounding it: one shader of ImageStats replaced (planted/tonemap01.comp in PlantedSpirv.hpp).
#include "PlantedSpirv.hpp"
#define FRG_STATS_TONEMAP ::FRG::Stats::k_tonemap01_comp
#include "../subject/ImageStats.cpp"
