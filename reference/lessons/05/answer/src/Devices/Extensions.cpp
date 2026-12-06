#include "Pch.hpp"   // the standard library, for this module (frg/src/Devices/Pch.hpp)
#include <Devices/Extensions.hpp>



namespace FRG::Devices
{
//@@ step 10
namespace
{
bool Contains(const std::vector<std::string>& names, const std::string& name)
{
    return std::find(names.begin(), names.end(), name) != names.end();
}

// Extensions and layers are planned by the same rules, so one function plans both.
ExtensionPlan Plan(const std::vector<std::string>& available,
                   const std::vector<std::string>& required,
                   const std::vector<std::string>& optional)
{
    ExtensionPlan plan;
    for (const std::string& name : required)
    {
        if (Contains(plan.enable, name) || Contains(plan.missingRequired, name))
            continue;                                     // named twice: once is enough
        if (Contains(available, name))
            plan.enable.push_back(name);
        else
            plan.missingRequired.push_back(name);
    }
    for (const std::string& name : optional)
    {
        if (Contains(plan.enable, name) || Contains(plan.missingRequired, name) || Contains(plan.missingOptional, name))
            continue;                                     // already planned, as required or as optional
        if (Contains(available, name))
            plan.enable.push_back(name);
        else
            plan.missingOptional.push_back(name);
    }
    return plan;
}
} // namespace

ExtensionPlan PlanExtensions(const std::vector<std::string>& available,
                             const std::vector<std::string>& required,
                             const std::vector<std::string>& optional)
{
    return Plan(available, required, optional);
}

ExtensionPlan PlanLayers(const std::vector<std::string>& available,
                         const std::vector<std::string>& required,
                         const std::vector<std::string>& optional)
{
    return Plan(available, required, optional);
}
//@@ end
} // namespace FRG::Devices
