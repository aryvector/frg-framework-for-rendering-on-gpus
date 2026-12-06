// Lesson 53's planted bug 05. Read it after the judge has named it, not before: your tests are meant to find it.
// It does not count the last code: one shader of ImageStats replaced (planted/histogram05.comp in PlantedSpirv.hpp).
#include "PlantedSpirv.hpp"
#define FRG_STATS_HISTOGRAM ::FRG::Stats::k_histogram05_comp
#include "../subject/ImageStats.cpp"
