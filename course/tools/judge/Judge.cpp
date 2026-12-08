/**
 * @file    Judge.cpp
 * @brief   Judges the tests you write in a testing lesson (Lesson 52 on): runs them on the correct subject and on each
 *          planted bug, on this GPU and on each pretend device the lesson's judge.txt names, and says what they missed.
 * @details Judge JUDGE_TXT BIN_DIR LAYER_DIR [VALIDATION]
 *            BIN_DIR holds the tests built once per subject version: "good", and one per planted bug ("01" ...), each
 *            with .exe on Windows. LAYER_DIR holds the pretend layer and its manifest. VALIDATION is "yes" when the
 *            Khronos validation layer is installed: it is then put above the pretend layer, so it sees the pretend device.
 *          judge.txt, one entry per line:
 *            suite: L52
 *            world: this | this GPU, as it is |
 *            world: smaller | a smaller GPU | no-feature=imageCubeArray;max-image-2d=4096
 *            world: no-layer | this GPU, without the validation layer | no-layer=VK_LAYER_KHRONOS_validation
 *            needs: <test title> | feature imageCubeArray          (or: filters VK_FORMAT_..., or: layer VK_LAYER_...)
 *            lacks: <test title> | filters VK_FORMAT_R32G32B32A32_SFLOAT
 *          A test with "needs" must be skipped in a world that lacks it and pass in one that has it; "lacks", the other
 *          way round; every other test must pass in every world. A bug is caught when, in some world, a test fails on it.
 *          A world's no-layer=NAME is not the pretend layer's: the judge hides that instance layer from the tests with
 *          the loader's VK_LOADER_LAYERS_DISABLE (Vulkan loader 1.3.234 or later), and says so when the loader did not.
 *          Standard C++ and Vulkan only, so it builds with the same compiler as everything else.
 *          Judge --probe CONDITION...: prints 1 or 0 for each, asked with plain Vulkan (the judge runs this in each world).
 */
#include <vulkan/vulkan.h>

#include <Formats/FormatTable.hpp>
#include "../pretend-layer/FeatureList.hpp"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <vector>

