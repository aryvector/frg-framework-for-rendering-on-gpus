# Lesson 05: the page blocks that are not run, the wrong versions its By-hand answers describe, and what the compiler
# says about the lines the page says it refuses or warns about. Read by frgtools/traces.py 05.
# Each wrong version is one change to the lesson's own answer (answer/include or answer/src), which traces.py builds
# and links ahead of the reference engine (CORRECTIONS C8). Each is mutations.py's mistake where it has one.
H = 'answer:Devices/ApiVersion.hpp'

NOT_CODE = {
    'cd frg': 'commands for the terminal',
}

X = 'answer:src/Devices/Extensions.cpp'
LOG_CPP = 'answer:src/Core/Log.cpp'
INST = 'answer:src/Devices/Instance.cpp'
# The two loops of Plan, as the answer has them: planning the optional names first is one wrong version.
REQ = '    for (const std::string& name : required)\n    {\n        if (Contains(plan.enable, name) || Contains(plan.missingRequired, name))\n            continue;                                     // named twice: once is enough\n        if (Contains(available, name))\n            plan.enable.push_back(name);\n        else\n            plan.missingRequired.push_back(name);\n    }\n'
OPT = '    for (const std::string& name : optional)\n    {\n        if (Contains(plan.enable, name) || Contains(plan.missingRequired, name) || Contains(plan.missingOptional, name))\n            continue;                                     // already planned, as required or as optional\n        if (Contains(available, name))\n            plan.enable.push_back(name);\n        else\n            plan.missingOptional.push_back(name);\n    }\n'

VARIANTS = [
    # Step 8
    ('withoutpatch_drops_variant', H, '    return FromPacked(packed_ & ~0xFFFu);', '    return ApiVersion{Major(), Minor()};'),
    # Step 9
    ('compare_packed', H,
     '    if (const std::weak_ordering byMajor = Major() <=> other.Major(); byMajor != 0)\n        return byMajor;\n'
     '    return Minor() <=> other.Minor();',
     '    return packed_ <=> other.packed_;'),
    ('compare_minor_first', H,
     '    if (const std::weak_ordering byMajor = Major() <=> other.Major(); byMajor != 0)\n        return byMajor;\n'
     '    return Minor() <=> other.Minor();',
     '    if (const std::weak_ordering byMinor = Minor() <=> other.Minor(); byMinor != 0)\n        return byMinor;\n'
     '    return Major() <=> other.Major();'),
    ('equal_packed', H, '    return Major() == other.Major() && Minor() == other.Minor();', '    return packed_ == other.packed_;'),
    # Step 10
    ('plan_stops_at_first', X, '        else\n            plan.missingRequired.push_back(name);\n',
     '        else\n        {\n            plan.missingRequired.push_back(name);\n            return plan;\n        }\n'),
    ('plan_optional_ignores_required', X,
     '        if (Contains(plan.enable, name) || Contains(plan.missingRequired, name) || Contains(plan.missingOptional, name))',
     '        if (Contains(plan.enable, name))'),
    ('plan_sorted', X, '    return plan;\n}\n} // namespace', '    std::sort(plan.enable.begin(), plan.enable.end());\n    return plan;\n}\n} // namespace'),
    ('plan_optional_first', X, REQ + OPT, OPT + REQ),
    # Step 11
    ('file_cut_at_slash', LOG_CPP, 'const std::string file = std::filesystem::path(record.file).filename().string();',
     "const std::string file = record.file.substr(record.file.rfind('/') + 1);"),
    ('pad_gt', LOG_CPP, '    if (out.size() >= width)', '    if (out.size() > width)'),
    # Step 12
    ('dispatch_no_lock', LOG_CPP, '    std::lock_guard lock(State().mutex);   // one message at a time, so lines from two threads never interleave\n', ''),
    ('reset_keeps_sinks', LOG_CPP, '    State().perCategory.clear();\n    State().sinks.clear();\n}', '    State().perCategory.clear();\n}'),
    # Step 13
    ('file_truncates', LOG_CPP, 'state_->out.open(path, std::ios::app);', 'state_->out.open(path);'),
    ('file_no_flush', LOG_CPP, "<< FormatLogRecord(record) << '\\n' << std::flush;", "<< FormatLogRecord(record) << '\\n';"),
    # Step 14
    ('end_twice', LOG_CPP, '    if (written_)\n        return *this;\n    written_ = true;\n', '    written_ = true;\n'),
    ('destructor_no_end', LOG_CPP, '        *this << End();      // a message nobody ended is written now\n', ''),
    ('enabled_gt', LOG_CPP, '&& record_.level >= needed;', '&& record_.level > needed;'),
    ('enabled_general_only', LOG_CPP,
     'Log::LevelFor(categorySet_ ? std::string_view(record_.category) : std::string_view("General"))', 'Log::LevelFor("General")'),
    # Step 15
    ('double_to_string', LOG_CPP,
     '    char text[64];\n    const auto end = std::to_chars(text, text + sizeof text, value).ptr;   // the shortest text that reads back exactly\n'
     '    record_.message.append(text, end);\n',
     '    record_.message.append(std::to_string(value));\n'),
    ('float_as_double', LOG_CPP, 'std::to_chars(text, text + sizeof text, value).ptr;   // shortest as a float',
     'std::to_chars(text, text + sizeof text, double(value)).ptr;   // shortest as a float'),
    ('path_native_string', LOG_CPP, 'return *this << path.generic_string();', 'return *this << path.string();'),
    # Step 16
    ('vkformat_number_only', LOG_CPP, '(*this << "VkFormat(" << static_cast<long long>(value) << \')\')', '(*this << static_cast<long long>(value))'),
    # Step 17
    ('warnings_counted', LOG_CPP, 'if (level >= LogLevel::Error && level != LogLevel::Off)', 'if (level >= LogLevel::Warning && level != LogLevel::Off)'),
    ('count_shared', LOG_CPP, 'thread_local uint64_t    t_validationErrors = 0;', 'uint64_t    t_validationErrors = 0;'),
    # Step 18
    ('assert_under_lock', LOG_CPP, '    {\n        std::lock_guard lock(g_assertMutex);\n        handler = g_assertHandler;',
     '    std::lock_guard lock(g_assertMutex);\n    {\n        handler = g_assertHandler;'),
    # Step 19
    ('addflags_replaces', INST, 'desc_.flags |= flags;', 'desc_.flags = flags;'),
    # Step 20
    ('chain_same_pointer_allowed', INST,
     '        if (added == structure)\n        {\n            AssertionFailed("unique sType", "the same structure was added twice");\n            return *this;\n        }\n', ''),
]

