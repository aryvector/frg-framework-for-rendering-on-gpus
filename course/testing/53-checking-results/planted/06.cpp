// Lesson 53's planted bug 06. Read it after the judge has named it, not before: your tests are meant to find it.
// It counts code 255 as 254: one shader of ImageStats replaced (planted/histogram06.comp in PlantedSpirv.hpp).
#include "PlantedSpirv.hpp"
#define FRG_STATS_HISTOGRAM ::FRG::Stats::k_histogram06_comp
#include "../subject/ImageStats.cpp"
