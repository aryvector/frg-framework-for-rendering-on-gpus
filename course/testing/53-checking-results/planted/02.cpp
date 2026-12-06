// Lesson 53's planted bug 02. Read it after the judge has named it, not before: your tests are meant to find it.
// It applies the exposure after the curve, not before it: one shader of ImageStats replaced (planted/tonemap02.comp in PlantedSpirv.hpp).
#include "PlantedSpirv.hpp"
#define FRG_STATS_TONEMAP ::FRG::Stats::k_tonemap02_comp
#include "../subject/ImageStats.cpp"
