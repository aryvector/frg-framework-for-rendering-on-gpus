# Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
"""Lesson 05's mutations: each one change to the reference engine's Lesson 05 code; Test05Instance.cpp and Test05Log.cpp
must catch every one.
    python3 mutations.py <course folder> > mutations.out      (Git Bash or cmd; TestEngine.bat finds cl)
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), as TestEngine.bat builds: cl, /W3.
Each mutation edits refimpl.cpp (or, for the version functions, engine_reference/include/Devices/ApiVersion.hpp, where the
reference keeps them), puts it in a copy of the course's frg/ as its only source (src/Reference.cpp), and runs
TestEngine.bat 5 there, as the learner runs it from a Windows prompt (Git's Unix tools off PATH). TestEngine.bat builds
every file again on each run. ONLY='name|name' runs only those (a name that matches none runs only "unchanged").
Each search string must occur exactly once in the file it edits.
Verdicts: CAUGHT (a test fails or crashes), MISSED (every test passes). A mutation named "(does not compile)" is a
definition the compiler must refuse: CAUGHT when the build fails, its first error line printed in place of the failed
tests. Any other mutation that does not build is BROKEN (the mutation itself is wrong). A mutation named "(passes)" is one
the page says no test here sees: it prints MISSED, and the page calls its rule "checked only by reading it".
Not here, because no test can decide them: local time against UTC (a machine set to UTC gives the same text), and
Enabled() without its Off check for the category (equivalent: no level is above Off, so the comparison already fails)."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path
C =Path(sys.argv[1]); H = Path('MAINTAINERS/engine_reference')
SRC = {'refimpl.cpp': (H / 'refimpl.cpp').read_text(encoding='utf-8'), 'ApiVersion.hpp': (H / 'include' / 'Devices' / 'ApiVersion.hpp').read_text(encoding='utf-8')}
M = [
    # Step 8
    ('WithoutPatch: drops the variant', 'ApiVersion.hpp', '    return FromPacked(packed_ & ~0xFFFu);', '    return ApiVersion{Major(), Minor(), 0u};'),
    ('WithoutPatch: patch kept', 'ApiVersion.hpp', '    return FromPacked(packed_ & ~0xFFFu);', '    return FromPacked(packed_);'),
    ('FromPacked: patch field dropped', 'ApiVersion.hpp', '    v.packed_ = packed;\n', '    v.packed_ = packed & ~0xFFFu;\n'),
    ('FromPacked: static repeated (does not compile)', 'ApiVersion.hpp', 'constexpr ApiVersion ApiVersion::FromPacked(uint32_t packed) noexcept', 'static constexpr ApiVersion ApiVersion::FromPacked(uint32_t packed) noexcept'),
    ('WithoutPatch: constexpr left out (does not compile)', 'ApiVersion.hpp', 'constexpr ApiVersion ApiVersion::WithoutPatch() const noexcept', 'ApiVersion ApiVersion::WithoutPatch() const noexcept'),
    ('WithoutPatch: noexcept left out (does not compile)', 'ApiVersion.hpp', 'constexpr ApiVersion ApiVersion::WithoutPatch() const noexcept', 'constexpr ApiVersion ApiVersion::WithoutPatch() const'),
    # Step 9
    ('version: <=> on the packed word', 'ApiVersion.hpp', '    if (const auto c = Major() <=> other.Major(); c != 0) { return c; }\n    return Minor() <=> other.Minor();', '    return Packed() <=> other.Packed();'),
    ('version: <=> on major only', 'ApiVersion.hpp', '    if (const auto c = Major() <=> other.Major(); c != 0) { return c; }\n    return Minor() <=> other.Minor();', '    return Major() <=> other.Major();'),
    ('version: == on the packed word', 'ApiVersion.hpp', '    return Major() == other.Major() && Minor() == other.Minor();', '    return packed_ == other.packed_;'),
    ('version: minor before major', 'ApiVersion.hpp', '    if (const auto c = Major() <=> other.Major(); c != 0) { return c; }\n    return Minor() <=> other.Minor();', '    if (const auto c = Minor() <=> other.Minor(); c != 0) { return c; }\n    return Major() <=> other.Major();'),
    # Step 10
    ('plan: missing required twice', 'refimpl.cpp', 'else if(!Has(p.missingRequired,x)) p.missingRequired.push_back(x); }', 'else p.missingRequired.push_back(x); }'),
    ('plan: optional ignores required', 'refimpl.cpp', 'for(const auto& x:o){ if(Has(p.enable,x)||Has(p.missingRequired,x)) continue;', 'for(const auto& x:o){ if(Has(p.enable,x)) continue;'),
    ('plan: stops at the first missing', 'refimpl.cpp', 'else if(!Has(p.missingRequired,x)) p.missingRequired.push_back(x); }', 'else if(!Has(p.missingRequired,x)) { p.missingRequired.push_back(x); return p; } }'),
    ('plan: optional planned first', 'refimpl.cpp', '    for(const auto& x:r){ if(Has(a,x)){ if(!Has(p.enable,x)) p.enable.push_back(x);} \n                          else if(!Has(p.missingRequired,x)) p.missingRequired.push_back(x); }\n    for(const auto& x:o){ if(Has(p.enable,x)||Has(p.missingRequired,x)) continue;\n                          if(Has(a,x)) p.enable.push_back(x);\n                          else if(!Has(p.missingOptional,x)) p.missingOptional.push_back(x); }\n', '    for(const auto& x:o){ if(Has(p.enable,x)||Has(p.missingRequired,x)) continue;\n                          if(Has(a,x)) p.enable.push_back(x);\n                          else if(!Has(p.missingOptional,x)) p.missingOptional.push_back(x); }\n    for(const auto& x:r){ if(Has(a,x)){ if(!Has(p.enable,x)) p.enable.push_back(x);} \n                          else if(!Has(p.missingRequired,x)) p.missingRequired.push_back(x); }\n'),
    ('plan: missing optional fails the plan', 'refimpl.cpp', 'else if(!Has(p.missingOptional,x)) p.missingOptional.push_back(x); }', 'else if(!Has(p.missingRequired,x)) p.missingRequired.push_back(x); }'),
    ('plan: everything offered enabled', 'refimpl.cpp', '    ExtensionPlan p;\n    for(const auto& x:r)', '    ExtensionPlan p; p.enable = a;\n    for(const auto& x:r)'),
    ('plan: names matched ignoring case', 'refimpl.cpp', '    return std::find(v.begin(),v.end(),s)!=v.end(); }', '    return std::any_of(v.begin(),v.end(),[&](const std::string& t){ return t.size()==s.size() && std::equal(t.begin(),t.end(),s.begin(),[](char x,char y){ return std::tolower((unsigned char)x)==std::tolower((unsigned char)y); }); }); }'),
    ('plan: enabled list sorted', 'refimpl.cpp', 'p.missingOptional.push_back(x); }\n    return p; }', 'p.missingOptional.push_back(x); }\n    std::sort(p.enable.begin(),p.enable.end());\n    return p; }'),
    # Step 11
    ('pad: > not >=', 'refimpl.cpp', 'if (s.size() >= width) return s + "  ";', 'if (s.size() > width) return s + "  ";'),
    ('pad: cut to the column', 'refimpl.cpp', 'if (s.size() >= width) return s + "  ";', 'if (s.size() >= width) return s.substr(0, width);'),
    ('format: the full path', 'refimpl.cpp', 'const std::string file = std::filesystem::path(r.file).filename().string();', 'const std::string file = r.file;'),
    ('format: path cut at the last /', 'refimpl.cpp', 'const std::string file = std::filesystem::path(r.file).filename().string();', "const std::string file = r.file.substr(r.file.rfind('/') + 1);"),
    ('format: a 12-hour clock', 'refimpl.cpp', 'ms / 3600000u, ', 'ms / 3600000u % 12u, '),
    ('format: level column 8 wide', 'refimpl.cpp', 'Padded(NameOf(r.level), 9)', 'Padded(NameOf(r.level), 8)'),
    ('format: category column 16 wide', 'refimpl.cpp', 'Padded(r.category, 18)', 'Padded(r.category, 16)'),
    ('format: later lines at 40', 'refimpl.cpp', 'out += "\\n" + std::string(41, \' \')', 'out += "\\n" + std::string(40, \' \')'),
    ('format: a newline at the end', 'refimpl.cpp', '    return out;\n}\nvoid ConsoleSink::Write', '    return out + "\\n";\n}\nvoid ConsoleSink::Write'),
    ('NameOf: WARN', 'refimpl.cpp', 'case LogLevel::Warning: return "WARNING";', 'case LogLevel::Warning: return "WARN";'),
    # Step 12
    ('dispatch: without its lock', 'refimpl.cpp', 'void Log::Dispatch(const LogRecord& record) {\n    std::lock_guard lock(State().mutex);\n', 'void Log::Dispatch(const LogRecord& record) {\n'),
    ('dispatch: no console fallback', 'refimpl.cpp', 'if (State().sinks.empty()) { static ConsoleSink console; console.Write(record); return; }', 'if (State().sinks.empty()) return;'),
    ('log: starts at Debug (passes)', 'refimpl.cpp', '    LogLevel level = LogLevel::Info;\n    std::map', '    LogLevel level = LogLevel::Debug;\n    std::map'),
    ('reset: back to Debug', 'refimpl.cpp', 'void Log::Reset() { std::lock_guard lock(State().mutex); State().level = LogLevel::Info;', 'void Log::Reset() { std::lock_guard lock(State().mutex); State().level = LogLevel::Debug;'),
    ('reset: sinks kept', 'refimpl.cpp', 'State().perCategory.clear(); State().sinks.clear(); }', 'State().perCategory.clear(); }'),
    ('LevelFor: the default always', 'refimpl.cpp', '    return it != State().perCategory.end() ? it->second : State().level;', '    return State().level;'),
    ('AddSink: replaces the sinks', 'refimpl.cpp', 'State().sinks.push_back(std::move(sink)); }', 'State().sinks.assign(1, std::move(sink)); }'),
    ('ClearSinks: does nothing', 'refimpl.cpp', 'void Log::ClearSinks() { std::lock_guard lock(State().mutex); State().sinks.clear(); }', 'void Log::ClearSinks() { }'),
    # Step 13
    ('console: to stdout', 'refimpl.cpp', 'c_str(), stderr); }', 'c_str(), stdout); }'),
    ('file: truncates', 'refimpl.cpp', 'state_->out.open(path, std::ios::app);', 'state_->out.open(path);'),
    ('file: no flush', 'refimpl.cpp', "<< FormatLogRecord(record) << '\\n' << std::flush; }", "<< FormatLogRecord(record) << '\\n'; }"),
    ('file: IsOpen always true', 'refimpl.cpp', '{ return state_ && state_->out.is_open(); }', '{ return state_ != nullptr; }'),
    ('memory: Clear does nothing', 'refimpl.cpp', 'void MemorySink::Clear() { std::lock_guard lock(mutex_); records_.clear(); }', 'void MemorySink::Clear() { }'),
    ('memory: Write without its lock (passes)', 'refimpl.cpp', 'void MemorySink::Write(const LogRecord& record) { std::lock_guard lock(mutex_); records_.push_back(record); }', 'void MemorySink::Write(const LogRecord& record) { records_.push_back(record); }'),
    # Step 14
    ('message: line not kept', 'refimpl.cpp', 'record_.line = where.line();', 'record_.line = 0;'),
    ('message: category not kept', 'refimpl.cpp', 'record_.category = std::string(category.name); categorySet_ = true; return *this; }', 'return *this; }'),
    ('message: no General', 'refimpl.cpp', '    if (!categorySet_) { record_.category = "General"; categorySet_ = true; }\n', ''),
    ('end: writes every time', 'refimpl.cpp', '    if (written_) return *this;\n    written_ = true;\n', '    written_ = true;\n'),
    ('destructor: no End', 'refimpl.cpp', 'LogMessage::~LogMessage() { try { *this << End(); } catch (...) {} }', 'LogMessage::~LogMessage() { }'),
    ('enabled: > not >=', 'refimpl.cpp', '&& record_.level >= need;', '&& record_.level > need;'),
    ('enabled: Off not checked (passes)', 'refimpl.cpp', 'return record_.level != LogLevel::Off && need != LogLevel::Off && record_.level >= need;', 'return record_.level >= need;'),
    ('LogWarning: at Info', 'refimpl.cpp', 'LogMessage LogWarning(std::source_location where) { return LogMessage(LogLevel::Warning, where); }', 'LogMessage LogWarning(std::source_location where) { return LogMessage(LogLevel::Info, where); }'),
    # Step 15
    ('null: streams nothing', 'refimpl.cpp', 'std::string_view(text ? text : "(null)")', 'std::string_view(text ? text : "")'),
    ('bool: as 1 and 0', 'refimpl.cpp', 'std::string_view(value ? "true" : "false")', 'std::string_view(value ? "1" : "0")'),
    ('double: std::to_string', 'refimpl.cpp', 'LogMessage& LogMessage::operator<<(double value) { char b[64]; auto r = std::to_chars(b, b + 64, value); record_.message.append(b, r.ptr); return *this; }', 'LogMessage& LogMessage::operator<<(double value) { record_.message.append(std::to_string(value)); return *this; }'),
    ('float: as a double', 'refimpl.cpp', 'LogMessage& LogMessage::operator<<(float value) { char b[64]; auto r = std::to_chars(b, b + 64, value);', 'LogMessage& LogMessage::operator<<(float value) { char b[64]; auto r = std::to_chars(b, b + 64, double(value));'),
    ('path: native string', 'refimpl.cpp', 'return *this << path.generic_string(); }', 'return *this << path.string(); }'),
    # Step 16
    ('VkFormat: the number without its type', 'refimpl.cpp', '(*this << "VkFormat(" << (long long)value << \')\')', '(*this << (long long)value)'),
    ('extent: no spaces', 'refimpl.cpp', '<< e.width << " x " << e.height', '<< e.width << "x" << e.height'),
    # Step 17
    ('validation: only Error counted', 'refimpl.cpp', 'if (level >= LogLevel::Error && level != LogLevel::Off) { ++t_validationErrors;', 'if (level == LogLevel::Error) { ++t_validationErrors;'),
    ('validation: warnings counted', 'refimpl.cpp', 'if (level >= LogLevel::Error && level != LogLevel::Off) { ++t_validationErrors;', 'if (level >= LogLevel::Warning && level != LogLevel::Off) { ++t_validationErrors;'),
    ('validation: no category', 'refimpl.cpp', 'LogMessage(level, where) << LogCategoryName{"Validation"} << message << End();', 'LogMessage(level, where) << message << End();'),
    ('validation: one count for all threads', 'refimpl.cpp', 'thread_local uint64_t t_validationErrors = 0;', 'uint64_t t_validationErrors = 0;'),
    ('LogLevelFor: Verbose as Info', 'refimpl.cpp', 'case MessageSeverity::Verbose: return LogLevel::Debug;', 'case MessageSeverity::Verbose: return LogLevel::Info;'),
    # Step 18
    ('assert: no Assert category', 'refimpl.cpp', 'm << LogCategoryName{"Assert"} << "Assertion failed: " << condition;', 'm << "Assertion failed: " << condition;'),
    ('assert: handler called under the lock', 'refimpl.cpp', '{ std::lock_guard lock(g_assertMutex); handler = g_assertHandler; }', 'std::lock_guard lock(g_assertMutex); handler = g_assertHandler;'),
    ('assert: message kept from the handler', 'refimpl.cpp', 'handler(AssertionInfo{condition, std::string(message), where});', 'handler(AssertionInfo{condition, std::string(), where});'),
    ('assert: message not logged (passes)', 'refimpl.cpp', '        if (!message.empty()) m << " — " << message;\n', ''),
    # Step 19
    ('setter: engine name into the application name', 'refimpl.cpp', '{ desc_.engineName = std::move(name); return *this; }', '{ desc_.applicationName = std::move(name); return *this; }'),
    ('setter: version without its patch', 'refimpl.cpp', 'desc_.applicationVersion = VK_MAKE_API_VERSION(0, ma, mi, pa);', 'desc_.applicationVersion = VK_MAKE_API_VERSION(0, ma, mi, 0);'),
    ('setter: optional extension with the required', 'refimpl.cpp', 'InstanceBuilder::AddOptionalExtension(std::string n) { desc_.optionalExtensions.push_back(std::move(n));', 'InstanceBuilder::AddOptionalExtension(std::string n) { desc_.requiredExtensions.push_back(std::move(n));'),
    ('AddFlags: replaces', 'refimpl.cpp', 'InstanceBuilder::AddFlags(VkInstanceCreateFlags f) { desc_.flags |= f;', 'InstanceBuilder::AddFlags(VkInstanceCreateFlags f) { desc_.flags = f;'),
    # Step 20
    ('chain: same pointer twice allowed', 'refimpl.cpp', '    for (void* s : desc_.extensionStructs)\n        if (s == structure || (', '    for (void* s : desc_.extensionStructs)\n        if (('),
    ('chain: null appended', 'refimpl.cpp', 'AssertionFailed("structure != nullptr", "AddExtensionStruct was given a null structure"); return *this; }', 'AssertionFailed("structure != nullptr", "AddExtensionStruct was given a null structure"); desc_.extensionStructs.push_back(structure); return *this; }'),
    ('chain: a second of a type allowed', 'refimpl.cpp', '    for (void* s : desc_.extensionStructs)\n        if (s == structure || (static_cast<const VkBaseInStructure*>(s)->sType == type && !MayRepeatInChain(type))', '    for (void* s : desc_.extensionStructs)\n        if (s == structure || (false)'),
    ('chain: every type refused twice', 'refimpl.cpp', '    for (void* s : desc_.extensionStructs)\n        if (s == structure || (static_cast<const VkBaseInStructure*>(s)->sType == type && !MayRepeatInChain(type))', '    for (void* s : desc_.extensionStructs)\n        if (s == structure || (static_cast<const VkBaseInStructure*>(s)->sType == type)'),
    ('chain: added at the front', 'refimpl.cpp', '    desc_.extensionStructs.push_back(structure);\n    return *this;\n}', '    desc_.extensionStructs.insert(desc_.extensionStructs.begin(), structure);\n    return *this;\n}'),
]
for name, f, a, b in M: assert SRC[f].count(a) == 1, (name, SRC[f].count(a))
W = Path(tempfile.mkdtemp(prefix='mut05-', dir='SCRATCH'))
shutil.copytree(C / 'frg', W / 'frg', ignore=shutil.ignore_patterns('build'))
for d in ('lessons', 'apps', 'progress'): (W / d).mkdir()
shutil.copytree(C / 'tools' / 'course', W / 'tools' / 'course')
for f in (C / 'lessons').glob('*.html'): (W / 'lessons' / f.name).touch()
for f in (W / 'frg' / 'src').rglob('*.cpp'): f.unlink()
for f in (H / 'include').rglob('*.hpp'): shutil.copy(f, W / 'frg' / 'include' / f.relative_to(H / 'include'))
# As from a Windows prompt: Git's Unix folders off PATH, or `find` and `sort` in the .bat resolve to the Unix tools.
UNIX = ('/git/usr/', '/git/mingw64/')
PATH = [p for p in os.environ['PATH'].split(os.pathsep)
        if not any(u in p.lower().replace('\\', '/') + '/' for u in UNIX) and not p.lower().replace('\\', '/').rstrip('/').endswith('/git/bin')]
env = {**os.environ, 'PATH': os.pathsep.join(PATH), 'FRG_NO_RECORD': '1'}
def run(files):
    (W / 'frg' / 'src' / 'Reference.cpp').write_text(files['refimpl.cpp'], encoding='utf-8')
    api = W / 'frg' / 'include' / 'Devices' / 'ApiVersion.hpp'
    api.write_text(files['ApiVersion.hpp'], encoding='utf-8')
    r = subprocess.run(['cmd', '/c', str(W / 'frg' / 'TestEngine.bat'), '5'], cwd=W / 'frg', capture_output=True, text=True,
                       errors='replace', env=env)
    lines = r.stdout.splitlines()
    passing = next((l.strip() for l in lines if re.match(r'^\s+\d+ of \d+ passing', l)), 'BUILD FAILED')
    errors = [l.strip()[l.strip().index('error C'):] for l in lines if 'error C' in l]   # cl: "file(line): error Cnnnn: ..."
    return passing, [l.strip() for l in lines if l.startswith('  FAILED') or l.startswith('  CRASHED')], errors[:1]
p, f, e = run(SRC)
print(f'{"unchanged":52s} {p.split(".")[0]}  {f or e}', flush=True)
ONLY = os.environ.get('ONLY', '')
for name, file, a, b in M:
    if ONLY and name not in ONLY.split('|'): continue
    p, f, e = run({**SRC, file: SRC[file].replace(a, b)})
    if name.endswith('(does not compile)'):
        verdict, f = ('CAUGHT', e) if p == 'BUILD FAILED' else ('MISSED', f)
    elif p == 'BUILD FAILED':
        verdict, f = 'BROKEN', e
    else:
        verdict = 'CAUGHT' if f else 'MISSED'
    print(f'{name:52s} {verdict} {p.split(".")[0]}  {f}', flush=True)
shutil.rmtree(W)
