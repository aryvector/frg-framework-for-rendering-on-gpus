// Lesson 10 — The command line: every app's options, declared once, parsed strictly
//
//   const auto args = Arguments("shadows", "Traced shadows, from lesson 129")
//       .AddOption("out", "Where to write the image", std::filesystem::path("frame.png")).SetShortName('o')
//       .AddOption("frames", "How many frames to render", 1).SetRange(1, 1000)
//       .AddFlag("own", "Plan from this GPU's own measurements")
//       .AddChoice("mistake", "Draw with a planted mistake", {"none", "stage", "access"}, "none")
//       .ParseOrExit(argc, argv);
//
//   const auto out    = args.Get<std::filesystem::path>("out");
//   const int  frames = args.Get<int>("frames");
//
// Declarations are the single source of truth: parsing, type checking, defaults, the help text and
// the one-line record of every run all come from them, so none can drift from the others.
//
// Two kinds of mistake, handled differently, as Lesson 10 teaches:
//   * A USER's mistake — an unknown option, "three" where a number belongs, a value out of range — is
//     a failure: Parse returns an Error saying exactly what, and logs it once (category Arguments).
//   * A PROGRAMMER's mistake — declaring "out" twice, or Get<int> of an option declared as a path —
//     is a bug: an assertion (AssertionFailed, what FRG_ASSERT calls), reported from the parser; the
//     debugger's call stack shows the line of yours that made it.
//
// Syntax understood:
//   --name value     --name=value     -n value      -abc (grouped flags; a value option may come last)
//   --flag           --no-flag        --           (everything after is positional, dashes and all)
//   --help, -h       (reserved: prints the generated help)
// A value option always takes the next token as its value, so "--offset -5" works.
// Precedence for each option: the command line, then its environment variable, then its default.
//
// argv arrives in the system's ANSI code page (GetACP), whatever the console's code page: not UTF-8,
// so a path with characters outside it arrives damaged. Build with a UTF-8 active code page (the application
// manifest's activeCodePage), or pass the arguments to Parse from wmain after converting them.
#pragma once

#include <cstdint>
#include <filesystem>
#include <map>
#include <span>
#include <string>
#include <string_view>
#include <type_traits>
#include <variant>
#include <vector>

#include <Core/Log.hpp>
#include <Core/Result.hpp>

namespace FRG::Core
{

/// What an option holds. Fixed by the overload that declared it.
enum class ArgumentType : uint8_t
{
    Flag,       ///< present or not: bool
    Text,       ///< std::string
    Path,       ///< std::filesystem::path
    Int32,      ///< int
    Int64,      ///< int64_t
    UInt32,     ///< uint32_t
    UInt64,     ///< uint64_t
    Float,      ///< float
    Double,     ///< double
    Boolean,    ///< a value: true/false, yes/no, on/off, 1/0
    Choice,     ///< one of a fixed list: std::string
    List,       ///< repeatable text: std::vector<std::string>
    Positional, ///< a bare argument, by position: std::string
};

/// @brief   The name used for a value in the help: "text", "path", "number", "true|false", "choice".
[[nodiscard]] std::string_view ValueNameOf(ArgumentType type) noexcept;

/// One declared option — what the parser checks against, and the help describes.
struct ArgumentSpec final
{
    std::string              name;           ///< long name, without the dashes
    std::string              help;
    ArgumentType             type{ArgumentType::Text};
    char                     shortName{0};   ///< 0: none
    std::string              valueName;      ///< the help's <...>; empty: ValueNameOf(type)
    std::string              defaultText;    ///< the default as written; empty with hasDefault false: none
    bool                     hasDefault{false};
    bool                     required{false};
    bool                     hasRange{false};
    double                   rangeMin{0.0};
    double                   rangeMax{0.0};
    std::vector<std::string> choices;
    std::string              environment;    ///< a variable to fall back on; empty: none
};

/// The value of one option after parsing.
using ArgumentValue = std::variant<bool, std::string, std::filesystem::path, int64_t, uint64_t, double,
                                   std::vector<std::string>>;

/**
 * @brief   What Parse found: every declared option's value — given, from its environment variable, or
 *          its default — and the positional arguments.
 */
class ParsedArguments final
{
public:
    /// The class's log category: every member function's LogCategory() says "Arguments".
    [[nodiscard]] static constexpr Core::LogCategoryName LogCategory() noexcept { return {"Arguments"}; }
    /// Another category, named on the spot.
    [[nodiscard]] static constexpr Core::LogCategoryName LogCategory(std::string_view other) noexcept { return {other}; }
    /**
     * @brief   The value of @p name, as the type it was declared with: std::string for text and
     *          choices, std::filesystem::path, bool for flags and booleans, int, int64_t, uint32_t,
     *          uint64_t, float or double for numbers — and for positionals, std::string by name.
     *          Asking for an undeclared name, a type other than the declared one, or a value an
     *          optional option without a default was not given, is a bug: FRG_ASSERT.
     */
    template <typename T>
    [[nodiscard]] T Get(std::string_view name) const
    {
        static_assert(sizeof(T) == 0, "Get supports std::string, std::filesystem::path, bool, int, int64_t, "
                                      "uint32_t, uint64_t, float and double. Use GetList for a list.");
        static_cast<void>(name);   // only the specialisations read it
        return T{};
    }

