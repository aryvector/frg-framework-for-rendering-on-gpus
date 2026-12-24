/**
 * @file    frgcourse.cpp
 * @brief   The course's helper: the local server, result recording for scripts, and
 *          the "check this file" dispatcher.
 *
 *   frgcourse serve [port] [--no-open]     serve the course on localhost and open it
 *   frgcourse record <kind> <NN> pass|fail [--passed n] [--failed n]
 *                    [--error "title|detail"]... [--file path]...
 *   frgcourse check <file>                 run the checks for the lesson this file belongs to
 */
#include "Progress.hpp"

#include <atomic>
#include <cstring>
#include <iostream>
#include <map>
#include <mutex>
#include <regex>
#include <thread>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
using Socket = SOCKET;
static void CloseSocket(Socket s) { closesocket(s); }
static bool BadSocket(Socket s) { return s == INVALID_SOCKET; }
#else
#include <csignal>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
using Socket = int;
static void CloseSocket(Socket s) { close(s); }
static bool BadSocket(Socket s) { return s < 0; }
#endif

namespace fs = std::filesystem;
using namespace FRG::Course;

static std::mutex g_write;          // manual ticks and session writes, one at a time

static std::string Mime(const fs::path& p)
{
    static const std::map<std::string, std::string> m = {
        {".html", "text/html; charset=utf-8"}, {".js", "text/javascript; charset=utf-8"}, {".css", "text/css; charset=utf-8"},
        {".json", "application/json; charset=utf-8"}, {".svg", "image/svg+xml"}, {".png", "image/png"}, {".jpg", "image/jpeg"},
        {".md", "text/plain; charset=utf-8"}, {".txt", "text/plain; charset=utf-8"}, {".spec", "text/plain; charset=utf-8"}};
    auto it = m.find(p.extension().string());
    return it == m.end() ? "application/octet-stream" : it->second;
}

static void Send(Socket c, int code, const std::string& type, const std::string& body, const std::string& extra = "")
{
    const char* reason = code == 200 ? "OK" : code == 302 ? "Found" : code == 400 ? "Bad Request" : code == 404 ? "Not Found" : "Error";
    std::string h = "HTTP/1.1 " + std::to_string(code) + " " + reason + "\r\nContent-Type: " + type +
                    "\r\nContent-Length: " + std::to_string(body.size()) + "\r\nCache-Control: no-store\r\nConnection: close\r\n" + extra + "\r\n";
    h += body;
    size_t off = 0;
    while (off < h.size()) { const int n = send(c, h.data() + off, static_cast<int>(h.size() - off), 0); if (n <= 0) break; off += size_t(n); }
}

static std::string UrlDecode(const std::string& s)
{
    std::string o;
    for (size_t i = 0; i < s.size(); ++i)
    {
        if (s[i] == '%' && i + 2 < s.size() && std::isxdigit((unsigned char)s[i + 1]) && std::isxdigit((unsigned char)s[i + 2]))
        { o += char(std::stoi(s.substr(i + 1, 2), nullptr, 16)); i += 2; }
        else o += s[i];
    }
    return o;
}

/// Every result file, the manual ticks and the session, as one JSON object — concatenated, never parsed.
static std::string ProgressJson(const fs::path& dir)
{
    std::error_code ec;
    auto gather = [&](const fs::path& sub) {
        std::string o = "{"; bool first = true;
        if (fs::exists(dir / sub, ec))
            for (const auto& e : fs::directory_iterator(dir / sub, ec))
                if (e.path().extension() == ".json")
                {
                    const std::string body = ReadFile(e.path());
                    if (body.empty() || body.find('{') == std::string::npos) continue;
                    o += (first ? "" : ",") + JsonString(e.path().stem().string()) + ":" + body; first = false;
                }
        return o + "}";
    };
    std::string session = ReadFile(dir / "session.json");
    if (session.find('{') == std::string::npos) session = "{}";
    // For each result, the fingerprint of its checks as they are on disk now: a result that recorded another one was
    // judged against checks the course has since changed (status.js shows it as "run again").
    std::string now = "{"; bool first = true;
    const fs::path root = CourseRoot();
    static const std::regex key(R"(^(engine|shader|app)-(\d{2,3})([ab]?)$)");
    if (!root.empty() && fs::exists(dir / "results", ec))
        for (const auto& e : fs::directory_iterator(dir / "results", ec))
        {
            std::smatch m; const std::string stem = e.path().stem().string();
            if (e.path().extension() != ".json" || !std::regex_match(stem, m, key)) continue;
            now += (first ? "" : ",") + JsonString(stem) + ":" + JsonString(ChecksHash(root, m[1], std::stoi(m[2]), m[3])); first = false;
        }
    return "{\"results\":" + gather("results") + ",\"manual\":" + gather("manual") + ",\"session\":" + session +
           ",\"checksNow\":" + now + "}}";
}

