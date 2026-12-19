// verify_specs.cpp — every spec check in the course, on Linux and on Windows, from one list: spec_checks.txt.
//
//   verify_specs <bundle folder> <course folder> <shadertool command> [check name ...]
//
// Replaced verify_all_specs.sh (retired 28 September), which only ran on Linux (bash, g++, Python with PIL). The same 147 checks: shadertool renders and
// checks a lesson's reference shader, or checks only its methods, or checks an image a measuring program made. The programs build with
// g++ on Linux and cl on Windows (run it from a prompt where cl works: VerifySpecs.bat sets one up). Images are read with the course's
// stb_image and written with its WritePng, both from the framework's Common/Png.hpp: nothing to install.
//
// Two rules the shell version did not have:
//   * an image, or a raw file to convert, must have been written during this run: a program that failed to build must not pass on
//     the picture it made last time;
//   * a failing step stops the rest of its folder's steps, as the shell's && did.
// Exit code 0 only if every check passed.
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <regex>
#include <set>
#include <sstream>
#include <string>
#include <vector>
#ifndef _WIN32
#include <sys/wait.h>
#endif

#include "Common/Png.hpp"       // stb_image (static, PNG only) and WritePng: the course's frg/include and frg/third_party, given with -I

namespace fs = std::filesystem;

namespace {
#ifdef _WIN32
constexpr bool kWindows = true;
#else
constexpr bool kWindows = false;
#endif

std::string Quote(const std::string& s) { return "\"" + s + "\""; }

// Runs a command, its output to a file; returns the exit code. On Windows, cmd /c strips a first and last quote when the line holds
// more than two, so the whole line is wrapped once more.
int Run(const std::string& command, const fs::path& output) {
    std::string line = command + " > " + Quote(output.string()) + " 2>&1";
    if (kWindows) line = "\"" + line + "\"";
    const int rc = std::system(line.c_str());
#ifdef _WIN32
    return rc;
#else
    return WIFEXITED(rc) ? WEXITSTATUS(rc) : 128;
#endif
}
std::string Slurp(const fs::path& p) { std::ifstream f(p, std::ios::binary); std::stringstream s; s << f.rdbuf(); return s.str(); }

// Splits a manifest line into words; "a | b | c" keeps its parts for capture and guard.
std::vector<std::string> Words(const std::string& s) { std::istringstream in(s); std::vector<std::string> w; std::string x; while (in >> x) w.push_back(x); return w; }
std::string Trim(std::string s) { s.erase(0, s.find_first_not_of(" \t")); s.erase(s.find_last_not_of(" \t\r\n") + 1); return s; }
std::vector<std::string> Split(const std::string& s, char c) { std::vector<std::string> out; std::string cur; for (char ch : s) { if (ch == c) { out.push_back(Trim(cur)); cur.clear(); } else cur += ch; } out.push_back(Trim(cur)); return out; }

bool FreshSince(const fs::path& p, fs::file_time_type start) { std::error_code ec; return fs::exists(p, ec) && fs::last_write_time(p, ec) >= start; }
} // namespace