    /// @brief   Every value of a list option, in the order given. FRG_ASSERT for a non-list.
    [[nodiscard]] std::vector<std::string> GetList(std::string_view name) const;

    /// @brief   True if @p name has a value — given, from the environment, or a default. A flag
    ///          always has one; an optional option without a default may not.
    [[nodiscard]] bool Has(std::string_view name) const;

    /// @brief   True if @p name was given on the command line itself — not its environment variable
    ///          or default. For a flag: whether it was named, as --flag or --no-flag.
    [[nodiscard]] bool WasGiven(std::string_view name) const;

    /// @brief   The positional arguments, in order.
    [[nodiscard]] const std::vector<std::string>& Positionals() const noexcept { return positionals_; }

    /// @brief   True if --help or -h was given: nothing else was checked.
    [[nodiscard]] bool HelpRequested() const noexcept { return helpRequested_; }

    /**
     * @brief   Every option's value in declaration order, as a command line that reproduces this run:
     *          "--out=frame.png --frames=3 --own --mistake=none". Flags appear when on, or as --no-name
     *          when off and on by default; list values once each; options without a value are left
     *          out; positionals last. A value or positional with a space in it is quoted.
     */
    [[nodiscard]] std::string Describe() const;

private:
    friend class Arguments;
    const ArgumentValue* Find(std::string_view name, ArgumentType& type) const;
    std::vector<ArgumentSpec>                          specs_;
    std::map<std::string, ArgumentValue, std::less<>>  values_;
    std::map<std::string, bool, std::less<>>           given_;
    std::vector<std::string>                           positionals_;
    bool                                               helpRequested_{false};
};

template <> [[nodiscard]] std::string           ParsedArguments::Get<std::string>(std::string_view name) const;
template <> [[nodiscard]] std::filesystem::path ParsedArguments::Get<std::filesystem::path>(std::string_view name) const;
template <> [[nodiscard]] bool                  ParsedArguments::Get<bool>(std::string_view name) const;
template <> [[nodiscard]] int                   ParsedArguments::Get<int>(std::string_view name) const;
template <> [[nodiscard]] int64_t               ParsedArguments::Get<int64_t>(std::string_view name) const;
template <> [[nodiscard]] uint32_t              ParsedArguments::Get<uint32_t>(std::string_view name) const;
template <> [[nodiscard]] uint64_t              ParsedArguments::Get<uint64_t>(std::string_view name) const;
template <> [[nodiscard]] float                 ParsedArguments::Get<float>(std::string_view name) const;
template <> [[nodiscard]] double                ParsedArguments::Get<double>(std::string_view name) const;

/**
 * @brief   Declares a program's command line, then parses it.
 * @details The Add functions declare an option and return the builder; the Set functions change the
 *          option declared LAST — `.AddOption("frames", ..., 1).SetRange(1, 1000)`. A Set function
 *          called before any Add, or one that does not apply (SetRange on a path), is a bug: FRG_ASSERT.
 */
class Arguments final
{
public:
    /// The class's log category: every member function's LogCategory() says "Arguments".
    [[nodiscard]] static constexpr Core::LogCategoryName LogCategory() noexcept { return {"Arguments"}; }
    /// Another category, named on the spot.
    [[nodiscard]] static constexpr Core::LogCategoryName LogCategory(std::string_view other) noexcept { return {other}; }
    Arguments(std::string program, std::string description);