static bool SafeKey(const std::string& k)
{
    if (k.empty() || k.size() > 40) return false;
    for (char ch : k) if (!std::isalnum((unsigned char)ch) && ch != '-' && ch != '_') return false;
    return true;
}

/// A notes key, <folder>--<stem> such as lessons--57-hashing-a-sky: SafeKey's rule, with room for a lesson's stem.
/// Letters, digits, '-' and '_' only, so no '.', '/' or '\': this check is all that keeps a note's file inside
/// NOTEBOOK/annotations/. Do not loosen it.
static bool NoteKey(const std::string& k)
{
    if (k.empty() || k.size() > 120) return false;
    for (char ch : k) if (!std::isalnum((unsigned char)ch) && ch != '-' && ch != '_') return false;
    return true;
}

/// The body with white space trimmed from both ends.
static std::string Trimmed(const std::string& s)
{
    const size_t a = s.find_first_not_of(" \t\r\n");
    if (a == std::string::npos) return {};
    return s.substr(a, s.find_last_not_of(" \t\r\n") - a + 1);
}

/// Every page's notes as one object, { "<key>": "<the file's text>", ... }. Each file comes back as a string, never
/// parsed here: the page parses each one on its own, so one broken file stops only its own page, and names itself.
static std::string NotesJson(const fs::path& dir)
{
    std::error_code ec;
    std::string o = "{"; bool first = true;
    if (fs::exists(dir, ec))
        for (const auto& e : fs::directory_iterator(dir, ec))
            if (e.path().extension() == ".json" && e.is_regular_file(ec) && NoteKey(e.path().stem().string()))
            {
                o += (first ? "" : ",") + JsonString(e.path().stem().string()) + ":" + JsonString(ReadFile(e.path(), size_t(8) << 20));
                first = false;
            }
    return o + "}";
}

static std::atomic<int> g_port{0};  // the port this server listens on, once bound

/// The value of one header, or "" when the request has none (or has it twice: then it cannot be trusted either way).
static std::string Header(const std::string& head, const std::string& name)
{
    std::string lower = head;
    for (char& ch : lower) ch = char(std::tolower((unsigned char)ch));
    const std::string key = "\r\n" + name + ":";
    const size_t at = lower.find(key);
    if (at == std::string::npos || lower.find(key, at + 1) != std::string::npos) return {};
    const size_t from = at + key.size(), end = head.find("\r\n", from);
    const size_t a = head.find_first_not_of(" \t", from);
    return a >= end ? std::string() : head.substr(a, end - a);
}

/// True when a request came from the course's own pages. A page on another website can still send a request to this
/// machine (the browser lets it, and only hides the answer), so a request must name this server, with its own port, as
/// its Host and, when the browser says where it came from, as its Origin. That also turns away a site whose name was
/// pointed at 127.0.0.1, which could otherwise read the answers too.
static bool HostIsThisServer(const std::string& head)
{
    const std::string port = std::to_string(g_port.load());
    const std::string host = Header(head, "host");
    return host == "localhost:" + port || host == "127.0.0.1:" + port;
}

static bool FromCourse(const std::string& head)
{
    const std::string port = std::to_string(g_port.load());
    const std::string origin = Header(head, "origin");
    if (!HostIsThisServer(head)) return false;
    return origin.empty() || origin == "http://localhost:" + port || origin == "http://127.0.0.1:" + port;
}