int main(int argc, char** argv) {
    std::setvbuf(stdout, nullptr, _IONBF, 0);                                    // a stopped run keeps its lines
    if (argc < 4) { std::printf("usage: verify_specs <bundle folder> <course folder> <shadertool command> [check name ...]\n"); return 2; }
    const fs::path bundle = fs::absolute(argv[1]), course = fs::absolute(argv[2]);
    const std::string st = argv[3];
    const std::set<std::string> only(argv + 4, argv + argc);
    std::ifstream manifest(bundle / "spec_checks.txt");
    if (!manifest) { std::printf("  %s has no spec_checks.txt\n", bundle.string().c_str()); return 2; }
    const fs::path scratch = fs::temp_directory_path() / "frg_verify_specs";
    fs::remove_all(scratch); fs::create_directories(scratch);
    const fs::path out = scratch / "step.txt";
    // The engine the measuring programs build against: the course's headers, the reference templates over them, refimpl.cpp beside.
    const fs::path engine = scratch / "engine";
    // The module layout (11 November): include/<Module>/X.hpp, included as <Module/X.hpp>; the templates lie over them.
    fs::create_directories(engine);
    fs::copy(course / "frg" / "include", engine, fs::copy_options::recursive | fs::copy_options::overwrite_existing);
    fs::copy(bundle / "engine_reference" / "include", engine, fs::copy_options::recursive | fs::copy_options::overwrite_existing);
    fs::copy_file(bundle / "engine_reference" / "refimpl.cpp", engine / "refimpl.cpp", fs::copy_options::overwrite_existing);
    const char* sdk = std::getenv("VULKAN_SDK");
    const std::string sdkInclude = sdk ? (fs::path(sdk) / (kWindows ? "Include" : "include")).string() : "", sdkLib = sdk ? (fs::path(sdk) / (kWindows ? "Lib" : "lib")).string() : "";

    std::map<std::string, std::string> vars{{"S", (course / "shader-specs").string()}, {"C", course.string()}};
    auto expandWord = [&](std::string s) { for (const auto& [k, v] : vars) { const std::string key = "{" + k + "}"; for (size_t p; (p = s.find(key)) != std::string::npos;) s.replace(p, key.size(), v); } return s; };
    // A word naming {S} or {C} is a path: quoted when the course folder has a space ({B} is several words on purpose).
    auto expand = [&](const std::string& s) {
        std::string line;
        for (const auto& w : Words(s)) {
            std::string x = expandWord(w);
            if ((w.find("{S}") != std::string::npos || w.find("{C}") != std::string::npos) && x.find(' ') != std::string::npos) x = Quote(x);
            line += (line.empty() ? "" : " ") + x;
        }
        return line;
    };
    const auto runStart = fs::file_time_type::clock::now() - std::chrono::seconds(2);
    fs::path dir = bundle;
    bool blockFailed = false;
    std::string blockWhy;
    std::map<std::string, std::string> guarded;               // check name -> why it cannot pass
    int passed = 0, total = 0;
    std::vector<std::string> failing;
    auto record = [&](const std::string& name, bool ok, const std::string& why) {
        ++total; if (ok) { ++passed; return; }
        failing.push_back(name + (why.empty() ? "" : " (" + why + ")"));
        std::printf("  FAILED %s%s\n", name.c_str(), why.empty() ? "" : (": " + why).c_str());
    };
    auto shadertool = [&](const std::string& args) { return Run(Quote(st) + " " + args, out); };
    auto passingOf = [&](const std::string& text) -> std::pair<bool, std::string> {
        std::smatch m; if (!std::regex_search(text, m, std::regex(R"((\d+) of (\d+) passing)"))) return {false, "no \"N of M passing\""};
        return {m[1] == m[2], m.str(0)};
    };
    auto exe = [&](const std::string& name) { return (dir / (kWindows ? name + ".exe" : name)).string(); };

    // With check names given, only the folders those checks involve run their steps: the folder a check sits in, or a folder whose
    // file it reads (image 104 reads m131/v131.png). Folders are what tie a chain of steps together.
    std::set<std::string> neededDirs;
    if (!only.empty()) {
        std::ifstream scan(bundle / "spec_checks.txt"); std::string l, current = ".";
        while (std::getline(scan, l)) {
            const auto sw = Words(Trim(l)); if (sw.empty()) continue;
            if (sw[0] == "dir") { current = sw[1]; continue; }
            if ((sw[0] == "check" || sw[0] == "image" || sw[0] == "report154" || sw[0] == "guard") && sw.size() > 1) {
                bool wanted = only.count(sw[1]) > 0;
                if (sw[0] == "guard") for (const auto& n : only) wanted |= l.find(" " + n + " ") != std::string::npos;
                if (!wanted) continue;
                neededDirs.insert(current);
                if (sw[0] == "image" && sw.size() > 2 && sw[2].find('/') != std::string::npos) neededDirs.insert(sw[2].substr(0, sw[2].find('/')));
            }
        }
    }
    std::string line;
    int lineNo = 0;
    std::string currentDir = ".";
    while (std::getline(manifest, line)) {
        ++lineNo;
        line = Trim(line);
        if (line.empty() || line[0] == '#') continue;
        const auto w = Words(line);
        const std::string op = w[0], rest = Trim(line.substr(op.size()));
        const std::string name = w.size() > 1 ? w[1] : "";
        const bool isCheck = op == "check" || op == "image" || op == "report154";
        if (!only.empty() && isCheck && !only.count(name)) continue;
        std::error_code ec;
        fs::current_path(dir, ec);
        if (op == "dir") { dir = bundle / w[1]; currentDir = w[1]; blockFailed = false; blockWhy.clear(); continue; }
        if (!only.empty() && !isCheck && op != "set" && !neededDirs.count(currentDir)) continue;   // a folder no selected check needs
        if (op == "set") { vars[w[1]] = Trim(rest.substr(w[1].size())); continue; }
        if (isCheck && guarded.count(name)) { record(name, false, guarded[name]); continue; }
        if (blockFailed && !isCheck) continue;                                   // the shell's &&: the rest of the chain does not run
        auto fail = [&](const std::string& why) { blockFailed = true; blockWhy = why; std::printf("  step failed in %s, line %d: %s\n", fs::relative(dir, bundle).string().c_str(), lineNo, why.c_str()); };
        if (op == "glsl" || op == "spirv-val") {
            const std::string tool = op == "glsl" ? "glslangValidator" : "spirv-val";
            if (Run(tool + " " + expand(rest), out) != 0) fail(tool + " " + rest + ": " + Trim(Slurp(out)).substr(0, 300));
        } else if (op == "build") {                                              // build SRC EXE engine|alone -O1
            // The reference engine is compiled once, to an object file every program links: 43 compiles of refimpl.cpp would take
            // the better part of half an hour with MSVC.
            static bool engineBuilt = false, engineFailed = false;
            const fs::path engineObj = engine / (kWindows ? "refimpl.obj" : "refimpl.o");
            if (w[3] == "engine" && !engineBuilt && !engineFailed) {
                const std::string c = kWindows
                    ? "cl /nologo /std:c++20 /EHsc /bigobj /O1 /c /I " + Quote(engine.string()) + " /I " + Quote(sdkInclude) + " " + Quote((engine / "refimpl.cpp").string()) + " /Fo:" + Quote(engineObj.string())
                    : "g++ -std=c++20 -O1 -c -I " + Quote(engine.string()) + (sdk ? " -I " + Quote(sdkInclude) : "") + " " + Quote((engine / "refimpl.cpp").string()) + " -o " + Quote(engineObj.string());
                if (Run(c, out) == 0) engineBuilt = true; else { engineFailed = true; std::printf("  the reference engine did not compile:\n%s\n", Trim(Slurp(out)).substr(0, 1500).c_str()); }
            }
            if (w[3] == "engine" && !engineBuilt) { fail("the reference engine did not compile"); continue; }
            const std::string src = w[1], target = w[2], opt = w.size() > 4 ? w[4] : "-O1";
            const bool withEngine = w[3] == "engine";
            std::string cmd;
            if (kWindows) {
                const std::string o = opt == "-O0" ? "/Od" : opt == "-O2" ? "/O2" : "/O1";
                // The object FILE, never a folder: a quoted path ending in a backslash escapes its closing quote, and cl then read
                // the rest of the line as part of the path (found 28 September, on the first Windows run).
                const fs::path objs = scratch / ("obj_" + target); fs::create_directories(objs);
                cmd = "cl /nologo /std:c++20 /EHsc /bigobj " + o + (withEngine ? " /I " + Quote(engine.string()) : "") + " /I " + Quote(sdkInclude) + " " + src
                    + (withEngine ? " " + Quote(engineObj.string()) : "") + " /Fe:" + Quote(exe(target)) + " /Fo:" + Quote((objs / (fs::path(src).stem().string() + ".obj")).string())
                    + " /link /LIBPATH:" + Quote(sdkLib) + " vulkan-1.lib";
            } else {
                cmd = "g++ -std=c++20 " + opt + (withEngine ? " -I " + Quote(engine.string()) : "") + (sdk ? " -I " + Quote(sdkInclude) : "") + " " + src
                    + (withEngine ? " " + Quote(engineObj.string()) : "") + " -o " + Quote(exe(target)) + " -pthread" + (sdk ? " -L" + Quote(sdkLib) : "") + " -lvulkan";
            }
            if (Run(cmd, out) != 0) fail("building " + src + ": " + Trim(Slurp(out)).substr(0, 600));
        } else if (op == "exec") {                                               // exec EXE args [> file]
            std::string args = rest.substr(w[1].size()), redirect;
            if (const auto gt = args.find(" > "); gt != std::string::npos) { redirect = Trim(args.substr(gt + 3)); args = args.substr(0, gt); }
            const fs::path to = redirect.empty() ? out : dir / redirect;
            if (Run(Quote(exe(w[1])) + args, to) != 0) fail(w[1] + " exited with an error: " + Trim(Slurp(to)).substr(0, 300));
        } else if (op == "st") {
            std::smatch m;                                                       // a picture from an earlier run must not survive a failed one
            if (std::regex_search(rest, m, std::regex(R"(--out (\S+))"))) fs::remove(dir / m[1].str(), ec);
            if (shadertool(expand(rest)) != 0) fail("shadertool " + rest.substr(0, 120) + ": " + Trim(Slurp(out)).substr(0, 300));
        } else if (op == "raw2png") {                                            // raw2png RAW W H PNG
            const fs::path raw = dir / w[1], png = dir / w[4];
            fs::remove(png, ec);
            if (!FreshSince(raw, runStart)) { fail(w[1] + " was not written during this run"); continue; }
            const uint32_t W = uint32_t(std::stoul(w[2])), H = uint32_t(std::stoul(w[3]));
            std::string bytes = Slurp(raw);
            if (bytes.size() != size_t(W) * H * 4) { fail(w[1] + " is " + std::to_string(bytes.size()) + " bytes, not " + std::to_string(size_t(W) * H * 4)); continue; }
            std::vector<uint8_t> rgba(bytes.begin(), bytes.end());
            for (size_t i = 3; i < rgba.size(); i += 4) rgba[i] = 255;           // as the shell version's convert('RGB')
            if (!FRG::Common::WritePng(png, rgba, W, H)) fail("could not write " + w[4]);
        } else if (op == "join") {                                               // join OUT W H in x y [in x y ...]
            const fs::path png = dir / w[1];
            fs::remove(png, ec);
            const uint32_t W = uint32_t(std::stoul(w[2])), H = uint32_t(std::stoul(w[3]));
            std::vector<uint8_t> canvas(size_t(W) * H * 4, 0);
            for (size_t i = 3; i < canvas.size(); i += 4) canvas[i] = 255;
            bool ok = true;
            for (size_t k = 4; k + 2 < w.size(); k += 3) {
                const fs::path in = dir / w[k];
                if (!FreshSince(in, runStart)) { fail(w[k] + " was not written during this run"); ok = false; break; }
                int iw = 0, ih = 0, ch = 0;
                unsigned char* px = stbi_load(in.string().c_str(), &iw, &ih, &ch, 4);
                if (!px) { fail("could not read " + w[k]); ok = false; break; }
                const int ox = std::stoi(w[k + 1]), oy = std::stoi(w[k + 2]);
                for (int y = 0; y < ih; ++y) for (int x = 0; x < iw; ++x) {
                    if (ox + x >= int(W) || oy + y >= int(H)) continue;
                    for (int c = 0; c < 3; ++c) canvas[(size_t(oy + y) * W + size_t(ox + x)) * 4 + c] = px[(size_t(y) * iw + x) * 4 + c];
                }
                stbi_image_free(px);
            }
            if (ok && !FRG::Common::WritePng(png, canvas, W, H)) fail("could not write " + w[1]);
        } else if (op == "count") {                                              // count VAR FILE DIV
            vars[w[1]] = std::to_string(fs::file_size(dir / w[2], ec) / std::stoull(w[3]));
            if (ec) fail("cannot read " + w[2]);
        } else if (op == "capture") {                                            // capture VAR prefix | EXE args
            const auto parts = Split(rest.substr(w[1].size()), '|');
            const std::string prefix = parts[0];
            const auto cw = Words(parts[1]);
            std::string args; for (size_t i = 1; i < cw.size(); ++i) args += " " + cw[i];
            vars[w[1]] = "";
            if (Run(Quote(exe(cw[0])) + args, out) != 0) { fail(cw[0] + " exited with an error"); continue; }
            std::istringstream text(Slurp(out)); std::string l;
            while (std::getline(text, l)) if (const auto p = l.find(prefix); p != std::string::npos) { vars[w[1]] = Trim(l.substr(p + prefix.size())); break; }
        } else if (op == "guard") {                                              // guard VAR expected | names... | what
            const auto parts = Split(rest.substr(w[1].size()), '|');
            if (vars[w[1]] != parts[0]) for (const auto& n : Words(parts[1])) guarded[n] = parts[2] + " was '" + vars[w[1]] + "', not '" + parts[0] + "'";
        } else if (op == "check") {
            if (blockFailed) { record(name, false, blockWhy); continue; }
            shadertool(expand(rest.substr(name.size())));
            const auto [ok, what] = passingOf(Slurp(out));
            record(name, ok, ok ? "" : what);
        } else if (op == "image") {                                              // image NAME PNG SPEC
            const fs::path png = dir / w[2];
            if (!FreshSince(png, runStart)) { record(name, false, w[2] + " was not made during this run"); continue; }
            shadertool("--check-image " + Quote(png.string()) + " --spec " + Quote((course / "shader-specs" / w[3]).string()));
            const auto [ok, what] = passingOf(Slurp(out));
            record(name, ok, ok ? "" : what);
        } else if (op == "report154") {                                          // Lesson 154's report: check 1 within 0.2%, check 2 within 0.03%
            if (blockFailed) { record(name, false, blockWhy); continue; }
            const std::string text = Slurp(dir / w[2]);
            std::smatch m1, m2;
            const bool c1 = std::regex_search(text, m1, std::regex(R"(check 1.*\(([+-]\d+\.\d+)%\))")) && std::abs(std::stod(m1[1])) <= 0.2;
            const bool c2 = std::regex_search(text, m2, std::regex(R"(check 2.*\(([+-]\d+\.\d+)%\))")) && std::abs(std::stod(m2[1])) <= 0.03;
            record(name, c1 && c2, c1 && c2 ? "" : std::string(c1 ? "" : "direct light against exact ") + (c2 ? "" : "roulette against none"));
        } else {
            std::printf("  spec_checks.txt line %d: unknown step '%s'\n", lineNo, op.c_str());
            return 2;
        }
    }
    fs::current_path(bundle);
    std::printf("\n  %d of %d checks pass\n", passed, total);
    if (!failing.empty()) { std::printf("  FAILING:"); for (const auto& f : failing) std::printf(" %s;", f.c_str()); std::printf("\n"); }
    return failing.empty() ? 0 : 1;
}
