/**
 * @file    Progress.hpp
 * @brief   Recording a lesson's result where the course's pages can find it.
 *
 * Every tool that checks your work — the test runner, shadertool, RunApps —
 * writes one small file per kind of check per lesson, progress/results/<kind>-<NN>.json
 * (an app lesson's two apps: app-<NN>a.json and app-<NN>b.json).
 * Nothing edits a shared file, so two tools running at once cannot corrupt anything;
 * the course server only gathers the files for the pages, and all status logic lives
 * in the browser. Header-only, standard library only.
 *
 * Environment: FRG_NO_RECORD=1 records nothing; FRG_PROGRESS_DIR writes elsewhere.
 */
#pragma once

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

namespace FRG::Course
{
namespace fs = std::filesystem;

struct RecordError
{
    std::string title;     ///< what failed, in a line
    std::string detail;    ///< expected against actual, or the message
    std::string file;      ///< where, if known (absolute)
    int         line{0};
};

struct Record
{
    std::string              kind;       ///< "engine", "shader" or "app"
    int                      lesson{0};
    bool                     pass{false};
    int                      passed{0};
    int                      failed{0};
    std::vector<RecordError> errors;
    std::vector<std::string> files;      ///< your code, snapshotted with the result
    std::string              app;        ///< for kind "app": "a" or "b", which of the lesson's two apps
};

/// The course's root: the nearest folder upwards holding START-HERE.html.
inline fs::path CourseRoot(fs::path from = fs::current_path())
{
    std::error_code ec;
    for (fs::path p = fs::absolute(from, ec); !p.empty(); p = p.parent_path())
    {
        if (fs::exists(p / "START-HERE.html", ec)) return p;
        if (p == p.parent_path()) break;
    }
    return {};
}

inline fs::path ProgressDir()
{
    if (const char* d = std::getenv("FRG_PROGRESS_DIR"); d && *d) return fs::path(d);
    const fs::path root = CourseRoot();
    return root.empty() ? fs::path{} : root / "progress";
}

inline std::string JsonString(const std::string& s)
{
    std::string o = "\"";
    for (unsigned char c : s)
    {
        switch (c)
        {
            case '"':  o += "\\\""; break;
            case '\\': o += "\\\\"; break;
            case '\n': o += "\\n"; break;
            case '\r': o += "\\r"; break;
            case '\t': o += "\\t"; break;
            default:
                if (c < 0x20) { char b[8]; std::snprintf(b, sizeof b, "\\u%04x", c); o += b; }
                else o += static_cast<char>(c);
        }
    }
    return o + "\"";
}

inline std::string Now()
{
    std::time_t t = std::time(nullptr);
    std::tm tm{};
#ifdef _WIN32
    localtime_s(&tm, &t);
#else
    localtime_r(&t, &tm);
#endif
    char b[32]; std::strftime(b, sizeof b, "%Y-%m-%dT%H:%M:%S", &tm);
    return b;
}

inline std::string ReadFile(const fs::path& p, size_t limit = 256 * 1024)
{
    std::ifstream f(p, std::ios::binary);
    if (!f) return {};
    std::string s((std::istreambuf_iterator<char>(f)), {});
    if (s.size() > limit) s = s.substr(0, limit) + "\n... (cut at 256 KB)";
    return s;
}

/// The value of one string field in a small JSON file this header wrote, or "".
inline std::string FieldOf(const std::string& json, const std::string& key)
{
    const std::string k = "\"" + key + "\":\"";
    const size_t a = json.find(k);
    if (a == std::string::npos) return {};
    const size_t b = json.find('"', a + k.size());
    return b == std::string::npos ? std::string{} : json.substr(a + k.size(), b - a - k.size());
}

/// The number a file name starts with after @p prefix ("Test05Log.cpp", "Test" gives 5), or -1.
inline int NumberAfter(const std::string& name, const std::string& prefix)
{
    if (name.compare(0, prefix.size(), prefix) != 0) return -1;
    size_t i = prefix.size(), n = 0;
    while (i + n < name.size() && std::isdigit(static_cast<unsigned char>(name[i + n]))) ++n;
    return n == 0 || n > 4 ? -1 : std::stoi(name.substr(i, n));
}

/**
 * @brief   The files that hold a check's expectations, sorted by name: what a result was judged against.
 *          engine NN: frg/tests/TestNN*.cpp; shader NN: shader-specs/lessonNN.spec and lessonNN-*.spec;
 *          app NNa: Apps/NNa/expected.spec. hub/src-tauri/src/api.rs checks_files must pick the same files.
 */
inline std::vector<fs::path> ChecksFiles(const fs::path& root, const std::string& kind, int lesson, const std::string& app)
{
    std::vector<fs::path> files;
    std::error_code ec;
    auto scan = [&](const fs::path& dir, const std::string& prefix, auto&& keep) {
        for (const auto& e : fs::directory_iterator(dir, ec))
        {
            const std::string name = e.path().filename().string();
            if (e.is_regular_file(ec) && NumberAfter(name, prefix) == lesson && keep(name)) files.push_back(e.path());
        }
    };
    auto ends = [](const std::string& s, const std::string& tail) { return s.size() >= tail.size() && s.compare(s.size() - tail.size(), tail.size(), tail) == 0; };
    if (kind == "engine") scan(root / "frg" / "tests", "Test", [&](const std::string& n) { return ends(n, ".cpp"); });
    if (kind == "shader")
        scan(root / "shader-specs", "lesson", [&](const std::string& n) {
            const size_t d = n.find_first_not_of("0123456789", 6);   // after "lesson" and the number: "." or "-"
            return ends(n, ".spec") && d != std::string::npos && (n[d] == '.' || n[d] == '-');
        });
    if (kind == "app")
    {
        char nn[16]; std::snprintf(nn, sizeof nn, "%02d", lesson);
        const fs::path f = root / "Apps" / (nn + app) / "expected.spec";
        if (fs::is_regular_file(f, ec)) files.push_back(f);
    }
    std::sort(files.begin(), files.end(), [](const fs::path& a, const fs::path& b) { return a.filename().string() < b.filename().string(); });
    return files;
}

/**
 * @brief   A fingerprint of a check's expectations (ChecksFiles): FNV-1a 64 over each file's name, "\n", its bytes
 *          without '\r', "\n", as 16 hex digits; "" when there is no such file. A result records it when it is
 *          written, the course server reports today's, and the pages say "the checks changed: run again" when the two
 *          differ. hub/src-tauri/src/api.rs checks_hash computes the same.
 */
inline std::string ChecksHash(const fs::path& root, const std::string& kind, int lesson, const std::string& app)
{
    const std::vector<fs::path> files = ChecksFiles(root, kind, lesson, app);
    if (files.empty()) return {};
    unsigned long long h = 14695981039346656037ull;
    auto mix = [&](unsigned char c) { h = (h ^ c) * 1099511628211ull; };
    for (const fs::path& f : files)
    {
        for (unsigned char c : f.filename().string()) mix(c);
        mix('\n');
        std::ifstream in(f, std::ios::binary);
        for (std::istreambuf_iterator<char> it(in), end; it != end; ++it) if (*it != '\r') mix(static_cast<unsigned char>(*it));
        mix('\n');
    }
    char b[17]; std::snprintf(b, sizeof b, "%016llx", h);
    return b;
}

/**
 * @brief   Write @p r as progress/results/<kind>-<NN>.json, keeping the first time it
 *          ever passed, so a later failure can be shown as a regression, not a start.
 * @return  false if there is nowhere to write (not inside the course) or recording is off.
 */
inline bool WriteRecord(const Record& r)
{
    if (const char* off = std::getenv("FRG_NO_RECORD"); off && *off && *off != '0') return false;
    const fs::path dir = ProgressDir();
    if (dir.empty() || r.lesson <= 0) return false;
    std::error_code ec;
    fs::create_directories(dir / "results", ec);
    char name[64]; std::snprintf(name, sizeof name, "%s-%02d%s.json", r.kind.c_str(), r.lesson, r.app.c_str());
    const fs::path file = dir / "results" / name;
    std::string firstPassed = FieldOf(ReadFile(file), "firstPassed");
    const std::string now = Now();
    if (r.pass && firstPassed.empty()) firstPassed = now;

    const fs::path root = CourseRoot();
    std::ostringstream o;
    o << "{\"kind\":" << JsonString(r.kind) << ",\"lesson\":" << r.lesson
      << ",\"status\":\"" << (r.pass ? "pass" : "fail") << "\",\"time\":\"" << now << "\""
      << ",\"firstPassed\":" << (firstPassed.empty() ? std::string("null") : "\"" + firstPassed + "\"")
      << ",\"passed\":" << r.passed << ",\"failed\":" << r.failed
      << ",\"checks\":" << JsonString(root.empty() ? std::string{} : ChecksHash(root, r.kind, r.lesson, r.app)) << ",\"errors\":[";
    for (size_t i = 0; i < r.errors.size(); ++i)
    {
        const RecordError& e = r.errors[i];
        o << (i ? "," : "") << "{\"title\":" << JsonString(e.title) << ",\"detail\":" << JsonString(e.detail)
          << ",\"file\":" << JsonString(e.file) << ",\"line\":" << e.line << "}";
    }
    o << "],\"files\":[";
    bool first = true;
    for (const std::string& f : r.files)
    {
        const fs::path abs = fs::absolute(f, ec);
        if (!fs::exists(abs, ec)) continue;
        std::string rel = root.empty() ? abs.generic_string() : fs::relative(abs, root, ec).generic_string();
        o << (first ? "" : ",") << "{\"path\":" << JsonString(abs.generic_string()) << ",\"rel\":" << JsonString(rel)
          << ",\"content\":" << JsonString(ReadFile(abs)) << "}";
        first = false;
    }
    o << "]}\n";

    const fs::path tmp = file.string() + ".tmp";          // write then rename: a reader never sees half a file
    { std::ofstream f(tmp, std::ios::binary); if (!f) return false; f << o.str(); }
    fs::rename(tmp, file, ec);
    if (ec) { fs::remove(file, ec); fs::rename(tmp, file, ec); }
    return !ec;
}

} // namespace FRG::Course