/// The file a static request names, or an empty path when it is not a file inside the course folder. On Windows a
/// path such as "/Windows/win.ini" or "\Windows\win.ini" is not absolute (it has no drive), yet root / it is the root
/// of the drive: so a path with any root or drive is refused, and the file's real path must still lie inside the course.
static fs::path StaticFile(const fs::path& root, const std::string& path)
{
    std::error_code ec;
    const fs::path rel = fs::path(path.substr(1)).lexically_normal();
    const std::string rs = rel.generic_string();
    if (rel.has_root_name() || rel.has_root_directory() || rs.find(':') != std::string::npos || rs.rfind("..", 0) == 0)
        return {};
    fs::path file = root / rel;
    if (fs::is_directory(file, ec)) file /= "index.html";
    if (!fs::is_regular_file(file, ec)) return {};
    std::error_code e1, e2, e3;
    const fs::path real = fs::weakly_canonical(file, e1), realRoot = fs::weakly_canonical(root, e2);
    const fs::path inside = fs::relative(real, realRoot, e3);
    if (e1 || e2 || e3 || inside.empty() || inside.is_absolute() || inside.generic_string().rfind("..", 0) == 0) return {};
    return file;
}

static void Handle(Socket c, fs::path root)
{
    std::string req; char buf[8192];
    size_t headerEnd = std::string::npos;
    while (headerEnd == std::string::npos && req.size() < 1 << 20)
    {
        const int n = recv(c, buf, sizeof buf, 0);
        if (n <= 0) { CloseSocket(c); return; }
        req.append(buf, size_t(n)); headerEnd = req.find("\r\n\r\n");
    }
    if (headerEnd == std::string::npos) { CloseSocket(c); return; }
    std::istringstream first(req.substr(0, req.find("\r\n")));
    std::string method, target; first >> method >> target;
    size_t length = 0;
    const std::regex cl("\r\n[Cc]ontent-[Ll]ength: *([0-9]+)");
    std::smatch m;
    const std::string head = req.substr(0, headerEnd + 2);
    if (std::regex_search(head, m, cl))   // more than 9 digits is past any limit here, and would overflow stoul
        length = m[1].length() > 9 ? size_t(4) << 20 : std::min<size_t>(std::stoul(m[1].str()), 4 << 20);
    std::string body = req.substr(headerEnd + 4);
    while (body.size() < length) { const int n = recv(c, buf, sizeof buf, 0); if (n <= 0) break; body.append(buf, size_t(n)); }
    std::string path = UrlDecode(target.substr(0, target.find('?')));
    const fs::path progress = ProgressDir();   // the same place the tools record to (FRG_PROGRESS_DIR, or <course>/progress)

    // Every request must name this server as its Host (a site whose name was pointed at 127.0.0.1 is turned away);
    // a write or an /api/ request must also come from the course's own pages.
    if (!HostIsThisServer(head) || ((method == "POST" || path.rfind("/api/", 0) == 0) && !FromCourse(head)))
    { Send(c, 400, "text/plain", "not from the course's own pages"); }
    else if (path == "/api/progress") { Send(c, 200, "application/json; charset=utf-8", ProgressJson(progress)); }
    else if (method == "POST" && path.rfind("/api/mark/", 0) == 0)
    {
        const std::string key = path.substr(10);
        if (!SafeKey(key) || body.find('{') == std::string::npos) { Send(c, 400, "text/plain", "bad key or body"); }
        else
        {
            std::lock_guard<std::mutex> lk(g_write); std::error_code ec;
            fs::create_directories(progress / "manual", ec);
            if (body.find("\"done\":false") != std::string::npos) fs::remove(progress / "manual" / (key + ".json"), ec);
            else std::ofstream(progress / "manual" / (key + ".json"), std::ios::binary) << body;
            Send(c, 200, "application/json", "{\"ok\":true}");
        }
    }
    else if (method == "POST" && path == "/api/session")
    {
        if (body.find('{') == std::string::npos || body.size() > 4096) { Send(c, 400, "text/plain", "bad body"); }
        else
        {
            std::lock_guard<std::mutex> lk(g_write); std::error_code ec;
            fs::create_directories(progress, ec);
            std::ofstream(progress / "session.json", std::ios::binary) << body;
            Send(c, 200, "application/json", "{\"ok\":true}");
        }
    }
    else if (method == "GET" && path == "/api/notes")
    {
        std::string all;
        {   // under the write lock: on Windows a file open for reading cannot be replaced, and its save would fail
            std::lock_guard<std::mutex> lk(g_write);
            all = NotesJson(root / "NOTEBOOK" / "annotations");
        }
        Send(c, 200, "application/json; charset=utf-8", all);
    }
    else if (method == "POST" && path.rfind("/api/notes/", 0) == 0)
    {
        // One page's highlights and questions: the whole array, every time. [] deletes the page's file.
        const std::string key = path.substr(11);
        const std::string notes = Trimmed(body);
        if (!NoteKey(key) || body.size() != length || length >= (size_t(4) << 20) ||
            notes.size() < 2 || notes.front() != '[' || notes.back() != ']')
        { Send(c, 400, "text/plain", "bad key or body"); }
        else
        {
            std::lock_guard<std::mutex> lk(g_write); std::error_code ec;
            const fs::path dir = root / "NOTEBOOK" / "annotations";
            const fs::path file = dir / (key + ".json");
            fs::create_directories(dir, ec);
            bool ok = true;
            if (Trimmed(notes.substr(1, notes.size() - 2)).empty()) { fs::remove(file, ec); ok = !ec; }
            else
            {
                // Written beside it, then moved over it: a failed write never leaves half a file.
                const fs::path part = dir / (key + ".json.part");
                { std::ofstream f(part, std::ios::binary); f << notes; f.close(); ok = bool(f); }
                if (ok) { fs::rename(part, file, ec); ok = !ec; }
                if (!ok) fs::remove(part, ec);
            }
            if (ok) Send(c, 200, "application/json", "{\"ok\":true}");
            else Send(c, 500, "text/plain", "could not write NOTEBOOK/annotations/" + key + ".json");
        }
    }
    else if (path == "/" || path == "/resume") { Send(c, 302, "text/plain", "", "Location: /assets/resume.html\r\n"); }
    else
    {
        // Static files, never outside the course folder.
        const fs::path file = StaticFile(root, path);
        if (file.empty()) Send(c, 404, "text/plain", "not found");
        else Send(c, 200, Mime(file), ReadFile(file, size_t(64) << 20));
    }
    CloseSocket(c);
}

