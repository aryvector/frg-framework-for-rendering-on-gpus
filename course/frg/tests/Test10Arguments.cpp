// Lesson 10 — The command line
#include "TestSupport.hpp"
#include <Core/Arguments.hpp>
#include <cstdlib>
#include <memory>
#include <string>
#include <vector>

using namespace FRG::Core;

FRG_LOG_CATEGORY_FILE(ArgumentTests)

namespace
{
struct Quiet final
{
    std::shared_ptr<MemorySink> sink = std::make_shared<MemorySink>();
    Quiet() { Log::Reset(); Log::AddSink(sink); }
    ~Quiet() { Log::Reset(); SetAssertHandler(nullptr); }
};

Arguments Shadows()
{
    return Arguments("shadows", "Traced shadows, from lesson 129")
        .AddOption("out", "Where to write the image", std::filesystem::path("frame.png")).SetShortName('o')
        .AddOption("frames", "How many frames to render", 1).SetRange(1, 1000)
        .AddFlag("own", "Plan from this GPU's own measurements").SetShortName('w')
        .AddFlag("verbose", "Log everything").SetShortName('v')
        .AddChoice("mistake", "Draw with a planted mistake", {"none", "stage", "access"}, "none");
}

Result<ParsedArguments> Run(const Arguments& a, std::vector<std::string> words) { return a.Parse(std::span<const std::string>(words)); }
std::string Why(const Result<ParsedArguments>& r) { return r ? std::string("(it parsed)") : r.GetError().Detail(); }

void SetVariable(const char* name, const char* value)
{
#ifdef _WIN32
    _putenv_s(name, value ? value : "");
#else
    if (value && *value) setenv(name, value, 1);
    else unsetenv(name);
#endif
}
} // namespace

