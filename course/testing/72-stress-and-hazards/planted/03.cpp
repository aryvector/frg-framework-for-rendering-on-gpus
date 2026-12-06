// Lesson 72's planted bug 03. Read it after the judge has named it, not before: your tests are meant to find it.
// It leaves out its scan's barrier between the reads and the writes of a step: one shader replaced
// (planted/scan03.comp in PlantedSpirv.hpp).
#include "PlantedSpirv.hpp"
#define FRG_PREFIX_SCAN ::FRG::Prefix::k_scan03_comp
#include "../subject/PrefixSum.cpp"