static int Serve(int port, bool open)
{
    const fs::path root = CourseRoot();
    if (root.empty()) { std::cerr << "  run this from inside the course folder\n"; return 1; }
#ifdef _WIN32
    WSADATA wsa; WSAStartup(MAKEWORD(2, 2), &wsa);
#else
    std::signal(SIGPIPE, SIG_IGN);             // a browser that closed its connection must not end the server
#endif
    Socket s = socket(AF_INET, SOCK_STREAM, 0);
    int yes = 1; setsockopt(s, SOL_SOCKET, SO_REUSEADDR, reinterpret_cast<const char*>(&yes), sizeof yes);
    sockaddr_in a{}; a.sin_family = AF_INET; a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);   // this machine only
    int bound = 0;
    for (int p = port; p < port + 10 && !bound; ++p)
    {
        a.sin_port = htons(static_cast<unsigned short>(p));
        if (bind(s, reinterpret_cast<sockaddr*>(&a), sizeof a) == 0) { bound = p; g_port = p; }
    }
    if (!bound || listen(s, 32) != 0) { std::cerr << "  no free port from " << port << " to " << port + 9 << "\n"; return 1; }
    const std::string url = "http://localhost:" + std::to_string(bound) + "/";
    std::cout << "\n  The course is at " << url << "\n  Keep this window open while you work; close it to stop.\n\n" << std::flush;
    if (open)
    {
#ifdef _WIN32
        const int r = std::system(("start \"\" \"" + url + "\"").c_str());
#else
        const int r = std::system(("xdg-open \"" + url + "\" >/dev/null 2>&1").c_str());
#endif
        if (r != 0) std::cout << "  (could not open a browser: open " << url << " yourself)\n" << std::flush;
    }
    for (;;)
    {
        Socket c = accept(s, nullptr, nullptr);
        if (BadSocket(c)) continue;
        std::thread(Handle, c, root).detach();     // one thread each: browsers hold idle connections open
    }
}

