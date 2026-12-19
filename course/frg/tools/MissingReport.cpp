// MissingReport - turns a failed link into a list of what to write, one lesson at a time.
//
//   MissingReport <build log> <include dir> <lesson asked for, 0 for all> <how to run a lesson> [--stubs <dir>]
//
// TestEngine.bat compiles this once and runs it when the tests do not link. It reads GNU ld's
// "undefined reference to `X'" and MSVC's "unresolved external symbol "X" (?...)", works out which lesson's
// test file needed each function, and prints only the earliest unfinished lesson's functions, grouped by the
// file you write them in: src/<Module>/<Name>.cpp for ordinary functions, the header itself for templates and
// constexpr. A whole engine's worth of names at once helps nobody; one lesson's, sorted by file, is a to-do list.
//
// With --stubs it also writes stand-ins for the missing functions (WriteStubs), so TestEngine can run every test that
// needs none of them, and say of each other test which function it is waiting for.
//
// It uses the standard library only, so it builds before a line of the engine exists.
#include <algorithm>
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
#if __has_include(<cxxabi.h>)
#include <cxxabi.h>
#endif

namespace fs = std::filesystem;

namespace
{
constexpr int kUnknown = -1;   // a reference from shared test code or a header: no lesson named
constexpr int kBonus = 1000;   // TestBonus.cpp

std::string ReplaceAll(std::string s, const std::regex& re, const std::string& with)
{
    std::string previous;
    while (previous != s) { previous = s; s = std::regex_replace(s, re, with); }
    return s;
}

// A demangled name, as a person would write it: no calling conventions, no allocator arguments, std::string
// rather than its full template, no "FRG::Module::" in front, and one entry per template rather than per instantiation.
std::string Tidy(std::string n)
{
    static const std::vector<std::pair<std::regex, std::string>> once = {
        {std::regex(R"(operator<=>)"), "operator@SPACESHIP@"},
        {std::regex(R"(operator<<)"), "operator@SHIFT@"},
        {std::regex(R"(^(public|private|protected): )"), ""},
        {std::regex(R"(^static )"), ""},
        {std::regex(R"(^virtual )"), ""},
        {std::regex(R"(__cdecl ?|__ptr64)"), ""},                       // MSVC: also std::function<void __cdecl(int)>
        {std::regex(R"(\bunsigned __int64\b)"), "unsigned long long"},  // MSVC prints long long as __int64
        {std::regex(R"(\b__int64\b)"), "long long"},
        {std::regex(R"(std::__cxx11::basic_string<char, std::char_traits<char>, std::allocator<char> >)"), "std::string"},
        {std::regex(R"(class std::basic_string<char,struct std::char_traits<char>,class std::allocator<char> >)"), "std::string"},
        {std::regex(R"(std::basic_string_view<char, std::char_traits<char> >)"), "std::string_view"},
        {std::regex(R"(class std::basic_string_view<char,struct std::char_traits<char> >)"), "std::string_view"},
        {std::regex(R"(std::filesystem::__cxx11::path)"), "std::filesystem::path"},
        {std::regex(R"(class std::filesystem::path)"), "std::filesystem::path"},
        {std::regex(R"(\[abi:cxx11\])"), ""},
        {std::regex(R"(\(anonymous namespace\)::|`anonymous namespace'::)"), ""},
        {std::regex(R"(DOCTEST_ANON_SUITE_\d+::)"), ""},
        {std::regex(R"(, 18446744073709551615ul>)"), ">"},
        {std::regex(R"(,-1>)"), ">"},
        {std::regex(R"(\b(class|struct|enum) )"), ""},
        {std::regex(R"(\(void\))"), "()"},                                  // MSVC: Get(void)const -> Get() const
        {std::regex(R"(std::array<float, ?3(?:ul)?>)"), "Vec3"},             // the alias the headers use, which the linker forgets
        {std::regex(R"(\)const\b)"), ") const"},
        {std::regex(R"( ,)"), ","},
    };
    for (const auto& [re, with] : once) n = std::regex_replace(n, re, with);
    n = ReplaceAll(n, std::regex(R"(, ?std::allocator<(?:[^<>]|<[^<>]*>)*> ?>)"), ">");
    n = ReplaceAll(n, std::regex(R"(<[^<>]*>::)"), "::");            // UniqueHandle<int, D>::Get -> UniqueHandle::Get
    n = ReplaceAll(n, std::regex(R"(<(?:[^<>]|<[^<>]*>)*>::)"), "::"); // Result<std::vector<VkCommandBuffer_T*> >::Value -> Result::Value
    n = std::regex_replace(n, std::regex(R"(\bFRG::\w+::)"), "");
    n = std::regex_replace(n, std::regex("@SPACESHIP@"), "<=>");
    n = std::regex_replace(n, std::regex("@SHIFT@"), "<<");
    n = std::regex_replace(n, std::regex(R"(\s+)"), " ");
    n = std::regex_replace(n, std::regex(R"( ([&*]))"), "$1");                          // MSVC "T &" -> "T&", as GNU writes it
    n = std::regex_replace(n, std::regex(R"(,(\S))"), ", $1");                          // MSVC "int,D" -> "int, D"
    n = std::regex_replace(n, std::regex(R"( >)"), ">");                                  // Get<std::string > -> Get<std::string>
    n = std::regex_replace(n, std::regex(R"(\)( const)?(&&?)\s*$)"), ")$1 $2");         // MSVC "Name()&" -> "Name() &", as declared
    while (!n.empty() && n.back() == ' ') n.pop_back();
    return n;
}

// The function's own qualified name: what comes before its parameter list, after any return type. Angle
// brackets are tracked so "(anonymous namespace)" inside a template argument is not taken for the list.
// The function's own qualified name, and the rest (its parameter list and qualifiers): what comes before the
// parameter list, after any return type. Angle brackets are tracked, so "(anonymous namespace)" inside a
// template argument is not taken for the list; operators contain < > ( and spaces, so the operator is held
// aside as "operator@" while scanning, then put back.
std::pair<std::string, std::string> SplitName(const std::string& raw)
{
    static const std::regex op(R"(operator(?:<=>|<<=|>>=|<<|>>|<=|>=|<|>|\(\)|\s+\w+))");
    std::smatch held;
    std::string s = raw, original;
    if (std::regex_search(raw, held, op)) { original = held.str(); s = held.prefix().str() + "operator@" + held.suffix().str(); }
    int depth = 0; size_t open = s.size();
    for (size_t i = 0; i < s.size(); ++i) {
        if (s[i] == '<') ++depth;
        else if (s[i] == '>') --depth;
        else if (s[i] == '(' && depth == 0) { open = i; break; }
    }
    std::string head = s.substr(0, open);
    depth = 0; size_t start = 0;
    for (size_t i = 0; i < head.size(); ++i) {
        if (head[i] == '<') ++depth;
        else if (head[i] == '>') --depth;
        else if (head[i] == ' ' && depth == 0) start = i + 1;
    }
    std::string name = head.substr(start);
    if (const size_t at = name.find("operator@"); at != std::string::npos) name.replace(at, 9, original);
    return {name, s.substr(open)};
}

std::string QualifiedName(const std::string& raw) { return SplitName(raw).first; }

bool IsTemplate(const std::string& raw)
{
    // The operator's own < and << are not template brackets: operator<<(LogMessage&, Error const&) is an ordinary
    // function, written in a .cpp. Counted as a template, it was sent to the header, where defining it breaks the link
    // (found 3 November). operator|<SubgroupOp> still counts: its <SubgroupOp> follows the operator.
    static const std::regex ownBrackets(R"(operator(?:<=>|<<=|<<|<=|<))");
    const std::string q = std::regex_replace(QualifiedName(raw), ownBrackets, "operator@");
    return q.find('<') != std::string::npos || (raw.rfind("vtable for", 0) == 0 && raw.find('<') != std::string::npos);
}

struct Headers
{
    std::map<std::string, std::string> typeFile;       // class or struct -> the header declaring it
    std::map<std::string, std::string> functionFile;   // function -> the header declaring it (never one that only calls it)
    std::multimap<std::string, std::pair<std::string, std::string>> overloads;   // function -> (header, declaration): every one
    std::map<std::string, std::vector<std::string>> pieces;   // header -> its text split at ; { }, comments removed
};

// A header split at ; { and }: a declaration is exactly one piece. Matching short pieces keeps every regex
// here small and single-line, which every standard library's std::regex handles - no multiline flag, no
// pattern run across a whole file. Only outside parentheses: a default argument such as `std::string name = {}`
// would otherwise cut its declaration in two, and the function would be placed by its last parameter's type.
std::vector<std::string> Pieces(const std::string& text)
{
    std::vector<std::string> out; std::string current; int depth = 0;
    for (char c : text) {
        if (c == '(') ++depth;
        else if (c == ')' && depth > 0) --depth;
        if (depth == 0 && (c == ';' || c == '{' || c == '}')) { out.push_back(current); current.clear(); }
        else current += c == '\n' || c == '\r' || c == '\t' ? ' ' : c;
    }
    out.push_back(current);
    return out;
}

Headers ReadHeaders(const fs::path& dir)
{
    Headers h;
    const std::regex type(R"(\b(?:class|struct)\s+(\w+)(?:\s+final)?\s*(?::.*)?$|\bnamespace\s+(\w+)\s*$)");
    // A declaration, not a call: it starts with a type, not with return, if, or an assignment.
    const std::regex declaration(
        R"(^\s*(?:(?:public|private|protected)\s*:\s*)?(?!return\b|if\b|while\b|for\b|switch\b|else\b|case\b|throw\b|using\b|typedef\b))"
        R"((?:\[\[nodiscard\]\]\s*)?(?:(?:static|inline|constexpr|virtual|explicit|friend)\s+)*[\w:<>,*&\s]*?\b(\w+)\s*\(.*\)[^=()]*(?:=\s*\w+\s*)?$)");
    std::error_code ec;
    std::vector<fs::path> files;
    for (const auto& e : fs::recursive_directory_iterator(dir, ec))
        if (e.path().extension() == ".hpp") files.push_back(e.path());
    std::sort(files.begin(), files.end());
    for (const auto& f : files) {
        std::ifstream in(f); std::stringstream ss; ss << in.rdbuf();
        const std::string name = fs::relative(f, dir).generic_string();   // Module/Name.hpp: its .cpp is src/Module/Name.cpp
        std::string raw = ss.str(), stripped;                  // comments out: a line of prose inside /** */ can look
        for (size_t i = 0; i < raw.size();) {                  // like a declaration, and swallow the real one after it
            if (raw.compare(i, 2, "/*") == 0) { const size_t end = raw.find("*/", i + 2); i = end == std::string::npos ? raw.size() : end + 2; }
            else if (raw.compare(i, 2, "//") == 0) { while (i < raw.size() && raw[i] != '\n') ++i; }
            else if (raw[i] == '#') { while (i < raw.size() && raw[i] != '\n') ++i; }   // preprocessor lines
            else stripped += raw[i++];
        }
        h.pieces[name] = Pieces(stripped);
        // Definitions first: `class Instance;` in Device.hpp is only a forward declaration, and headers are read in name order,
        // so it used to claim Instance for Device.hpp - and learners were told to write Instance::Create in src/Devices/Device.cpp
        // (found 28 September). A class or struct is claimed by the header that opens its body.
        static const std::regex definition(R"(\b(?:class|struct)\s+(\w+)(?:\s+final)?\s*(?::[^;{]*)?\{)");
        for (auto it = std::sregex_iterator(stripped.begin(), stripped.end(), definition); it != std::sregex_iterator(); ++it)
            h.typeFile.emplace((*it)[1].str(), name);
    }
    for (const auto& [name, pieces] : h.pieces)
        for (const std::string& piece : pieces) {
            std::smatch m;
            if (std::regex_search(piece, m, type)) {
                const std::string owner = m[1].matched ? m[1].str() : m[2].str();
                if (owner != "frg" && owner != "detail" && owner != "test") h.typeFile.emplace(owner, name);
            }
        }
    for (const auto& [name, pieces] : h.pieces)
        for (const std::string& piece : pieces)
            if (std::smatch m; piece.size() < 2000 && std::regex_search(piece, m, declaration)) {
                h.functionFile.emplace(m[1], name);
                h.overloads.emplace(m[1], std::make_pair(name, piece));
            }
    return h;
}

struct Missing
{
    std::string shown;      // tidied, for the list
    std::string file;       // where to write it
    bool inHeader{false};
    bool testTypes{false};
    std::vector<std::string> testTypeNames;   // those types' names, to say which they are
    std::string header;     // the header declaring it, when found  // instantiated with a test's own types (in an anonymous namespace or a doctest suite)
};

Missing Place(const std::string& raw, const Headers& headers)
{
    Missing m;
    {
        auto [name, rest] = SplitName(raw);
        name = std::regex_replace(Tidy(name), std::regex(R"((~\w+)<.*$)"), "$1");     // ~UniqueHandle<int, D> -> ~UniqueHandle
        name = std::regex_replace(name, std::regex(R"(\b(\w+)::(\1)<.*$)"), "$1::$2"); // MSVC: UniqueHandle::UniqueHandle<int, D>
        m.shown = raw.rfind("vtable for", 0) == 0 ? Tidy(raw) : name + Tidy(rest);
    }
    m.testTypes = raw.find("anonymous namespace") != std::string::npos || raw.find("DOCTEST_ANON") != std::string::npos;
    {
        static const std::regex anon(R"((?:\(anonymous namespace\)|`anonymous namespace')::(\w+))");   // GNU, MSVC
        for (std::sregex_iterator it(raw.begin(), raw.end(), anon), end; it != end; ++it)
            if (std::find(m.testTypeNames.begin(), m.testTypeNames.end(), (*it)[1].str()) == m.testTypeNames.end())
                m.testTypeNames.push_back((*it)[1].str());
    }
    std::string q = Tidy(QualifiedName(raw));
    q = std::regex_replace(q, std::regex(R"(^vtable for )"), "");
    // The class a member belongs to, or the function itself: the first name after any namespaces we strip.
    std::vector<std::string> parts;                          // split at :: outside template arguments only:
    {                                                        // Get<std::string> is one part, not "Get<std" and "string>"
        int depth = 0; size_t from = 0;
        for (size_t i = 0; i < q.size(); ++i) {
            if (q[i] == '<') ++depth;
            else if (q[i] == '>') --depth;
            else if (depth == 0 && q.compare(i, 2, "::") == 0) { parts.push_back(q.substr(from, i - from)); from = i + 2; ++i; }
        }
        parts.push_back(q.substr(from));
    }
    const std::string last = parts.back();
    std::string owner = parts.size() >= 2 ? parts[parts.size() - 2] : last;
    if (owner == "test") owner = last;
    // The class by its name alone: Result<std::vector<VkCommandBuffer_T*> > is Result. With its arguments on, it matched no class,
    // and a member with no second route - operator bool - was placed in no header at all (found 28 September, Lesson 15).
    owner = owner.substr(0, owner.find('<'));
    std::string header;
    std::string bare;
    if (std::smatch op; std::regex_search(last, op, std::regex(R"(^operator(?:<=>|<<=|>>=|<<|>>|<=|>=|\(\)|\s+\w+|[^<\s]+))")))
        bare = op.str();                                                            // operator<< stays whole
    else
        bare = std::regex_replace(last, std::regex(R"(<.*)"), "");                  // Get<double> -> Get
    // A member of a nested type belongs with its outermost class: CommandPool::PoolDeleter::operator() is written in
    // Command.cpp. Looked up by the nested name alone, PoolDeleter matched another header's own PoolDeleter, and the
    // learner was sent to src/Descriptors/BindlessTable.cpp (found 3 November, Lesson 15). So the outermost known class decides.
    for (size_t i = 0; i + 1 < parts.size() && header.empty(); ++i) {
        const std::string outer = parts[i].substr(0, parts[i].find('<'));
        if (outer == "test" || outer == "detail") continue;
        if (auto it = headers.typeFile.find(outer); it != headers.typeFile.end()) header = it->second;
    }
    if (header.empty() && parts.size() >= 2) if (auto it = headers.typeFile.find(owner); it != headers.typeFile.end()) header = it->second;
    // A free function overloaded across headers, NameOf(LogLevel) in Log.hpp and NameOf(ErrorCode) in Result.hpp: the
    // header whose declaration takes the same first parameter type. By name alone, the first header in name order took
    // them all, and NameOf(ErrorCode) was sent to src/Core/Log.cpp (found 3 November, Lesson 10).
    if (header.empty() && headers.overloads.count(bare) > 1 && std::regex_match(bare, std::regex(R"(\w+)"))) {
        const std::string params = m.shown.substr(std::min(m.shown.find('('), m.shown.size()));
        std::smatch firstType;
        if (std::regex_search(params, firstType, std::regex(R"(^\(\s*(?:const\s+)?(?:\w+::)*(\w+))"))) {
            const std::regex takes("\\b" + bare + R"(\s*\(\s*(?:const\s+)?(?:\w+::)*)" + firstType[1].str() + "\\b");
            for (auto [it, end] = headers.overloads.equal_range(bare); it != end; ++it)
                if (std::regex_search(it->second.second, takes)) { header = it->second.first; break; }
        }
    }
    if (header.empty()) if (auto it = headers.functionFile.find(bare); it != headers.functionFile.end()) header = it->second;
    if (header.empty()) if (auto it = headers.typeFile.find(bare); it != headers.typeFile.end()) header = it->second;
    // A free operator template, operator|<SubgroupOp>: written once, in the header whose template declares it, not where
    // the type it was used with lives (found 3 November: Flags' operators were sent to PhysicalDevice.hpp, SubgroupOp's).
    if (header.empty() && bare.rfind("operator", 0) == 0 && QualifiedName(raw).find(bare + "<") != std::string::npos) {
        const std::string params = m.shown.substr(std::min(m.shown.find('('), m.shown.size()));
        std::smatch firstType;
        const std::string first = std::regex_search(params, firstType, std::regex(R"(^\(\s*(?:const\s+)?(\w+))")) ? firstType[1].str() : "";
        std::string spaced = bare.substr(8);
        for (const auto& [name, pieces] : headers.pieces) {
            for (const std::string& piece : pieces) {
                std::string flat; for (char c : piece) if (c != ' ') flat += c;
                if (flat.find("template") != std::string::npos && flat.find("operator" + spaced + "(") != std::string::npos
                    && (first.empty() || flat.find(first) != std::string::npos)) { header = name; break; }
            }
            if (!header.empty()) break;
        }
    }
    if (header.empty()) {                                      // a free operator: the header of a type it takes
        static const std::regex word(R"(\b([A-Z]\w*))");
        const std::string params = m.shown.substr(std::min(m.shown.find('('), m.shown.size()));
        for (std::sregex_iterator i(params.begin(), params.end(), word), e; i != e; ++i)     // the last type: Error in
            if (auto it = headers.typeFile.find((*i)[1]); it != headers.typeFile.end()) header = it->second;   // (LogMessage&, Error)
    }
    bool isConstexpr = false;
    if (!header.empty()) {
        std::string escaped = std::regex_replace(bare, std::regex(R"([.^$|()\[\]{}*+?\\])"), R"(\$&)");
        escaped = std::regex_replace(escaped, std::regex(R"(^operator)"), "operator\\s*");
        const std::regex declares(R"((?:^|[^\w])constexpr\b.*\b)" + escaped + R"(\s*\()");
        for (const std::string& piece : headers.pieces.at(header))
            if (piece.find("constexpr") != std::string::npos && std::regex_search(piece, declares)) { isConstexpr = true; break; }
    }
    // An explicit specialisation, template <> ... Get<std::string>(...), is an ordinary function: declared in the header,
    // defined once in the .cpp. Sent to the header as a template, it would be defined in every file that includes it, and
    // the link would fail on the duplicates (found 3 November, ParsedArguments::Get, Lesson 10).
    bool specialised = false;
    if (!header.empty() && IsTemplate(raw))
        for (const std::string& piece : headers.pieces.at(header)) {
            std::string flat; for (char c : piece) if (c != ' ') flat += c;
            if (flat.rfind("template<>", 0) == 0 && flat.find(bare + "<") != std::string::npos) { specialised = true; break; }
        }
    m.inHeader = (IsTemplate(raw) && !specialised) || isConstexpr;
    m.header = header;
    if (header.empty()) m.file = m.inHeader ? "the header that declares it" : "src/";
    else m.file = m.inHeader ? header : "src/" + header.substr(0, header.size() - 4) + ".cpp";

    // "vtable for MemorySink" names nothing a learner writes. A class's vtable is emitted with the first of its virtual
    // functions that is not inline, so what is missing is those functions: name them (found 3 November, Lesson 05).
    const bool gnuVtable = raw.rfind("vtable for ", 0) == 0, msvcVtable = raw.find("`vftable'") != std::string::npos;
    if (gnuVtable || msvcVtable) {
        std::string type = gnuVtable ? raw.substr(11) : std::regex_replace(raw, std::regex(R"(^const |::`vftable'.*$)"), "");
        type = Tidy(type);
        std::vector<std::string> virtuals;
        if (!header.empty()) {
            const auto& pieces = headers.pieces.at(header);
            const std::regex opens(R"(\b(?:class|struct)\s+)" + type + R"(\b(?:\s+final)?\s*(?::[^;{]*)?$)");
            const std::regex member(R"(\b(~?\w+)\s*\([^()]*\)[^()]*\b(?:override|final)\b|\bvirtual\b[^(]*\b(~?\w+)\s*\()");
            const std::regex another(R"(\b(?:class|struct)\s+\w+(?:\s+final)?\s*(?::[^;{]*)?$)");
            bool inside = false;
            for (const std::string& piece : pieces) {
                if (!inside) { inside = std::regex_search(piece, opens); continue; }
                if (std::regex_search(piece, another)) break;
                std::smatch v;
                if (std::regex_search(piece, v, member)) virtuals.push_back(type + "::" + (v[1].matched ? v[1].str() : v[2].str()));
            }
        }
        std::string list;
        for (size_t i = 0; i < virtuals.size(); ++i) list += (i ? ", " : "") + virtuals[i];
        m.shown = (list.empty() ? type + "'s virtual functions" : list) + "  (the linker reports "
                  + (virtuals.size() == 1 ? "it" : "them") + " missing as the vtable for " + type + ")";
    }
    return m;
}

int LessonOfLine(const std::string& line)
{
    static const std::regex test(R"(Test(\d{2,3})[A-Za-z]*\.(?:cpp|obj|o)\b)");
    if (line.find("TestBonus") != std::string::npos) return kBonus;
    std::smatch m;
    if (std::regex_search(line, m, test)) return std::stoi(m[1]);
    return kUnknown;
}

std::string Two(int n) { std::string s = std::to_string(n); return s.size() < 2 ? "0" + s : s; }

// A GNU-mangled name (_ZN3frg6Buffer5WriteE...) as GNU ld would have printed it without --no-demangle. Anything else,
// and anything the demangler refuses, comes back as it was.
std::string Demangled(const std::string& name)
{
#if __has_include(<cxxabi.h>)
    if (name.rfind("_Z", 0) == 0) {
        int status = 0;
        char* out = abi::__cxa_demangle(name.c_str(), nullptr, nullptr, &status);
        if (status == 0 && out) { std::string s = out; std::free(out); return s; }
        std::free(out);
    }
#endif
    return name;
}

// What a stand-in can take the place of. A function: a stand-in function. A vtable (the table of a class's virtual
// functions, emitted with the first of them): a table whose every entry is a stand-in, so any virtual call on the class
// says what it is waiting for. Anything else (a variable, type information) cannot be stood in for: with one of those
// missing nothing is written, and the tests wait for the whole list, as before the stand-ins existed.
enum class Kind { Function, Vtable, Other };
Kind KindOf(const std::string& raw)
{
    if (raw.rfind("vtable for ", 0) == 0 || raw.find("`vftable'") != std::string::npos) return Kind::Vtable;
    for (const char* prefix : {"VTT for", "typeinfo for", "typeinfo name for", "guard variable for", "construction vtable"})
        if (raw.rfind(prefix, 0) == 0) return Kind::Other;
    return raw.find('(') != std::string::npos ? Kind::Function : Kind::Other;
}

std::string CString(const std::string& s)
{
    std::string o;
    for (char c : s) { if (c == '\\' || c == '"') o += '\\'; o += c; }
    return o;
}

// Stand-ins for every missing function, so the tests link anyway and each one runs if it needs none of them.
//   MissingStubs.cpp  one extern "C" function per missing one. Called, it prints "FRG_WAITING_FOR <function>, in <file>"
//                     and ends the process at once: the test that called it is waiting for that function.
//   MissingStubs.rsp  the linker options binding each missing name to its stand-in: GNU ld's --defsym, or MSVC link's
//                     /ALTERNATENAME (which applies only to a name nothing else defines - exactly these).
// A stand-in never returns, so what it was declared to take or return, or whether it was noexcept, never matters.
void WriteStubs(const fs::path& dir, const std::map<std::string, int>& firstLesson,
                const std::map<std::string, std::set<std::string>>& linkerNames, const Headers& headers, bool msvc)
{
    std::error_code ec;
    fs::remove(dir / "MissingStubs.cpp", ec);
    fs::remove(dir / "MissingStubs.rsp", ec);
    for (const auto& [raw, lesson] : firstLesson)
        if (KindOf(raw) == Kind::Other) return;
    if (!msvc)                                     // --defsym needs the mangled name: a demangled log cannot be bound
        for (const auto& [raw, names] : linkerNames)
            for (const std::string& linked : names)
                if (linked.rfind("_Z", 0) != 0) return;
    std::ofstream cpp(dir / "MissingStubs.cpp"), rsp(dir / "MissingStubs.rsp");
    cpp << "// MissingStubs.cpp - written by MissingReport for this build only; deleted and written again by every build.\n"
           "// Each function not written yet is linked to one of these, so a test that needs none of them can run.\n"
           "#include <cstdio>\n#include <cstdlib>\n\nnamespace\n{\n"
           "[[noreturn]] void WaitingFor(const char* what)\n{\n"
           "    std::fprintf(stdout, \"\\nFRG_WAITING_FOR %s\\n\", what);\n    std::fflush(stdout);\n    std::_Exit(86);\n}\n}\n\n";
    int n = 0;
    for (const auto& [raw, names] : linkerNames) {
        const Missing m = Place(raw, headers);
        const bool vtable = KindOf(raw) == Kind::Vtable;
        const std::string label = m.shown + ", in " + m.file;
        for (const std::string& linked : names) {
            const std::string stub = "frg_missing_" + std::to_string(n++);
            cpp << "extern \"C\" void " << stub << "() { WaitingFor(\"" << CString(label) << "\"); }\n";
            std::string target = stub;
            if (vtable) {                          // every slot, offsets and type information included, is the stand-in
                target = stub + "_table";
                cpp << "extern \"C\" { void (*" << target << "[64])() = {";
                for (int i = 0; i < 64; ++i) cpp << (i ? ", " : "") << stub;
                cpp << "}; }\n";
            }
            if (msvc) rsp << "/ALTERNATENAME:" << linked << "=" << target << "\n";
            else rsp << "-Wl,--defsym=" << linked << "=" << target << "\n";
        }
    }
}
}   // namespace

