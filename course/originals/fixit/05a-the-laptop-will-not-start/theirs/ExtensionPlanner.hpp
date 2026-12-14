// ExtensionPlanner.hpp - the tools team's planner: which instance extensions to turn on. Header-only.
#pragma once
#include <algorithm>
#include <string>
#include <vector>

namespace tools
{
using Names = std::vector<std::string>;

struct ExtensionPlan
{
    Names enable;            // what to pass to vkCreateInstance
    Names missingRequired;   // anything here: do not start
    Names missingOptional;   // anything here: start anyway, without it
    bool Ok() const { return missingRequired.empty(); }
};

namespace detail
{
inline bool Has(const Names& names, const std::string& name)
{
    return std::find(names.begin(), names.end(), name) != names.end();
}

// One list: each name is enabled if the machine has it, and noted as missing if it does not.
inline void PlanList(const Names& available, const Names& wanted, Names& enable, Names& missing)
{
    for (const std::string& name : wanted)
    {
        if (Has(enable, name))
            continue;                    // already planned: a name is passed once
        if (Has(available, name))
            enable.push_back(name);
        else
            missing.push_back(name);
    }
}
} // namespace detail

inline ExtensionPlan PlanExtensions(const Names& available, const Names& required, const Names& optional)
{
    ExtensionPlan plan;
    detail::PlanList(available, required, plan.enable, plan.missingRequired);
    detail::PlanList(available, optional, plan.enable, plan.missingRequired);
    return plan;
}
} // namespace tools