static int RecordCmd(int argc, char** argv)
{
    if (argc < 5) { std::cerr << "  usage: frgcourse record <kind> <NN>[a|b] pass|fail [options]\n"; return 2; }
    Record r; r.kind = argv[2]; r.lesson = std::atoi(argv[3]); r.pass = std::strcmp(argv[4], "pass") == 0;
    // An app lesson has two apps, named by the lesson's number and a letter: 56a, 56b.
    const std::string id = argv[3];
    const size_t digits = id.find_first_not_of("0123456789");
    if (digits != std::string::npos)
    {
        r.app = id.substr(digits);
        if (r.kind != "app" || (r.app != "a" && r.app != "b"))
        { std::cerr << "  " << id << ": only an app is named with a letter after its number (56a, 56b)\n"; return 2; }
    }
    for (int i = 5; i < argc; ++i)
    {
        const std::string a = argv[i];
        if (a == "--file" && i + 1 < argc) r.files.push_back(argv[++i]);
        else if (a == "--passed" && i + 1 < argc) r.passed = std::atoi(argv[++i]);
        else if (a == "--failed" && i + 1 < argc) r.failed = std::atoi(argv[++i]);
        else if (a == "--errors-from" && i + 1 < argc)
        {
            // A shadertool log: every "FAILED   <title>" line, with the line after it as the detail.
            std::istringstream log(ReadFile(argv[++i]));
            std::string line, pending;
            auto trim = [](std::string s) { const size_t a = s.find_first_not_of(" \t\r"); const size_t b = s.find_last_not_of(" \t\r");
                                            return a == std::string::npos ? std::string{} : s.substr(a, b - a + 1); };
            while (std::getline(log, line))
            {
                const size_t f = line.find("FAILED");
                if (f != std::string::npos) { if (!pending.empty()) r.errors.push_back({pending, "", "", 0}); pending = trim(line.substr(f + 6)); continue; }
                if (!pending.empty() && !trim(line).empty()) { r.errors.push_back({pending, trim(line), "", 0}); pending.clear(); }
            }
            if (!pending.empty()) r.errors.push_back({pending, "", "", 0});
        }
        else if (a == "--error" && i + 1 < argc)
        {
            const std::string e = argv[++i]; const size_t bar = e.find('|');
            r.errors.push_back({e.substr(0, bar), bar == std::string::npos ? "" : e.substr(bar + 1), "", 0});
        }
    }
    if (r.kind != "engine" && r.kind != "shader" && r.kind != "app") { std::cerr << "  kind must be engine, shader or app\n"; return 2; }
    return WriteRecord(r) ? 0 : 1;
}

// ---- check: run the right tool for a file, then print its failures for VS Code -------------

/// The errors array of a result file this helper's recorder wrote (its own format, not general JSON).
static std::vector<RecordError> ErrorsOf(const std::string& json)
{
    std::vector<RecordError> out;
    size_t at = json.find("\"errors\":[");
    if (at == std::string::npos) return out;
    at += 10;
    auto str = [&](const std::string& key, size_t from, size_t limit) {
        const size_t k = json.find("\"" + key + "\":\"", from);
        if (k == std::string::npos || k > limit) return std::string{};
        std::string v; size_t i = k + key.size() + 4;
        for (; i < json.size() && json[i] != '"'; ++i)
        {
            if (json[i] != '\\' || i + 1 >= json.size()) { v += json[i]; continue; }
            const char e = json[++i];
            if (e == 'n') v += '\n'; else if (e == 't') v += '\t'; else if (e == 'r') v += '\r';
            else if (e == 'u' && i + 4 < json.size()) { v += char(std::stoi(json.substr(i + 1, 4), nullptr, 16)); i += 4; }
            else v += e;
        }
        return v;
    };
    while (at < json.size() && json[at] == '{')
    {
        const size_t end = json.find("},{\"title\"", at);
        const size_t limit = end == std::string::npos ? json.find("}],\"files\"", at) : end;
        if (limit == std::string::npos) break;
        RecordError e{str("title", at, limit), str("detail", at, limit), str("file", at, limit), 0};
        const size_t ln = json.find("\"line\":", at);
        if (ln != std::string::npos && ln < limit + 2) e.line = std::atoi(json.c_str() + ln + 7);
        out.push_back(e);
        if (end == std::string::npos) break;
        at = end + 2;
    }
    return out;
}

