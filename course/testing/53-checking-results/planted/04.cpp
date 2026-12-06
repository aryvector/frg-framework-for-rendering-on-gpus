// Lesson 53's planted bug 04. Read it after the judge has named it, not before: your tests are meant to find it.
// It leaves the last value out of the sum: one shader of ImageStats replaced (planted/mean04.comp in PlantedSpirv.hpp).
#include "PlantedSpirv.hpp"
#define FRG_STATS_MEAN ::FRG::Stats::k_mean04_comp
#include "../subject/ImageStats.cpp"