namespace
{
std::string Trim(std::string s)
{
    s.erase(0, s.find_first_not_of(" \t\r\n"));
    s.erase(s.find_last_not_of(" \t\r\n") + 1u);
    return s;
}

std::vector<std::string> Fields(const std::string& line, char by)
{
    std::vector<std::string> out;
    std::stringstream in(line);
    std::string f;
    while (std::getline(in, f, by)) out.push_back(Trim(f));
    return out;
}

// ---- --probe: what the device in this world has ---------------------------------------------------------------------
bool Probe(VkPhysicalDevice physical, const std::string& condition)
{
    const std::vector<std::string> words = Fields(condition, ' ');
    if (words.size() == 2u && words[0] == "feature")
    {
        VkPhysicalDeviceFeatures f{};
        vkGetPhysicalDeviceFeatures(physical, &f);
#define FRG_JUDGE_FEATURE(name) if (words[1] == #name) return f.name == VK_TRUE;
        FRG_PRETEND_FEATURES(FRG_JUDGE_FEATURE)
#undef FRG_JUDGE_FEATURE
    }
    if (words.size() == 2u && words[0] == "layer")   // an instance layer the tests can find, as they ask for it
    {
        uint32_t count = 0u;
        vkEnumerateInstanceLayerProperties(&count, nullptr);
        std::vector<VkLayerProperties> layers(count);
        vkEnumerateInstanceLayerProperties(&count, layers.data());
        for (const VkLayerProperties& l : layers)
            if (words[1] == l.layerName) return true;
        return false;
    }
    if (words.size() == 2u && words[0] == "filters")
        for (const FRG::Formats::FormatInfo& info : FRG::Formats::AllFormats())
            if (words[1] == info.name)
            {
                VkFormatProperties p{};
                vkGetPhysicalDeviceFormatProperties(physical, info.format, &p);
                const VkFormatFeatureFlags need = VK_FORMAT_FEATURE_SAMPLED_IMAGE_BIT | VK_FORMAT_FEATURE_SAMPLED_IMAGE_FILTER_LINEAR_BIT;
                return (p.optimalTilingFeatures & need) == need;
            }
    std::fprintf(stderr, "judge.txt: the condition \"%s\" is not one the judge knows\n", condition.c_str());
    std::exit(2);
}

int RunProbe(int argc, char** argv)
{
    VkApplicationInfo app{};
    app.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
    app.apiVersion = VK_API_VERSION_1_3;
    VkInstanceCreateInfo info{};
    info.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
    info.pApplicationInfo = &app;
    VkInstance instance = VK_NULL_HANDLE;
    if (vkCreateInstance(&info, nullptr, &instance) != VK_SUCCESS) return 3;
    uint32_t count = 1u;
    VkPhysicalDevice physical = VK_NULL_HANDLE;
    vkEnumeratePhysicalDevices(instance, &count, &physical);   // the first, as the tests' DeviceBuilder would pick here
    if (count == 0u) return 3;
    for (int i = 2; i < argc; ++i) std::printf("%d\n", Probe(physical, argv[i]) ? 1 : 0);
    vkDestroyInstance(instance, nullptr);
    return 0;
}

// ---- Worlds and runs -------------------------------------------------------------------------------------------------
struct World
{
    std::string id, what, pretend;   ///< pretend empty: the GPU as it is
};

void SetEnv(const char* name, const std::string& value)
{
#if defined(_WIN32)
    _putenv_s(name, value.c_str());
#else
    if (value.empty()) unsetenv(name); else setenv(name, value.c_str(), 1);
#endif
}

std::string Quote(const std::string& s) { return "\"" + s + "\""; }

// Prints @p text from column @p indent, broken between words so that no line is longer than 88 characters.
void Say(const std::string& text, size_t indent)
{
    std::string line(indent, ' ');
    size_t used = indent;
    std::stringstream words(text);
    std::string w;
    bool first = true;
    while (words >> w)
    {
        if (!first && used + 1u + w.size() > 88u)
        {
            std::printf("%s\n", line.c_str());
            line = std::string(indent, ' ');
            used = indent;
            first = true;
        }
        line += (first ? "" : " ") + w;
        used += (first ? 0u : 1u) + w.size();
        first = false;
    }
    std::printf("%s\n", line.c_str());
}

// A world's no-layer=NAME entries, the instance layers it hides; the rest of its entries are the pretend layer's.
std::vector<std::string> HiddenLayers(const World& w, std::string* pretend = nullptr)
{
    std::vector<std::string> hidden;
    std::string rest;
    for (const std::string& e : Fields(w.pretend, ';'))
    {
        if (e.rfind("no-layer=", 0) == 0) hidden.push_back(e.substr(9u));
        else if (!e.empty()) rest += (rest.empty() ? "" : ";") + e;
    }
    if (pretend) *pretend = rest;
    return hidden;
}

void EnterWorld(const World& world, const std::string& layerDir, bool validation)
{
    static const std::string kDisabled = std::getenv("VK_LOADER_LAYERS_DISABLE") ? std::getenv("VK_LOADER_LAYERS_DISABLE") : "";
    World w = world;
    bool hidesValidation = false;
    std::string disable = kDisabled;   // what the learner's own environment had, and this world's hidden layers
    for (const std::string& name : HiddenLayers(world, &w.pretend))
    {
        disable += (disable.empty() ? "" : ",") + name;
        hidesValidation = hidesValidation || name == "VK_LAYER_KHRONOS_validation";
    }
    SetEnv("VK_LOADER_LAYERS_DISABLE", disable);
    validation = validation && !hidesValidation;
    #if defined(_WIN32)
    const char* both = "VK_LAYER_KHRONOS_validation;VK_LAYER_FRG_pretend";   // the loader splits the list at ';' on Windows
    const std::string sep = ";";
#else
    const char* both = "VK_LAYER_KHRONOS_validation:VK_LAYER_FRG_pretend";   // and at ':' elsewhere
    const std::string sep = ":";
#endif
    // The pretend layer's folder goes in front of the environment's own layer paths, which are kept. Both variables:
    // where VK_LAYER_PATH is set (a Vulkan SDK's setup may set it), the loader does not read VK_ADD_LAYER_PATH at all.
    static const std::string kAdd = std::getenv("VK_ADD_LAYER_PATH") ? std::getenv("VK_ADD_LAYER_PATH") : "";
    static const std::string kPath = std::getenv("VK_LAYER_PATH") ? std::getenv("VK_LAYER_PATH") : "";
    const auto withLayer = [&](const std::string& paths) { return w.pretend.empty() ? paths : layerDir + (paths.empty() ? "" : sep + paths); };
    SetEnv("VK_ADD_LAYER_PATH", withLayer(kAdd));
    if (!kPath.empty()) SetEnv("VK_LAYER_PATH", withLayer(kPath));
    SetEnv("VK_INSTANCE_LAYERS", w.pretend.empty() ? "" : (validation ? both : "VK_LAYER_FRG_pretend"));
    SetEnv("FRG_PRETEND", w.pretend);
}

std::string ReadFile(const std::string& path)
{
    std::ifstream in(path, std::ios::binary);
    std::stringstream s;
    s << in.rdbuf();
    return s.str();
}

struct Outcome
{
    std::string status;   ///< ok, FAILED, skipped, CRASHED, waiting
    std::string detail;   ///< the lines under it: why it failed, or the skip's reason
};

// The tests' isolated run prints one line per test: "  ok        <title>", "  skipped   <title>   (<reason>)" ...
std::vector<std::pair<std::string, Outcome>> RunTests(const std::string& exe, const std::string& suite, const std::string& log)
{
    std::string command = Quote(exe) + " -r=plain --frg-isolate -ts=" + suite + " > " + Quote(log) + " 2>&1";
#if defined(_WIN32)
    command = "\"" + command + "\"";   // cmd.exe strips one pair of quotes around the whole line
#endif
    const int code = std::system(command.c_str());   // not 0 whenever a test fails: that is what is being judged
    (void)code;
    std::vector<std::pair<std::string, Outcome>> out;
    std::stringstream in(ReadFile(log));
    std::string line, last;
    static const char* kinds[] = {"ok", "FAILED", "skipped", "CRASHED", "waiting"};
    while (std::getline(in, line))
    {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        bool matched = false;
        for (const char* k : kinds)
        {
            const std::string head = std::string("  ") + k + " ";
            if (line.rfind(head, 0) != 0) continue;
            std::string title = Trim(line.substr(head.size()));
            std::string reason;
            if (const size_t p = title.find("   ("); p != std::string::npos)
            {
                reason = title.substr(p + 4u, title.size() - p - 5u);
                title = Trim(title.substr(0, p));
            }
            out.emplace_back(title, Outcome{k, reason});
            last = title;
            matched = true;
            break;
        }
        if (!matched && !last.empty() && line.rfind("           ", 0) == 0 && out.back().second.status == "FAILED" &&
            out.back().second.detail.size() < 400u)
            out.back().second.detail += Trim(line) + "\n";
        if (line.empty()) last.clear();
    }
    return out;
}
} // namespace

