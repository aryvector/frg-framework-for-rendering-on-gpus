// Lesson 72's planted bug 04. Read it after the judge has named it, not before: your tests are meant to find it.
// It adds each group's total to what the buffer of totals held, rather than writing over it: one shader replaced
// (planted/scan04.comp in PlantedSpirv.hpp).
#include "PlantedSpirv.hpp"
#define FRG_PREFIX_SCAN ::FRG::Prefix::k_scan04_comp
#include "../subject/PrefixSum.cpp"
