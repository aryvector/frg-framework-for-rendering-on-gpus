// Lesson 53's planted bug 03. Read it after the judge has named it, not before: your tests are meant to find it.
// It divides the sum by one fewer than the count: one shader of ImageStats replaced (planted/mean03.comp in PlantedSpirv.hpp).
#include "PlantedSpirv.hpp"
#define FRG_STATS_MEAN ::FRG::Stats::k_mean03_comp
#include "../subject/ImageStats.cpp"