int main(int argc, char** argv)
{
    if (argc < 5) { std::cerr << "usage: MissingReport <build log> <include dir> <lesson or 0> <run command>\n"; return 2; }
    const int asked = std::atoi(argv[3]);
    const std::string run = argv[4];
    const Headers headers = ReadHeaders(argv[2]);

    // --stubs <dir>: also write <dir>/MissingStubs.cpp and <dir>/MissingStubs.rsp, which let the tests link anyway (see
    // WriteStubs). Only TestEngine passes it; the list printed is the same either way.
    std::string stubDir;
    for (int i = 5; i + 1 < argc; ++i) if (std::string(argv[i]) == "--stubs") stubDir = argv[i + 1];

    // GNU ld names a symbol as it was linked against: demangled by default, mangled under --no-demangle.
    // MSVC prints both: "readable" (?decorated).
    static const std::regex gnu(R"(undefined reference to [`'](.+)'\s*$)");
    static const std::regex msvc(R"re(unresolved external symbol "(.+?)" \((\?[^)\s]+)\))re");
    // A C function (vkCmdDrawMeshTasksEXT called directly) is written bare, without quotes or a decorated name.
    static const std::regex msvcC(R"re(unresolved external symbol ([A-Za-z_]\w*)(?=\s|$))re");
    std::map<std::string, int> firstLesson;   // raw symbol -> earliest lesson that needs it (unknown if none named)
    std::map<std::string, std::set<std::string>> linkerNames;   // raw symbol -> the names the linker could not find for it
    bool msvcLog = false;
    std::ifstream log(argv[1]);
    for (std::string line; std::getline(log, line);) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        std::smatch m;
        std::string raw, linked;
        if (std::regex_search(line, m, gnu)) { linked = m[1]; raw = Demangled(linked); }
        else if (std::regex_search(line, m, msvc)) { raw = m[1]; linked = m[2]; msvcLog = true; }
        else if (std::regex_search(line, m, msvcC)) { raw = m[1]; linked = m[1]; msvcLog = true; }
        else continue;
        const int lesson = LessonOfLine(line);
        auto [it, added] = firstLesson.emplace(raw, lesson);
        if (!added && lesson != kUnknown && (it->second == kUnknown || lesson < it->second)) it->second = lesson;
        linkerNames[raw].insert(linked);
    }
    if (firstLesson.empty()) return 1;
    // A function written in an earlier lesson than the first test that calls it: named for the lesson that writes it.
    // Lesson 26 writes Image::Create (its tests make images through ImageBuilder::Build); Lesson 48's are the first to call it.
    static const std::pair<const char*, int> kWrittenIn[] = {{"FRG::Resources::Image::Create(", 26}};
    for (auto& [raw, lesson] : firstLesson)
        for (const auto& [name, writer] : kWrittenIn)
            if (raw.find(name) != std::string::npos) lesson = writer;

    // One line per function, however many instantiations, in the earliest lesson any of them is needed by: Result's members
    // are Lesson 10's to write, even when Lesson 15's tests are the first to use them with a vector.
    std::map<std::string, std::pair<int, Missing>> byShown;
    for (const auto& [raw, lesson] : firstLesson) {
        Missing m = Place(raw, headers);
        auto [it, added] = byShown.emplace(m.shown, std::make_pair(lesson, m));
        if (!added && lesson != kUnknown && (it->second.first == kUnknown || lesson < it->second.first)) it->second.first = lesson;
    }
    std::map<int, std::vector<Missing>> byLesson;
    for (auto& [shown, entry] : byShown) byLesson[entry.first].push_back(std::move(entry.second));
    if (!stubDir.empty()) WriteStubs(stubDir, firstLesson, linkerNames, headers, msvcLog);
    // A reference from shared code (a header's inline function, the test support) names no test file. It belongs
    // to the lesson whose tests use the same header - learned from the references that do name one.
    std::map<std::string, int> lessonOfHeader;
    for (const auto& [lesson, l] : byLesson)
        if (lesson != kUnknown && lesson != kBonus)
            for (const auto& m : l)
                if (!m.header.empty() && (!lessonOfHeader.count(m.header) || lesson < lessonOfHeader[m.header])) lessonOfHeader[m.header] = lesson;
    if (byLesson.count(kUnknown)) {
        auto shared = std::move(byLesson[kUnknown]); byLesson.erase(kUnknown);
        int fallback = kUnknown;
        for (const auto& [lesson, l] : byLesson) if (lesson != kBonus) fallback = lesson;   // the latest lesson in the build
        if (asked > 0) fallback = asked;
        if (fallback == kUnknown) fallback = 0;
        for (auto& m : shared) {
            const auto it = lessonOfHeader.find(m.header);
            byLesson[it != lessonOfHeader.end() ? it->second : fallback].push_back(std::move(m));
        }
    }
    // --every-lesson: a maintainer's check, not for learners. Every function the log names, lesson by lesson, with the
    // file it would be sent to, one per line, so a whole engine's attribution can be read through at once.
    for (int i = 5; i < argc; ++i)
        if (std::string(argv[i]) == "--every-lesson") {
            for (const auto& [lesson, l] : byLesson)
                for (const auto& m : l) std::cout << Two(lesson) << "\t" << m.file << "\t" << m.shown << "\n";
            return 0;
        }

    int first = kUnknown;
    for (const auto& [lesson, l] : byLesson) { first = lesson; break; }
    const auto& list = byLesson[first];
    const std::string name = first == kBonus ? "the harder problems" : first == 0 ? "the lessons asked for" : "lesson " + Two(first);

    std::cout << "\nNot implemented yet";
    if (first != kBonus && first != 0 && asked > 0 && first < asked)
        std::cout << ". You asked for lesson " << Two(asked) << "; lesson " << Two(first) << " comes before it and is not finished";
    std::cout << ": " << name << " needs " << list.size() << (list.size() == 1 ? " function." : " functions.") << "\n";

    std::map<std::string, std::vector<const Missing*>> byFile;
    for (const auto& m : list) byFile[(m.inHeader ? "1" : "0") + m.file].push_back(&m);
    for (auto& [key, items] : byFile) {
        const bool header = key[0] == '1';
        const std::string file = key.substr(1);
        std::cout << "\n  " << file << (header ? ", at YOUR IMPLEMENTATION GOES HERE  (templates and constexpr live in the header)" : "") << "\n";
        std::sort(items.begin(), items.end(), [](const Missing* a, const Missing* b) { return a->shown < b->shown; });
        for (const Missing* m : items) std::cout << "    " << m->shown << "\n";
    }

    size_t later = 0; std::vector<int> laterLessons;
    for (const auto& [lesson, l] : byLesson) if (lesson != first) { later += l.size(); laterLessons.push_back(lesson); }
    if (later > 0) {
        std::cout << "\n  ...and " << later << " more for ";
        for (size_t i = 0; i < laterLessons.size(); ++i) {
            if (i) std::cout << (i + 1 == laterLessons.size() ? " and " : ", ");
            std::cout << (laterLessons[i] == kBonus ? std::string("the harder problems") : "lesson " + Two(laterLessons[i]));
        }
        std::cout << ", after this one.\n";
    }
    // Lesson 0 is no lesson: when every name comes from shared code and none was asked for, the plain command.
    const int again = first == 0 ? asked : first;
    std::cout << "\nWrite these, then run  " << run << (first == kBonus ? std::string(" bonus") : again == 0 ? std::string() : " " + std::to_string(again))
              << "  again.\n";
    if (list.end() != std::find_if(list.begin(), list.end(), [](const Missing& m) { return m.testTypes; })) {
        // Name the test types actually in the list, so the sentence never mentions one this lesson does not have.
        std::vector<std::string> names;
        for (const auto& m : list)
            for (const auto& n : m.testTypeNames)
                if (std::find(names.begin(), names.end(), n) == names.end()) names.push_back(n);
        std::sort(names.begin(), names.end());
        std::string said;
        for (size_t i = 0; i < names.size() && i < 3; ++i) said += (i ? (i + 1 == std::min<size_t>(names.size(), 3) ? " and " : ", ") : "") + names[i];
        std::cout << "Names like " << (said.empty() ? std::string("these") : said) << " are the tests' own types: they use your template with\n"
                     "them. Write the template once, in its header, and every one of those lines is done.\n";
    }
    return 1;
}
