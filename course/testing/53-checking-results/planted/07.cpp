// Lesson 53's planted bug 07. Read it after the judge has named it, not before: your tests are meant to find it.
// It never writes 255: the curve is held just below 1 (planted/tonemap07.comp in PlantedSpirv.hpp).
#include "PlantedSpirv.hpp"
#define FRG_STATS_TONEMAP ::FRG::Stats::k_tonemap07_comp
#include "../subject/ImageStats.cpp"