TEST_SUITE("L10") {

FRG_TEST("With nothing given, every option has its default",
         "An app must run with no arguments at all: each option's value is its declared default, and a "
         "flag is off unless declared on.",
         "Fill every value from its default first, then overwrite with what was given.")
{
    Quiet q;
    const auto r = Run(Shadows(), {});
    REQUIRE(r.HasValue());
    CHECK(r->Get<std::filesystem::path>("out") == std::filesystem::path("frame.png"));
    CHECK(r->Get<int>("frames") == 1);
    CHECK_FALSE(r->Get<bool>("own"));
    CHECK(r->Get<std::string>("mistake") == "none");
    CHECK_FALSE(r->WasGiven("out"));
    CHECK(r->Has("out"));
}

FRG_TEST("A value can follow its option, or be joined to it with =",
         "--frames 3 and --frames=3 mean the same; -o picks the short name; a value option always takes "
         "the next word, so --frames -2 reaches the range check rather than looking like an option.",
         "Split --name=value at the first '='; otherwise the value is the next word, whatever it starts with.")
{
    Quiet q;
    const auto a = Run(Shadows(), {"--frames", "3", "-o", "shots/a.png"});
    REQUIRE(a.HasValue());
    CHECK(a->Get<int>("frames") == 3);
    CHECK(a->Get<std::filesystem::path>("out") == std::filesystem::path("shots/a.png"));
    CHECK(a->WasGiven("out"));
    const auto b = Run(Shadows(), {"--frames=7", "--out=b.png"});
    REQUIRE(b.HasValue());
    CHECK(b->Get<int>("frames") == 7);
    CHECK(Why(Run(Shadows(), {"--frames", "-2"})) == "--frames must be from 1 to 1000, got -2");
}

FRG_TEST("Flags switch on, off, and group",
         "--own turns a flag on; a flag declared on is turned off with --no-name; short flags group, -wv "
         "being -w -v. A flag takes no value.",
         "--no- prefix for flags; a single dash followed by several letters is several short options.")
{
    Quiet q;
    const auto a = Run(Shadows(), {"-wv"});
    REQUIRE(a.HasValue());
    CHECK(a->Get<bool>("own"));
    CHECK(a->Get<bool>("verbose"));
    const auto on = Arguments("t", "").AddFlag("validation", "Use the validation layer", true);
    CHECK(Run(on, {})->Get<bool>("validation"));
    CHECK_FALSE(Run(on, {"--no-validation"})->Get<bool>("validation"));
    CHECK(Why(Run(Shadows(), {"--own=yes"})) == "--own takes no value");
}

FRG_TEST("Every value type parses strictly",
         "Whole numbers, negative ones, unsigned ones of both widths, decimals, booleans in the words people "
         "use, text and paths. \"3x\" is not a number: the whole word must be the value.",
         "std::from_chars, and check it consumed every character.")
{
    Quiet q;
    const auto a = Arguments("t", "")
        .AddOption("i", "", 0).AddOption("big", "", int64_t{0}).AddOption("u", "", uint32_t{0}).AddOption("uu", "", uint64_t{0})
        .AddOption("f", "", 0.0f).AddOption("d", "", 0.0).AddOption("b", "", false).AddOption("name", "", "x");
    const auto r = Run(a, {"--i", "-42", "--big", "-9000000000", "--u", "4000000000", "--uu", "18446744073709551615",
                           "--f", "0.1", "--d", "2.5e3", "--b", "yes", "--name", "two words"});
    REQUIRE(r.HasValue());
    CHECK(r->Get<int>("i") == -42);
    CHECK(r->Get<int64_t>("big") == -9000000000LL);
    CHECK(r->Get<uint32_t>("u") == 4000000000u);
    CHECK(r->Get<uint64_t>("uu") == 18446744073709551615ull);
    CHECK(r->Get<float>("f") == 0.1f);
    CHECK(r->Get<double>("d") == 2500.0);
    CHECK(r->Get<bool>("b"));
    CHECK(r->Get<std::string>("name") == "two words");
    for (const char* word : {"true", "on", "1", "yes"}) CHECK(Run(a, {"--b", word})->Get<bool>("b"));
    for (const char* word : {"false", "off", "0", "no"}) CHECK_FALSE(Run(a, {"--b", word})->Get<bool>("b"));
    CHECK(Why(Run(a, {"--i", "3x"})) == "--i expects a whole number, got \"3x\"");
    CHECK(Why(Run(a, {"--u", "-1"})) == "--u expects a whole number of 0 or more, got \"-1\"");
    CHECK(Why(Run(a, {"--d", "fast"})) == "--d expects a number, got \"fast\"");
    CHECK(Why(Run(a, {"--b", "maybe"})) == "--b expects true or false, got \"maybe\"");
}

FRG_TEST("A number too big for its type is refused, not wrapped",
         "5,000,000,000 in an int would become 705,032,704 — a silently different number of frames. The "
         "declared type sets the limit, and the range, if one was given, narrows it.",
         "Parse into the widest type, then check it fits the declared one.")
{
    Quiet q;
    CHECK(Why(Run(Shadows(), {"--frames", "5000000000"})) == "--frames: 5000000000 is out of range for a 32-bit whole number");
    CHECK(Why(Run(Shadows(), {"--frames", "5000"})) == "--frames must be from 1 to 1000, got 5000");
    // A float holds about 3.4e38 either way: a large negative number is out of range too.
    const auto f = Arguments("t", "").AddOption("scale", "", 1.0f);
    CHECK(Why(Run(f, {"--scale", "1e39"})) == "--scale: 1e39 is out of range for a 32-bit number");
    CHECK(Why(Run(f, {"--scale", "-1e39"})) == "--scale: -1e39 is out of range for a 32-bit number");
}

FRG_TEST("A choice must be one of its choices",
         "Planted mistakes, presets, modes: a word from a fixed list, and a typo is named with the list.",
         "Compare against each choice; say all of them if none matches.")
{
    Quiet q;
    CHECK(Run(Shadows(), {"--mistake", "stage"})->Get<std::string>("mistake") == "stage");
    CHECK(Why(Run(Shadows(), {"--mistake", "stages"})) == "--mistake must be one of none, stage or access, got \"stages\"");
}

FRG_TEST("An unknown option is named, with the nearest known one",
         "A typo should say what was probably meant. Nothing is suggested when nothing is close.",
         "The declared long name within two edits — insertions, deletions, substitutions — of the typo.")
{
    Quiet q;
    CHECK(Why(Run(Shadows(), {"--outt", "a.png"})) == "unknown option --outt (did you mean --out?)");
    CHECK(Why(Run(Shadows(), {"--frame", "2"})) == "unknown option --frame (did you mean --frames?)");
    CHECK(Why(Run(Shadows(), {"--fxxmes", "2"})) == "unknown option --fxxmes (did you mean --frames?)");   // two edits
    CHECK(Why(Run(Shadows(), {"--fxxxes", "2"})) == "unknown option --fxxxes");                            // three: too far
    CHECK(Why(Run(Shadows(), {"--zebra"})) == "unknown option --zebra");
    CHECK(Why(Run(Shadows(), {"-x"})) == "unknown option -x");
}

FRG_TEST("A value option at the end, and one given twice, are errors",
         "--out with nothing after it has no value to take. --out given twice is ambiguous: which one was "
         "meant? Only a list may be repeated.",
         "Check for a following word; remember which options were given.")
{
    Quiet q;
    CHECK(Why(Run(Shadows(), {"--out"})) == "--out expects a value");
    CHECK(Why(Run(Shadows(), {"-o", "a.png", "--out", "b.png"})) == "--out given more than once");
    CHECK(Why(Run(Shadows(), {"-wo"})) == "--out expects a value");
}

FRG_TEST("A list collects every value, in order",
         "A define, an include directory: the same option several times, all of them kept.",
         "Append instead of refusing a second value.")
{
    Quiet q;
    const auto a = Arguments("t", "").AddList("define", "Define a shader macro");
    const auto r = Run(a, {"--define", "SHADOWS", "--define=SAMPLES=4"});
    REQUIRE(r.HasValue());
    CHECK(r->GetList("define") == std::vector<std::string>{"SHADOWS", "SAMPLES=4"});
    CHECK(Run(a, {})->GetList("define").empty());
}

FRG_TEST("A required option must be given",
         "An option with no sensible default: the parse fails, naming it, rather than running with a guess.",
         "After parsing, check every required option was given.")
{
    Quiet q;
    const auto a = Arguments("t", "").AddOption("scene", "The scene to load", ArgumentType::Path).SetRequired();
    CHECK(Why(Run(a, {})) == "--scene is required");
    CHECK(Run(a, {"--scene", "cornell.gltf"})->Get<std::filesystem::path>("scene") == std::filesystem::path("cornell.gltf"));
    const auto b = Arguments("t", "").AddOption("seed", "A random seed", ArgumentType::UInt32);
    CHECK_FALSE(Run(b, {})->Has("seed"));
    CHECK(Run(b, {"--seed", "7"})->Get<uint32_t>("seed") == 7u);
}

FRG_TEST("Positionals are taken in order; -- ends the options",
         "Bare words fill the positionals in the order declared. Too few for a required one, or more than "
         "declared, is an error. After --, every word is positional, even one that starts with dashes.",
         "Collect bare words; after --, collect everything.")
{
    Quiet q;
    const auto a = Arguments("t", "").AddPositional("input", "The file to read").AddPositional("output", "Where to write").SetOptional();
    const auto r = Run(a, {"in.png"});
    REQUIRE(r.HasValue());
    CHECK(r->Get<std::string>("input") == "in.png");
    CHECK_FALSE(r->Has("output"));
    CHECK(Why(Run(a, {})) == "missing <input>");
    CHECK(Why(Run(a, {"a", "b", "c"})) == "unexpected argument \"c\"");
    const auto d = Run(a, {"--", "--odd-name.png"});
    REQUIRE(d.HasValue());
    CHECK(d->Get<std::string>("input") == "--odd-name.png");
}

FRG_TEST("The command line wins over the environment, the environment over the default",
         "A CI machine sets FRG_FRAMES for every run; a person running by hand still overrides it. A bad "
         "value in the environment is named by its variable.",
         "After the command line: for each option not given, its variable if set, else its default.")
{
    Quiet q;
    const auto a = Arguments("t", "").AddOption("frames", "Frames", 1).SetEnvironment("FRG_TEST_FRAMES");
    SetVariable("FRG_TEST_FRAMES", nullptr);
    CHECK(Run(a, {})->Get<int>("frames") == 1);
    SetVariable("FRG_TEST_FRAMES", "12");
    CHECK(Run(a, {})->Get<int>("frames") == 12);
    CHECK_FALSE(Run(a, {})->WasGiven("frames"));
    CHECK(Run(a, {"--frames", "3"})->Get<int>("frames") == 3);
    SetVariable("FRG_TEST_FRAMES", "");                    // set, but empty: as if not set (_putenv_s with "" unsets it)
    CHECK(Run(a, {})->Get<int>("frames") == 1);
    SetVariable("FRG_TEST_FRAMES", "x");
    CHECK(Why(Run(a, {})) == "$FRG_TEST_FRAMES expects a whole number, got \"x\"");
    SetVariable("FRG_TEST_FRAMES", nullptr);
    // A flag's variable takes a boolean's words: a flag has no value of its own on the command line.
    const auto f = Arguments("t", "").AddFlag("validate", "Validation").SetEnvironment("FRG_TEST_VALIDATE");
    SetVariable("FRG_TEST_VALIDATE", "1");
    CHECK(Run(f, {})->Get<bool>("validate"));
    CHECK(Run(f, {"--no-validate"})->Get<bool>("validate") == false);
    SetVariable("FRG_TEST_VALIDATE", "off");
    CHECK(Run(f, {})->Get<bool>("validate") == false);
    SetVariable("FRG_TEST_VALIDATE", "maybe");
    CHECK(Why(Run(f, {})) == "$FRG_TEST_VALIDATE expects true or false, got \"maybe\"");
    SetVariable("FRG_TEST_VALIDATE", nullptr);
}

FRG_TEST("--help is noticed before anything is checked",
         "Asking for help must work even alongside a mistake: the help is what shows how to fix it.",
         "Look for --help or -h among the words before parsing any of them.")
{
    Quiet q;
    const auto r = Run(Shadows(), {"--frames", "banana", "-h"});
    REQUIRE(r.HasValue());
    CHECK(r->HelpRequested());
    CHECK(Run(Shadows(), {"--help"})->HelpRequested());
}

FRG_TEST("The help is generated from the declarations",
         "Names, value names, help, choices, range, default: each option in one aligned row, so the help "
         "can never disagree with what the parser accepts.",
         "Build each left column first, pad them all to the widest, then append the descriptions.")
{
    const auto a = Arguments("shadows", "Traced shadows")
        .AddOption("out", "Where to write the image", std::filesystem::path("frame.png")).SetShortName('o')
        .AddOption("frames", "How many frames", 1).SetRange(1, 1000)
        .AddFlag("own", "Plan from this GPU")
        .AddChoice("mistake", "A planted mistake", {"none", "stage"}, "none")
        .AddOption("seed", "A random seed", ArgumentType::UInt32).SetRequired()
        .AddPositional("scene", "The scene to load");
    CHECK(a.Help() ==
          "shadows — Traced shadows\n"
          "\n"
          "Usage: shadows [options] --seed <number> <scene>\n"
          "\n"
          "Arguments:\n"
          "  <scene>                 The scene to load\n"
          "\n"
          "Options:\n"
          "  -o, --out <path>        Where to write the image (default: frame.png)\n"
          "      --frames <number>   How many frames, 1 to 1000 (default: 1)\n"
          "      --own               Plan from this GPU\n"
          "      --mistake <choice>  A planted mistake: none or stage (default: none)\n"
          "      --seed <number>     A random seed (required)\n"
          "  -h, --help              Show this help and exit\n");
}

FRG_TEST("Value names, text defaults, lists and variables appear in the help",
         "Every declaration shows in the help: a value name set with SetValueName replaces the type's, a text default "
         "appears as written, a flag that is on by default is written --[no-]name, a list says it repeats, and an "
         "option's environment variable is named.",
         "SetValueName changes the <...> of the option declared last. AddOption with a std::string is a text option "
         "whose default is that string. A flag declared on gets \"--[no-]\" and \"(default: on)\"; a list gets "
         "\"(repeatable)\"; a variable gets \"(or $NAME)\" after the rest.")
{
    const auto a = Arguments("t", "")
        .AddOption("name", "Who to greet", std::string("anyone")).SetValueName("who")
        .AddFlag("colour", "Use colour", true)
        .AddList("define", "A preprocessor define")
        .AddOption("level", "How much to log", 2).SetEnvironment("T_LEVEL");
    CHECK(a.Help() ==
          "t\n"
          "\n"
          "Usage: t [options]\n"
          "\n"
          "Options:\n"
          "      --name <who>      Who to greet (default: anyone)\n"
          "      --[no-]colour     Use colour (default: on)\n"
          "      --define <text>   A preprocessor define (repeatable)\n"
          "      --level <number>  How much to log (default: 2) (or $T_LEVEL)\n"
          "  -h, --help            Show this help and exit\n");
}

FRG_TEST("Long help wraps under its own column",
         "An 80-column terminal: a description that would run past it continues on the next line, starting "
         "where the descriptions start. One long option name must not push every description to the right: a left "
         "column wider than 28 gets a line of its own.",
         "Break at the last space before column 80; indent the rest to the description column. The column is two past "
         "the widest left column of at most 28 characters; a wider one is followed by a new line and the indent.")
{
    const auto a = Arguments("t", "").AddFlag("x", "one two three four five six seven eight nine ten eleven twelve "
                                                   "thirteen fourteen fifteen sixteen seventeen eighteen");
    const std::string help = a.Help();
    const auto start = help.find("  --x");
    REQUIRE(start != std::string::npos);
    const auto first = help.substr(start, help.find('\n', start) - start);
    CHECK(first.size() <= 80u);
    const auto next = help.substr(help.find('\n', start) + 1);
    CHECK(next.rfind(std::string(first.find("one"), ' '), 0) == 0);    // the continuation starts at the description's column

    const auto wide = Arguments("t", "").AddOption("frames", "How many frames", 1)
                          .AddOption("a-really-long-option-name", "Where it goes", std::filesystem::path("x"));
    CHECK(wide.Help() ==
          "t\n"
          "\n"
          "Usage: t [options]\n"
          "\n"
          "Options:\n"
          "      --frames <number>  How many frames (default: 1)\n"
          "      --a-really-long-option-name <path>\n"
          "                         Where it goes (default: x)\n"
          "  -h, --help             Show this help and exit\n");
}

FRG_TEST("Describe records the whole run as a command line",
         "Every value, given or defaulted, in declaration order: paste it to reproduce the run exactly. A "
         "successful parse logs it once, at Info.",
         "--name=value for each; a flag only when on; a value with a space in quotes.")
{
    Quiet q;
    const auto r = Run(Shadows(), {"--own", "--out", "my shots/a.png"});
    REQUIRE(r.HasValue());
    CHECK(r->Describe() == "--out=\"my shots/a.png\" --frames=1 --own --mistake=none");
    const auto logged = q.sink->Records();
    REQUIRE(logged.size() == 1u);
    CHECK(logged[0].level == LogLevel::Info);
    CHECK(logged[0].category == "Arguments");
    CHECK(logged[0].message == "shadows " + r->Describe());
}

FRG_TEST("A failed parse is logged once, with its reason",
         "The public call that failed logs it — the app itself just returns.",
         "LogError() << LogCategory() << error << End() before returning the error.")
{
    Quiet q;
    const auto r = Run(Shadows(), {"--outt"});
    REQUIRE_FALSE(r.HasValue());
    CHECK(r.GetError().Code() == ErrorCode::InvalidArgument);
    const auto logged = q.sink->Records();
    REQUIRE(logged.size() == 1u);
    CHECK(logged[0].level == LogLevel::Error);
    CHECK(logged[0].message.find("unknown option --outt") != std::string::npos);
}

FRG_TEST("argv[0] is the program, not an argument",
         "Parse(argc, argv) skips the first entry: the path the program was started by.",
         "Build the word list from argv + 1.")
{
    Quiet q;
    const char* argv[] = {"C:\\Apps\\shadows.exe", "--frames", "4"};
    const auto r = Shadows().Parse(3, argv);
    REQUIRE(r.HasValue());
    CHECK(r->Get<int>("frames") == 4);
    CHECK(r->Positionals().empty());
}

FRG_TEST("Programmer mistakes are bugs, not failures",
         "Declaring a name twice, asking for the wrong type, setting a range on a path, or a default outside its own "
         "range cannot be caused by the user: an assertion stops the program. The handler here lets the test look.",
         "AssertionFailed for each, with the texts these checks look for; return something harmless afterwards, as the "
         "handler may return. SetRange checks the default it already has.")
{
    Quiet q;
    FRG::Test::ExpectAssertions expect;
    (void)Arguments("t", "").AddFlag("x", "").AddFlag("x", "");
    (void)Arguments("t", "").AddOption("p", "", std::filesystem::path("a")).SetRange(0, 1);
    (void)Arguments("t", "").SetRequired();
    (void)Arguments("t", "").AddOption("frames", "", 5000).SetRange(1, 1000);
    const auto r = Run(Shadows(), {});
    (void)r->Get<int>("out");
    (void)r->Get<int>("nothing");
    REQUIRE(expect.Count() == 6u);
    CHECK(expect.fired[0].message.find("declared twice") != std::string::npos);
    CHECK(expect.fired[1].message.find("SetRange") != std::string::npos);
    CHECK(expect.fired[2].message.find("before any option") != std::string::npos);
    CHECK_MESSAGE(expect.fired[3].message.find("outside its range") != std::string::npos,
                  "a default of 5000 with a range of 1 to 1000 must be refused when the range is set: " << expect.fired[3].message);
    CHECK(expect.fired[4].message.find("declared as a path") != std::string::npos);
    CHECK(expect.fired[5].message.find("no option named nothing") != std::string::npos);
}

} // TEST_SUITE