int main(int argc, char** argv)
{
    if (argc >= 2 && std::strcmp(argv[1], "--probe") == 0) return RunProbe(argc, argv);
    if (argc < 4)
    {
        std::fprintf(stderr, "usage: Judge judge.txt BIN_DIR LAYER_DIR [yes|no]\n");
        return 2;
    }
    const std::string judgeTxt = argv[1], bin = argv[2], layerDir = argv[3];
    const bool validation = argc >= 5 && std::strcmp(argv[4], "yes") == 0;
#if defined(_WIN32)
    const std::string ext = ".exe", sep = "\\";
#else
    const std::string ext, sep = "/";
#endif
    std::string suite, subject = "the subject";
    std::vector<World> worlds;
    std::map<std::string, std::pair<bool, std::string>> conditions;   // title -> (needs?, condition)
    std::vector<std::pair<std::string, std::string>> bugs;            // id, what it does
    {
        std::stringstream in(ReadFile(judgeTxt));
        std::string line;
        while (std::getline(in, line))
        {
            line = Trim(line);
            if (line.empty() || line[0] == '#') continue;
            const size_t colon = line.find(':');
            const std::string key = line.substr(0, colon), value = Trim(line.substr(colon + 1u));
            const std::vector<std::string> f = Fields(value, '|');
            if (key == "suite") suite = value;
            else if (key == "subject") subject = value;
            else if (key == "world" && f.size() >= 2u) worlds.push_back({f[0], f[1], f.size() > 2u ? f[2] : ""});
            else if ((key == "needs" || key == "lacks") && f.size() == 2u) conditions[f[0]] = {key == "needs", f[1]};
            else if (key == "bug" && f.size() == 2u) bugs.emplace_back(f[0], f[1]);
        }
    }
    const std::string self = argv[0];

    // What each world has: the conditions, asked in that world.
    std::map<std::string, std::map<std::string, bool>> has;   // world -> condition -> yes
    for (const World& w : worlds)
    {
        EnterWorld(w, layerDir, validation);
        std::string command = Quote(self) + " --probe";
        std::vector<std::string> asked;
        for (const auto& [title, c] : conditions)
            if (!has[w.id].count(c.second)) { asked.push_back(c.second); has[w.id][c.second] = false; command += " " + Quote(c.second); }
        for (const std::string& name : HiddenLayers(w))   // did the loader hide it? asked even when no test needs it
            if (!has[w.id].count("layer " + name))
            {
                asked.push_back("layer " + name);
                has[w.id]["layer " + name] = false;
                command += " " + Quote("layer " + name);
            }
        const std::string log = bin + sep + "probe-" + w.id + ".txt";
        command += " > " + Quote(log) + " 2>&1";
#if defined(_WIN32)
        command = "\"" + command + "\"";
#endif
        if (std::system(command.c_str()) != 0)
        {
            std::printf("  The judge could not ask the device in the world \"%s\": %s\n", w.what.c_str(), ReadFile(log).c_str());
            return 2;
        }
        std::stringstream answers(ReadFile(log));
        std::string a;
        for (const std::string& c : asked)
        {
            // The log also holds what the loader and the layers print (VK_LOADER_DEBUG, for one): only 1 or 0 count.
            while (std::getline(answers, a) && Trim(a) != "1" && Trim(a) != "0") {}
            has[w.id][c] = Trim(a) == "1";
        }
        for (const std::string& name : HiddenLayers(w))
            if (has[w.id]["layer " + name])
                Say("Note: in the world \"" + w.what + "\", the Vulkan loader did not hide " + name +
                    " (VK_LOADER_LAYERS_DISABLE needs loader 1.3.234 or later), so that world is this GPU as it is.", 2u);
    }

    // The correct subject, in every world.
    std::printf("[3/4] your tests on the correct %s, in each world\n", subject.c_str());
    int faults = 0;
    std::set<std::string> ranSomewhere, titles;
    for (const World& w : worlds)
    {
        EnterWorld(w, layerDir, validation);
        std::printf("\n");
        Say(w.what + ":", 0u);
        const auto results = RunTests(bin + sep + "good" + ext, suite, bin + sep + "good-" + w.id + ".txt");
        if (results.empty())
        {
            std::printf("    no tests ran: see %s\n", (bin + sep + "good-" + w.id + ".txt").c_str());
            return 1;
        }
        for (const auto& [title, o] : results)
        {
            titles.insert(title);
            std::string expect = "ok";
            if (auto c = conditions.find(title); c != conditions.end())
                if (has[w.id][c->second.second] != c->second.first) expect = "skipped";
            std::printf("  %-9s %s\n", o.status.c_str(), title.c_str());
            if (o.status == "ok") ranSomewhere.insert(title);
            if (o.status == expect)
            {
                if (o.status == "skipped") Say("right to skip: " + o.detail, 12u);
                continue;
            }
            ++faults;
            if (o.status == "waiting")
                Say("-> your engine is not finished: the lessons this one builds on must pass in TestEngine first", 12u);
            else if (o.status == "CRASHED")
                Say("-> crashed: a test must fail, never crash", 12u);
            else if (o.status == "FAILED")
            {
                Say("-> failed on the correct code: it checks something " + subject + " is right not to do", 12u);
                std::stringstream lines(o.detail);
                for (std::string l; std::getline(lines, l);) Say(l, 15u);
            }
            else if (o.status == "skipped")
                Say("-> skipped (\"" + o.detail + "\") on a device that has what it needs: here it checks nothing", 12u);
            else if (conditions[title].second.rfind("layer ", 0) == 0)   // the world hides a layer the test needs
                Say("-> passed where there is nothing for it to check: it should have asked whether " +
                    conditions[title].second.substr(6u) + " is installed, and skipped", 12u);
            else
                Say("-> passed where there is nothing for it to check: it should have asked the device, and skipped", 12u);
        }
    }
    for (const auto& [title, c] : conditions)
        if (!titles.count(title))
        {
            ++faults;
            std::printf("\n");
            Say("MyTests.cpp has no test named \"" + title + "\": keep the titles as they were shipped", 2u);
        }

    // Each planted bug, in every world, until one of your tests fails on it.
    std::printf("\n[4/4] your tests on each planted bug\n\n");
    int missed = 0;
    for (const auto& [id, what] : bugs)
    {
                std::string caught, by;
        for (const World& w : worlds)
        {
            EnterWorld(w, layerDir, validation);
            for (const auto& [title, o] : RunTests(bin + sep + id + ext, suite, bin + sep + id + "-" + w.id + ".txt"))
                if (o.status == "FAILED" && caught.empty())
                {
                    caught = w.id;
                    by = title;
                }
            if (!caught.empty()) break;
        }
        if (caught.empty())
        {
            ++missed;
            std::printf("  bug %s: NOT CAUGHT in any world\n", id.c_str());
        }
        else
        {
                        std::printf("  bug %s, caught in the world \"%s\" by:\n    %s\n", id.c_str(), caught.c_str(), by.c_str());
            std::string it = "It " + what + ".";
            Say(it, 4u);
        }
    }
    std::printf("\n");
    for (const auto& [title, c] : conditions)
        if (titles.count(title) && !ranSomewhere.count(title))
            Say("Note: \"" + title + "\" ran in no world here, so nothing has checked it yet.", 2u);
    if (faults == 0 && missed == 0)
    {
        std::printf("  PASS: your tests pass where they should, skip where they should, and catch every\n  planted bug.\n\n");
        return 0;
    }
    std::printf("  Not yet: %d problem(s) on the correct code, %d bug(s) not caught.\n\n", faults, missed);
    return 1;
}