    /// A flag: present or not. @p defaultOn true makes --no-name the way to turn it off.
    Arguments& AddFlag(std::string name, std::string help, bool defaultOn = false);

    /// Options with a default, typed by the default's type.
    Arguments& AddOption(std::string name, std::string help, const char* defaultValue);
    Arguments& AddOption(std::string name, std::string help, std::string defaultValue);
    Arguments& AddOption(std::string name, std::string help, std::filesystem::path defaultValue);
    Arguments& AddOption(std::string name, std::string help, int defaultValue);
    Arguments& AddOption(std::string name, std::string help, int64_t defaultValue);
    Arguments& AddOption(std::string name, std::string help, uint32_t defaultValue);
    Arguments& AddOption(std::string name, std::string help, uint64_t defaultValue);
    Arguments& AddOption(std::string name, std::string help, float defaultValue);
    Arguments& AddOption(std::string name, std::string help, double defaultValue);
    Arguments& AddOption(std::string name, std::string help, bool defaultValue);

    /// An option with no default, of @p type: combine with SetRequired, or check Has before Get.
    Arguments& AddOption(std::string name, std::string help, ArgumentType type);

    /// One of @p choices, which must include @p defaultChoice.
    Arguments& AddChoice(std::string name, std::string help, std::vector<std::string> choices, std::string defaultChoice);

    /// A text option that may be given any number of times: GetList returns them in order.
    Arguments& AddList(std::string name, std::string help);

    /// A bare argument, by position after the options: required unless SetOptional follows.
    Arguments& AddPositional(std::string name, std::string help);

    Arguments& SetShortName(char letter);               ///< -o as well as --out
    Arguments& SetRequired();                           ///< must be given: no default applies
    Arguments& SetOptional();                           ///< a positional that may be left out
    Arguments& SetRange(double min, double max);        ///< numbers only: inclusive
    Arguments& SetValueName(std::string name);          ///< the help's <name>
    Arguments& SetEnvironment(std::string variable);    ///< used when the option is not given; a flag's takes a
                                                        ///< boolean's words: true, on, 1, yes; false, off, 0, no

    /**
     * @brief   Parses @p argc / @p argv — argv[0], the program's own path, is skipped. On success logs
     *          one Info line, Describe() of the result; on failure returns Error{InvalidArgument}
     *          saying exactly what was wrong, and logs it once.
     */
    [[nodiscard]] Result<ParsedArguments> Parse(int argc, const char* const* argv) const;

    /// The same, for arguments that are not argv — from a test, a config file, a launcher.
    [[nodiscard]] Result<ParsedArguments> Parse(std::span<const std::string> arguments) const;

    /**
     * @brief   For an app's main: the parsed arguments, or — if --help was given — the help printed
     *          to standard output and std::exit(0); if parsing failed — already logged — std::exit(1).
     */
    [[nodiscard]] ParsedArguments ParseOrExit(int argc, const char* const* argv) const;

    /**
     * @brief   The generated help: a title line, a usage line naming the required options and the
 *          positionals, then the positionals, then each option —
     *          short and long names and the value name in the left column, padded to the widest (at
     *          most 28), then the help, its choices, range, default, environment variable and whether
     *          it is required. Lines wrap at 80 characters, continuing under the help's column.
     */
    [[nodiscard]] std::string Help() const;

private:
    ArgumentSpec& Last(std::string_view what);
    Arguments& Add(ArgumentSpec spec);
    std::string               program_;
    std::string               description_;
    std::vector<ArgumentSpec> specs_;
};

} // namespace FRG::Core