static int LessonOfHeader(const fs::path& h)
{
    const std::string t = ReadFile(h, 8192);
    // the first lessons/NN after "Design discussion", which may wrap to the next comment line (UniqueHandle.hpp)
    const size_t d = t.find("Design discussion");
    const size_t k = d == std::string::npos ? d : t.find("lessons/", d);
    return k == std::string::npos || k - d > 200 ? 0 : std::atoi(t.c_str() + k + 8);
}

static int CheckCmd(const std::string& arg)
{
    const fs::path root = CourseRoot();
    if (root.empty()) { std::cerr << "  run this from inside the course folder\n"; return 2; }
    std::error_code ec;
    const fs::path file = fs::weakly_canonical(fs::absolute(arg, ec), ec);
    const std::string rel = fs::relative(file, root, ec).generic_string();
    const std::string name = file.filename().string(), ext = file.extension().string();
    auto num = [](const std::string& s, size_t from) { return std::atoi(s.c_str() + from); };
    std::string kind, cmd; int lesson = 0;
    std::smatch m;
    std::string app;                                   // "a" or "b": one of an app lesson's two apps
    if (std::regex_search(rel, m, std::regex("^Apps/([0-9]+)([ab])/")))
    { lesson = num(m[1].str(), 0); kind = "app"; app = m[2].str(); }
    else if (std::regex_search(rel, m, std::regex("^apps/lesson([0-9]+)/")))    // a lesson's one older app
    { lesson = num(m[1].str(), 0); kind = "app"; }
    else if (std::regex_search(rel, m, std::regex("^frg/tests/Test([0-9]+)")))
    { lesson = num(m[1].str(), 0); kind = "engine"; }
    else if (rel.rfind("frg/include/", 0) == 0)
    { lesson = LessonOfHeader(file); kind = "engine"; }
    else if (rel.rfind("frg/src/", 0) == 0)
    {
        // frg/src/<Module>/X.cpp implements frg/include/<Module>/X.hpp; failing that, the first engine header it includes.
        kind = "engine";
        lesson = LessonOfHeader(root / "frg/include" / file.parent_path().filename() / (file.stem().string() + ".hpp"));
        const std::string text = ReadFile(file);
        const std::regex inc("#include\\s+<([A-Za-z0-9_]+/[A-Za-z0-9_]+\\.hpp)>");
        for (auto it = std::sregex_iterator(text.begin(), text.end(), inc); !lesson && it != std::sregex_iterator(); ++it)
            lesson = LessonOfHeader(root / "frg/include" / (*it)[1].str());
    }
    else if (std::regex_search(rel, m, std::regex("^lessons/([0-9]+)-")))
    {
        lesson = num(m[1].str(), 0);
        char t[32]; std::snprintf(t, sizeof t, "Apps/%02da/README.md", lesson);
        char o[40]; std::snprintf(o, sizeof o, "apps/lesson%02d/README.md", lesson);   // one older app
        kind = (fs::exists(root / t, ec) || fs::exists(root / o, ec)) ? "app" : "engine";
    }
    else if (std::regex_search(ext, std::regex("^\\.(frag|vert|comp|mesh|task|rgen|rmiss|rchit|rahit|rint|rcall)$")))
    {
        kind = "shader";
        if (std::regex_search(name, m, std::regex("(?:lesson|L)([0-9]+)")) || std::regex_search(name, m, std::regex("^([0-9]+)[-_.]")))
            lesson = num(m[1].str(), 0);
        else
        {
            const std::string folder = file.parent_path().filename().string();   // kept: matches point into it
            if (std::regex_search(folder, m, std::regex("([0-9]+)"))) lesson = num(m[1].str(), 0);
        }
    }
    if (!lesson)
    {
        std::cout << "  Which lesson is " << rel << " for? Put the number in its name (lesson02.frag, 02-orange.frag)\n"
                     "  or its folder, or open the lesson page, a header, an app or your frg/src file and run this again.\n";
        return 2;
    }
    char nn[8]; std::snprintf(nn, sizeof nn, "%02d", lesson);
#ifdef _WIN32
    if (kind == "app")    cmd = "RunApps.bat " + std::to_string(lesson) + app;
    if (kind == "engine") cmd = "frg\\TestEngine.bat " + std::to_string(lesson) + " upto";
    if (kind == "shader") cmd = "shadertool.bat \"" + file.string() + "\" --check shader-specs/lesson" + nn + ".spec";
#else
    if (kind == "app")    cmd = "./RunApps.sh " + std::to_string(lesson) + app;
    if (kind == "engine") cmd = "frg/TestEngine.sh " + std::to_string(lesson) + " upto";
    if (kind == "shader")
    {
        std::string quoted = "'";                      // for sh: every character but ' stands for itself inside '...'
        for (const char ch : file.string()) quoted += ch == '\'' ? std::string("'\\''") : std::string(1, ch);
        cmd = "./shadertool.sh " + quoted + "' --check shader-specs/lesson" + nn + ".spec";
    }
#endif
    std::cout << "  Lesson " << lesson << ": " << cmd << "\n\n" << std::flush;
    if (const char* dry = std::getenv("FRG_CHECK_DRY"); dry && *dry && *dry != '0') return 0;   // for the course's own tests
    fs::current_path(root, ec);
    const std::string started = Now();
#ifndef _WIN32
    const int rc = std::system(cmd.c_str());
#else
    const int rc = std::system(("cmd /c \".\\" + cmd + "\"").c_str());   // .\: found without the current-folder search
#endif

    // Every result recorded by this run, as file:line: error: lines the Problems panel reads.
    int problems = 0;
    for (const auto& e : fs::directory_iterator(ProgressDir() / "results", ec))
    {
        const std::string json = ReadFile(e.path());
        if (FieldOf(json, "time") < started || json.find("\"status\":\"fail\"") == std::string::npos) continue;
        for (const RecordError& err : ErrorsOf(json))
        {
            std::string where = err.file.empty() ? (kind == "shader" ? file.generic_string() : (root / rel).generic_string()) : err.file;
            std::string detail = err.detail; for (char& ch : detail) if (ch == '\n') ch = ' ';
            std::cout << where << ":" << (err.line ? err.line : 1) << ": error: " << e.path().stem().string() << ": " << err.title
                      << (detail.empty() ? "" : " — " + detail) << "\n";
            ++problems;
        }
    }
    std::cout << (problems ? "\n  " + std::to_string(problems) + " problem(s) listed above and in VS Code's Problems panel.\n"
                           : (rc == 0 ? "\n  All passing.\n" : "\n")) << std::flush;
    return rc == 0 ? 0 : 1;
}

int main(int argc, char** argv)
{
    const std::string cmd = argc > 1 ? argv[1] : "";
    if (cmd == "serve")
    {
        int port = 8123; bool open = true;
        for (int i = 2; i < argc; ++i) { if (std::strcmp(argv[i], "--no-open") == 0) open = false; else port = std::atoi(argv[i]); }
        return Serve(port, open);
    }
    if (cmd == "record") return RecordCmd(argc, argv);
    if (cmd == "check" && argc > 2) return CheckCmd(argv[2]);
    const char* usage =
        "  frgcourse serve [port] [--no-open]    serve the course on localhost and open it\n"
        "  frgcourse record <kind> <NN>[a|b] pass|fail [--passed n] [--failed n] [--error \"title|detail\"]\n"
        "                   [--errors-from log] [--file path]...   record a result for the course pages\n"
        "  frgcourse check <file>                run the checks for the lesson this file belongs to\n";
    if (cmd == "help" || cmd == "--help") { std::cout << usage; return 0; }
    std::cerr << usage;
    return 2;
}