LOG = '#include <Core/Log.hpp>\nusing namespace FRG::Core;\n'
API = '#include <Devices/ApiVersion.hpp>\nusing namespace FRG::Devices;\n'
COMPILES = [
    # Step 8: what cl (MSVC 19.51, TestEngine.bat's flags) says about a definition that does not match its declaration
    ('static_repeated_refused', 'struct V { static constexpr int F() noexcept; };\nstatic constexpr int V::F() noexcept { return 1; }\n',
     'error', "error C2724: 'V::F': 'static' should not be used on member functions defined at file scope"),
    ('constexpr_left_out_refused', 'struct V { constexpr int G() const noexcept; };\nint V::G() const noexcept { return 1; }\n',
     'error', "error C2475: 'V::G': redefinition; 'constexpr' specifier mismatch"),
    ('noexcept_left_out_refused', 'struct V { constexpr int G() const noexcept; };\nconstexpr int V::G() const { return 1; }\n',
     'error', "error C2382: 'V::G': redefinition; different exception specifications"),
    # Step 11: at TestEngine.bat's /W3, cl says nothing about an enum value a switch does not name (C4062 is off by
    # default; compilers.out shows /W4 silent too, and /w34062 turning it on)
    ('switch_unnamed_value_silent', 'enum class E { A, B, C };\nconst char* Name(E e) { switch (e) { case E::A: return "A"; case E::B: return "B"; } return "?"; }\n',
     'ok', ''),
    # Step 11: clang++ 22.1 warns about it by default
    ('switch_unnamed_value_clang', 'enum class E { A, B, C };\nconst char* Name(E e) { switch (e) { case E::A: return "A"; case E::B: return "B"; } return "?"; }\n',
     'warning', "enumeration value 'C' not handled in switch", 'clang++'),
    # Step 8: WithoutPatch's result dropped
    ('withoutpatch_dropped_warns', API + 'void f() { ApiVersion v{1, 3, 275}; v.WithoutPatch(); }\n', 'warning',
     'returns a modified copy; the original is unchanged'),
    # Step 5: a member function declared after FRG_LOG_CATEGORY, before any public:, then called from outside
    ('category_then_private', '#include <Core/Macros.hpp>\nclass Widget final\n{\n    FRG_LOG_CATEGORY(Widget)\n    void Draw() {}\n};\n'
     'void f() { Widget w; w.Draw(); }\n', 'error', "error C2248: 'Widget::Draw': cannot access private member declared in class 'Widget'"),
    # Step 14: LogMessage cannot be copied or moved, so a named local cannot be returned; a temporary can
    ('named_message_returned_refused', LOG + 'LogMessage F(std::source_location where) { LogMessage m(LogLevel::Info, where); return m; }\n',
     'error', "error C2280: 'FRG::Core::LogMessage::LogMessage(const FRG::Core::LogMessage &)': attempting to reference a deleted function"),
    # Step 9: C++20 writes no == from a hand-written <=>
    ('eq_not_from_handwritten_spaceship', '#include <compare>\nstruct A { int x; std::weak_ordering operator<=>(const A& o) const { return x <=> o.x; } };\n'
     'bool f(A a, A b) { return a == b; }\n', 'error', ''),
    ('lt_from_handwritten_spaceship', '#include <compare>\nstruct A { int x; std::weak_ordering operator<=>(const A& o) const { return x <=> o.x; } };\n'
     'bool f(A a, A b) { return a < b; }\n', 'ok', ''),
    # Step 12: std::less<> lets a map of std::string keys be searched with a std::string_view as it is
    ('map_less_finds_view', '#include <map>\n#include <string>\n#include <string_view>\n'
     'bool f(const std::map<std::string, int, std::less<>>& m, std::string_view k) { return m.find(k) != m.end(); }\n', 'ok', ''),
    ('map_default_refuses_view', '#include <map>\n#include <string>\n#include <string_view>\n'
     'bool f(const std::map<std::string, int>& m, std::string_view k) { return m.find(k) != m.end(); }\n', 'error', ''),
    ('temporary_message_returned_compiles', LOG + 'LogMessage F(std::source_location where) { return LogMessage(LogLevel::Info, where); }\n',
     'ok', ''),
]
