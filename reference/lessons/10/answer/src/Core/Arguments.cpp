#include "Pch.hpp"   // the standard library, for this module (frg/src/Core/Pch.hpp)
#include <Core/Arguments.hpp>



namespace FRG::Core
{
//@@ step 17
namespace
{
bool IsNumeric(ArgumentType type)
{
    return type == ArgumentType::Int32 || type == ArgumentType::Int64 || type == ArgumentType::UInt32 ||
           type == ArgumentType::UInt64 || type == ArgumentType::Float || type == ArgumentType::Double;
}

// The shortest text that reads back as the same number: 0.5, not 0.500000.
std::string Shortest(double value)
{
    char text[64];
    const auto end = std::to_chars(text, text + sizeof text, value).ptr;
    return std::string(text, end);
}

std::string Shortest(float value)
{
    char text[64];
    const auto end = std::to_chars(text, text + sizeof text, value).ptr;
    return std::string(text, end);
}

ArgumentSpec Spec(std::string name, std::string help, ArgumentType type, std::string defaultText, bool hasDefault)
{
    ArgumentSpec spec;
    spec.name = std::move(name);
    spec.help = std::move(help);
    spec.type = type;
    spec.defaultText = std::move(defaultText);
    spec.hasDefault = hasDefault;
    return spec;
}
} // namespace

Arguments::Arguments(std::string program, std::string description)
    : program_(std::move(program)), description_(std::move(description))
{
}

ArgumentSpec& Arguments::Last(std::string_view what)
{
    if (specs_.empty())
    {
        AssertionFailed("!specs_.empty()", std::string(what) + " called before any option was declared");
        static ArgumentSpec scratch;   // somewhere harmless to write, if the assertion handler returns
        scratch = {};
        return scratch;
    }
    return specs_.back();
}

Arguments& Arguments::Add(ArgumentSpec spec)
{
    const bool reserved = spec.name == "help";
    const bool twice = std::any_of(specs_.begin(), specs_.end(),
                                   [&](const ArgumentSpec& other) { return other.name == spec.name; });
    if (reserved || twice)
    {
        AssertionFailed("unique option name",
                        "option " + spec.name + (reserved ? " is reserved for the help" : " declared twice"));
        return *this;
    }
    specs_.push_back(std::move(spec));
    return *this;
}

Arguments& Arguments::AddFlag(std::string name, std::string help, bool defaultOn)
{
    return Add(Spec(std::move(name), std::move(help), ArgumentType::Flag, defaultOn ? "true" : "false", true));
}

Arguments& Arguments::AddOption(std::string name, std::string help, const char* defaultValue)
{
    return Add(Spec(std::move(name), std::move(help), ArgumentType::Text, defaultValue ? defaultValue : "", true));
}

Arguments& Arguments::AddOption(std::string name, std::string help, std::string defaultValue)
{
    return Add(Spec(std::move(name), std::move(help), ArgumentType::Text, std::move(defaultValue), true));
}

Arguments& Arguments::AddOption(std::string name, std::string help, std::filesystem::path defaultValue)
{
    return Add(Spec(std::move(name), std::move(help), ArgumentType::Path, defaultValue.generic_string(), true));
}

Arguments& Arguments::AddOption(std::string name, std::string help, int defaultValue)
{
    return Add(Spec(std::move(name), std::move(help), ArgumentType::Int32, std::to_string(defaultValue), true));
}

Arguments& Arguments::AddOption(std::string name, std::string help, int64_t defaultValue)
{
    return Add(Spec(std::move(name), std::move(help), ArgumentType::Int64, std::to_string(defaultValue), true));
}

Arguments& Arguments::AddOption(std::string name, std::string help, uint32_t defaultValue)
{
    return Add(Spec(std::move(name), std::move(help), ArgumentType::UInt32, std::to_string(defaultValue), true));
}

Arguments& Arguments::AddOption(std::string name, std::string help, uint64_t defaultValue)
{
    return Add(Spec(std::move(name), std::move(help), ArgumentType::UInt64, std::to_string(defaultValue), true));
}

Arguments& Arguments::AddOption(std::string name, std::string help, float defaultValue)
{
    return Add(Spec(std::move(name), std::move(help), ArgumentType::Float, Shortest(defaultValue), true));
}

Arguments& Arguments::AddOption(std::string name, std::string help, double defaultValue)
{
    return Add(Spec(std::move(name), std::move(help), ArgumentType::Double, Shortest(defaultValue), true));
}

Arguments& Arguments::AddOption(std::string name, std::string help, bool defaultValue)
{
    return Add(Spec(std::move(name), std::move(help), ArgumentType::Boolean, defaultValue ? "true" : "false", true));
}

Arguments& Arguments::AddOption(std::string name, std::string help, ArgumentType type)
{
    return Add(Spec(std::move(name), std::move(help), type, "", false));
}

Arguments& Arguments::AddChoice(std::string name, std::string help, std::vector<std::string> choices,
                                std::string defaultChoice)
{
    if (std::find(choices.begin(), choices.end(), defaultChoice) == choices.end())
    {
        AssertionFailed("default among the choices",
                        "the default " + defaultChoice + " of " + name + " is not one of its choices");
        return *this;
    }
    ArgumentSpec spec = Spec(std::move(name), std::move(help), ArgumentType::Choice, std::move(defaultChoice), true);
    spec.choices = std::move(choices);
    return Add(std::move(spec));
}

Arguments& Arguments::AddList(std::string name, std::string help)
{
    return Add(Spec(std::move(name), std::move(help), ArgumentType::List, "", false));
}

Arguments& Arguments::AddPositional(std::string name, std::string help)
{
    ArgumentSpec spec = Spec(std::move(name), std::move(help), ArgumentType::Positional, "", false);
    spec.required = true;
    return Add(std::move(spec));
}

Arguments& Arguments::SetShortName(char letter)
{
    ArgumentSpec& spec = Last("SetShortName");
    const bool taken = std::any_of(specs_.begin(), specs_.end(),
                                   [&](const ArgumentSpec& other) { return other.shortName == letter; });
    if (letter == 'h' || taken)
    {
        AssertionFailed("unique short name", std::string("short name -") + letter +
                                                 (letter == 'h' ? " is reserved for the help" : " declared twice"));
        return *this;
    }
    spec.shortName = letter;
    return *this;
}

Arguments& Arguments::SetRequired()
{
    ArgumentSpec& spec = Last("SetRequired");
    spec.required = true;
    spec.hasDefault = false;   // a required option is never filled in by a default
    return *this;
}

Arguments& Arguments::SetOptional()
{
    Last("SetOptional").required = false;
    return *this;
}

Arguments& Arguments::SetRange(double min, double max)
{
    ArgumentSpec& spec = Last("SetRange");
    if (!IsNumeric(spec.type))
    {
        AssertionFailed("IsNumeric(type)", "SetRange on " + spec.name + ", which is not a number");
        return *this;
    }
    if (spec.hasDefault)                                        // the default is the program's own: outside its range, a bug
    {
        double value = 0.0;
        std::from_chars(spec.defaultText.data(), spec.defaultText.data() + spec.defaultText.size(), value);
        if (value < min || value > max)
        {
            AssertionFailed("default in range", "the default " + spec.defaultText + " of " + spec.name +
                                                    " is outside its range, " + Shortest(min) + " to " + Shortest(max));
            return *this;
        }
    }
    spec.hasRange = true;
    spec.rangeMin = min;
    spec.rangeMax = max;
    return *this;
}

Arguments& Arguments::SetValueName(std::string name)
{
    Last("SetValueName").valueName = std::move(name);
    return *this;
}

Arguments& Arguments::SetEnvironment(std::string variable)
{
    Last("SetEnvironment").environment = std::move(variable);
    return *this;
}
//@@ end

//@@ step 18
namespace
{
// "none, stage or access"
std::string ChoiceList(const std::vector<std::string>& choices)
{
    std::string out;
    for (size_t i = 0; i < choices.size(); ++i)
        out += (i == 0 ? "" : (i + 1 == choices.size() ? " or " : ", ")) + choices[i];
    return out;
}

bool AllDigits(std::string_view text)
{
    return !text.empty() && std::all_of(text.begin(), text.end(), [](char c) { return c >= '0' && c <= '9'; });
}

// The whole of @p text as a number of type N, or false: "12x" and "" are not numbers, and neither is "12 ".
template <typename N>
bool Whole(const std::string& text, N& out)
{
    const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), out);
    return error == std::errc{} && end == text.data() + text.size();
}

// @p text, read as @p spec's type, or the reason it cannot be; @p who is how the error names the source:
// "--frames" for the command line, "$FRG_FRAMES" for an environment variable.
Result<ArgumentValue> ParseValue(const ArgumentSpec& spec, const std::string& text, const std::string& who)
{
    const auto wrong = [&](std::string_view expected) {
        return Fail<ArgumentValue>(ErrorCode::InvalidArgument,
                                   who + " expects " + std::string(expected) + ", got \"" + text + "\"");
    };
    const auto tooBig = [&](std::string_view what) {
        return Fail<ArgumentValue>(ErrorCode::InvalidArgument, who + ": " + text + " is out of range for " + std::string(what));
    };
    const auto outsideRange = [&](double value) {
        return spec.hasRange && (value < spec.rangeMin || value > spec.rangeMax);
    };
    const auto rangeError = [&]() {
        return Fail<ArgumentValue>(ErrorCode::InvalidArgument, who + " must be from " + Shortest(spec.rangeMin) + " to " +
                                                                   Shortest(spec.rangeMax) + ", got " + text);
    };

    switch (spec.type)
    {
    case ArgumentType::Text:
    case ArgumentType::Positional:
        return ArgumentValue{text};
    case ArgumentType::Path:
        return ArgumentValue{std::filesystem::path(text)};
    case ArgumentType::Choice:
        if (std::find(spec.choices.begin(), spec.choices.end(), text) == spec.choices.end())
            return Fail<ArgumentValue>(ErrorCode::InvalidArgument,
                                       who + " must be one of " + ChoiceList(spec.choices) + ", got \"" + text + "\"");
        return ArgumentValue{text};
    case ArgumentType::Boolean:
    case ArgumentType::Flag:                   // a flag's environment variable takes the same words
        if (text == "true" || text == "on" || text == "1" || text == "yes") return ArgumentValue{true};
        if (text == "false" || text == "off" || text == "0" || text == "no") return ArgumentValue{false};
        return wrong("true or false");
    case ArgumentType::Int32:
    case ArgumentType::Int64: {
        int64_t value{};
        if (!Whole(text, value))
        {
            const bool negative = !text.empty() && text[0] == '-';
            if (AllDigits(std::string_view(text).substr(negative ? 1 : 0)))
                return tooBig("a 64-bit whole number");   // all digits, but more than 64 bits hold
            return wrong("a whole number");
        }
        if (spec.type == ArgumentType::Int32 &&
            (value < std::numeric_limits<int32_t>::min() || value > std::numeric_limits<int32_t>::max()))
            return tooBig("a 32-bit whole number");
        if (outsideRange(static_cast<double>(value)))
            return rangeError();
        return ArgumentValue{value};
    }
    case ArgumentType::UInt32:
    case ArgumentType::UInt64: {
        uint64_t value{};
        if (!text.empty() && text[0] == '-')
            return wrong("a whole number of 0 or more");   // from_chars would refuse it too, but say why
        if (!Whole(text, value))
        {
            if (AllDigits(text))
                return tooBig("a 64-bit whole number of 0 or more");
            return wrong("a whole number of 0 or more");
        }
        if (spec.type == ArgumentType::UInt32 && value > std::numeric_limits<uint32_t>::max())
            return tooBig("a 32-bit whole number of 0 or more");
        if (outsideRange(static_cast<double>(value)))
            return rangeError();
        return ArgumentValue{value};
    }
    case ArgumentType::Float:
    case ArgumentType::Double: {
        double value{};
        if (!Whole(text, value))
            return wrong("a number");
        if (spec.type == ArgumentType::Float && std::abs(value) > std::numeric_limits<float>::max())
            return tooBig("a 32-bit number");
        if (outsideRange(value))
            return rangeError();
        return ArgumentValue{value};
    }
    default:
        return wrong("a value");
    }
}
} // namespace
//@@ end

//@@ step 19
namespace
{
// A value as Describe writes it: what would be typed to give it again.
std::string ValueText(const ArgumentValue& value)
{
    if (auto* b = std::get_if<bool>(&value)) return *b ? "true" : "false";
    if (auto* s = std::get_if<std::string>(&value)) return *s;
    if (auto* p = std::get_if<std::filesystem::path>(&value)) return p->generic_string();
    if (auto* i = std::get_if<int64_t>(&value)) return std::to_string(*i);
    if (auto* u = std::get_if<uint64_t>(&value)) return std::to_string(*u);
    if (auto* d = std::get_if<double>(&value)) return Shortest(*d);
    return {};
}

std::string Quoted(const std::string& text)
{
    return text.find(' ') == std::string::npos ? text : "\"" + text + "\"";
}
} // namespace

std::string ParsedArguments::Describe() const
{
    std::string out;
    const auto add = [&](const std::string& word) { out += (out.empty() ? "" : " ") + word; };
    for (const ArgumentSpec& spec : specs_)
    {
        if (spec.type == ArgumentType::Positional)
            continue;                                           // positionals come last, in the order given
        const auto found = values_.find(spec.name);
        if (found == values_.end())
            continue;                                           // no value: nothing to reproduce
        if (spec.type == ArgumentType::Flag)
        {
            const bool on = std::get<bool>(found->second);
            if (on) add("--" + spec.name);
            else if (spec.defaultText == "true") add("--no-" + spec.name);   // off, though it is on by default
            continue;
        }
        if (spec.type == ArgumentType::List)
        {
            for (const std::string& each : std::get<std::vector<std::string>>(found->second))
                add("--" + spec.name + "=" + Quoted(each));
            continue;
        }
        add("--" + spec.name + "=" + Quoted(ValueText(found->second)));
    }
    for (const std::string& positional : positionals_)
        add(Quoted(positional));
    return out;
}
//@@ end

//@@ step 20
namespace
{
// How many single-letter changes turn @p a into @p b: one row of the usual table, kept as it fills.
size_t EditDistance(std::string_view a, std::string_view b)
{
    std::vector<size_t> row(b.size() + 1);
    for (size_t j = 0; j <= b.size(); ++j)
        row[j] = j;
    for (size_t i = 1; i <= a.size(); ++i)
    {
        size_t diagonal = row[0];
        row[0] = i;
        for (size_t j = 1; j <= b.size(); ++j)
        {
            const size_t above = row[j];
            row[j] = std::min({row[j] + 1, row[j - 1] + 1, diagonal + (a[i - 1] == b[j - 1] ? 0u : 1u)});
            diagonal = above;
        }
    }
    return row[b.size()];
}
} // namespace

Result<ParsedArguments> Arguments::Parse(int argc, const char* const* argv) const
{
    std::vector<std::string> words;
    for (int i = 1; i < argc; ++i)   // argv[0] is the program's own path, not an argument
        words.emplace_back(argv[i]);
    return Parse(std::span<const std::string>(words));
}

Result<ParsedArguments> Arguments::Parse(std::span<const std::string> words) const
{
    ParsedArguments out;
    out.specs_ = specs_;
    const auto fail = [&](std::string why) -> Result<ParsedArguments> {
        Error error{ErrorCode::InvalidArgument, std::move(why)};
        LogError() << LogCategory() << error << End();          // logged once, here, with its reason
        return error;
    };

    // --help first: before anything is checked, so a broken command line can still ask for the help.
    for (const std::string& word : words)
    {
        if (word == "--") break;
        if (word == "--help" || word == "-h")
        {
            out.helpRequested_ = true;
            return out;
        }
    }

    const auto byLongName = [&](std::string_view name) -> const ArgumentSpec* {
        for (const ArgumentSpec& spec : specs_)
            if (spec.type != ArgumentType::Positional && spec.name == name) return &spec;
        return nullptr;
    };
    const auto byShortName = [&](char letter) -> const ArgumentSpec* {
        for (const ArgumentSpec& spec : specs_)
            if (spec.shortName == letter) return &spec;
        return nullptr;
    };
    const auto unknown = [&](const std::string& shown, std::string_view name) {
        std::string nearest;
        size_t nearestDistance = 3;                             // within two edits, or no suggestion
        for (const ArgumentSpec& spec : specs_)
        {
            if (spec.type == ArgumentType::Positional) continue;
            if (const size_t d = EditDistance(name, spec.name); d < nearestDistance) { nearestDistance = d; nearest = spec.name; }
        }
        return fail("unknown option " + shown + (nearest.empty() ? "" : " (did you mean --" + nearest + "?)"));
    };
    const auto setFlag = [&](const ArgumentSpec& spec, bool on) -> std::optional<std::string> {
        if (out.given_.count(spec.name)) return "--" + spec.name + " given more than once";
        out.values_[spec.name] = on;
        out.given_[spec.name] = true;
        return std::nullopt;
    };
    const auto assign = [&](const ArgumentSpec& spec, const std::string& text) -> std::optional<std::string> {
        if (spec.type == ArgumentType::List)                    // a list collects every value, in order
        {
            ArgumentValue& value = out.values_[spec.name];
            if (!std::holds_alternative<std::vector<std::string>>(value)) value = std::vector<std::string>{};
            std::get<std::vector<std::string>>(value).push_back(text);
            out.given_[spec.name] = true;
            return std::nullopt;
        }
        if (out.given_.count(spec.name)) return "--" + spec.name + " given more than once";
        auto parsed = ParseValue(spec, text, "--" + spec.name);
        if (!parsed) return parsed.GetError().Detail();
        out.values_[spec.name] = std::move(parsed).Value();
        out.given_[spec.name] = true;
        return std::nullopt;
    };

    std::vector<const ArgumentSpec*> positionals;
    for (const ArgumentSpec& spec : specs_)
        if (spec.type == ArgumentType::Positional) positionals.push_back(&spec);
    size_t nextPositional = 0;
    bool afterDashes = false;

    for (size_t i = 0; i < words.size(); ++i)
    {
        const std::string& word = words[i];
        if (!afterDashes && word == "--")
        {
            afterDashes = true;                                 // everything after is positional, dashes and all
            continue;
        }
        if (!afterDashes && word.size() > 2 && word.rfind("--", 0) == 0)       // --name, --name=value, --no-name
        {
            std::string name = word.substr(2), value;
            bool joined = false;
            if (const size_t equals = name.find('='); equals != std::string::npos)
            {
                value = name.substr(equals + 1);
                name = name.substr(0, equals);
                joined = true;
            }
            const ArgumentSpec* spec = byLongName(name);
            if (!spec && name.rfind("no-", 0) == 0)
            {
                const ArgumentSpec* flag = byLongName(name.substr(3));
                if (flag && flag->type == ArgumentType::Flag)
                {
                    if (joined) return fail("--" + flag->name + " takes no value");
                    if (auto why = setFlag(*flag, false)) return fail(*why);
                    continue;
                }
            }
            if (!spec) return unknown("--" + name, name);
            if (spec->type == ArgumentType::Flag)
            {
                if (joined) return fail("--" + spec->name + " takes no value");
                if (auto why = setFlag(*spec, true)) return fail(*why);
                continue;
            }
            if (!joined)
            {
                if (i + 1 >= words.size()) return fail("--" + spec->name + " expects a value");
                value = words[++i];                             // the next word, whatever it is: "--offset -5" works
            }
            if (auto why = assign(*spec, value)) return fail(*why);
            continue;
        }
        const bool looksShort = word.size() >= 2 && word[0] == '-' && word[1] != '-' && !(word[1] >= '0' && word[1] <= '9');
        if (!afterDashes && looksShort)                         // -o value, -abc; "-5" is a value, not an option
        {
            for (size_t k = 1; k < word.size(); ++k)
            {
                const ArgumentSpec* spec = byShortName(word[k]);
                if (!spec) return fail(std::string("unknown option -") + word[k]);
                if (spec->type == ArgumentType::Flag)
                {
                    if (auto why = setFlag(*spec, true)) return fail(*why);
                    continue;
                }
                if (k + 1 != word.size() || i + 1 >= words.size())   // a value option only last, with a word after it
                    return fail("--" + spec->name + " expects a value");
                if (auto why = assign(*spec, words[++i])) return fail(*why);
            }
            continue;
        }
        if (nextPositional >= positionals.size()) return fail("unexpected argument \"" + word + "\"");
        const ArgumentSpec& spec = *positionals[nextPositional++];
        out.values_[spec.name] = word;
        out.given_[spec.name] = true;
        out.positionals_.push_back(word);
    }

    // Everything not given: its environment variable, then its default; a required one with neither is an error.
    for (const ArgumentSpec& spec : specs_)
    {
        if (out.given_.count(spec.name)) continue;
        if (!spec.environment.empty())
        {
            if (const char* text = std::getenv(spec.environment.c_str()); text && *text)
            {
                auto parsed = ParseValue(spec, text, "$" + spec.environment);
                if (!parsed) return fail(parsed.GetError().Detail());
                out.values_[spec.name] = std::move(parsed).Value();
                continue;
            }
        }
        if (spec.required)
            return fail(spec.type == ArgumentType::Positional ? "missing <" + spec.name + ">" : "--" + spec.name + " is required");
        if (spec.type == ArgumentType::List)
        {
            out.values_[spec.name] = std::vector<std::string>{};
            continue;
        }
        if (spec.type == ArgumentType::Flag)
        {
            out.values_[spec.name] = spec.defaultText == "true";
            continue;
        }
        if (spec.hasDefault)                                    // always parses: typed by its default, range checked by SetRange
            if (auto parsed = ParseValue(spec, spec.defaultText, "--" + spec.name); parsed)
                out.values_[spec.name] = std::move(parsed).Value();
    }

    LogInfo() << LogCategory() << program_ << " " << out.Describe() << End();
    return out;
}
//@@ end

//@@ step 21
namespace
{
std::string_view TypeWord(ArgumentType type)
{
    switch (type)
    {
    case ArgumentType::Path:       return "a path";
    case ArgumentType::Text:       return "text";
    case ArgumentType::Choice:     return "a choice";
    case ArgumentType::Flag:       return "a flag";
    case ArgumentType::Boolean:    return "a boolean";
    case ArgumentType::List:       return "a list";
    case ArgumentType::Int32:      return "int";
    case ArgumentType::Int64:      return "int64_t";
    case ArgumentType::UInt32:     return "uint32_t";
    case ArgumentType::UInt64:     return "uint64_t";
    case ArgumentType::Float:      return "float";
    case ArgumentType::Double:     return "double";
    case ArgumentType::Positional: return "a positional";
    }
    return "?";
}

bool Declared(const std::vector<ArgumentSpec>& specs, std::string_view name)
{
    return std::any_of(specs.begin(), specs.end(), [&](const ArgumentSpec& spec) { return spec.name == name; });
}

// Whether Get<asked> may read @p name: it was declared (Find has said so if not), as one of @p allowed, with a value.
bool Readable(bool declared, const ArgumentValue* value, ArgumentType type, std::string_view name,
              std::initializer_list<ArgumentType> allowed, std::string_view asked)
{
    if (!declared) return false;
    if (std::find(allowed.begin(), allowed.end(), type) == allowed.end())
    {
        AssertionFailed("declared type", std::string(name) + " is declared as " + std::string(TypeWord(type)) + ", not " +
                                             std::string(asked));
        return false;
    }
    if (!value)
    {
        AssertionFailed("Has(name)", std::string(name) + " has no value: check Has first");
        return false;
    }
    return true;
}
} // namespace

const ArgumentValue* ParsedArguments::Find(std::string_view name, ArgumentType& type) const
{
    const auto spec = std::find_if(specs_.begin(), specs_.end(), [&](const ArgumentSpec& s) { return s.name == name; });
    if (spec == specs_.end())
    {
        AssertionFailed("declared", "there is no option named " + std::string(name));
        return nullptr;
    }
    type = spec->type;
    const auto found = values_.find(name);
    return found == values_.end() ? nullptr : &found->second;
}

template <>
std::string ParsedArguments::Get<std::string>(std::string_view name) const
{
    ArgumentType type{};
    const ArgumentValue* v = Find(name, type);
    if (!Readable(Declared(specs_, name), v, type, name, {ArgumentType::Text, ArgumentType::Choice, ArgumentType::Positional}, "std::string")) return {};
    return std::get<std::string>(*v);
}

template <>
std::filesystem::path ParsedArguments::Get<std::filesystem::path>(std::string_view name) const
{
    ArgumentType type{};
    const ArgumentValue* v = Find(name, type);
    if (!Readable(Declared(specs_, name), v, type, name, {ArgumentType::Path}, "std::filesystem::path")) return {};
    return std::get<std::filesystem::path>(*v);
}

template <>
bool ParsedArguments::Get<bool>(std::string_view name) const
{
    ArgumentType type{};
    const ArgumentValue* v = Find(name, type);
    if (!Readable(Declared(specs_, name), v, type, name, {ArgumentType::Flag, ArgumentType::Boolean}, "bool")) return false;
    return std::get<bool>(*v);
}

template <>
int ParsedArguments::Get<int>(std::string_view name) const
{
    ArgumentType type{};
    const ArgumentValue* v = Find(name, type);
    if (!Readable(Declared(specs_, name), v, type, name, {ArgumentType::Int32}, "int")) return 0;
    return static_cast<int>(std::get<int64_t>(*v));   // Parse checked that it fits
}

template <>
int64_t ParsedArguments::Get<int64_t>(std::string_view name) const
{
    ArgumentType type{};
    const ArgumentValue* v = Find(name, type);
    if (!Readable(Declared(specs_, name), v, type, name, {ArgumentType::Int64}, "int64_t")) return 0;
    return std::get<int64_t>(*v);
}

template <>
uint32_t ParsedArguments::Get<uint32_t>(std::string_view name) const
{
    ArgumentType type{};
    const ArgumentValue* v = Find(name, type);
    if (!Readable(Declared(specs_, name), v, type, name, {ArgumentType::UInt32}, "uint32_t")) return 0;
    return static_cast<uint32_t>(std::get<uint64_t>(*v));
}

template <>
uint64_t ParsedArguments::Get<uint64_t>(std::string_view name) const
{
    ArgumentType type{};
    const ArgumentValue* v = Find(name, type);
    if (!Readable(Declared(specs_, name), v, type, name, {ArgumentType::UInt64}, "uint64_t")) return 0;
    return std::get<uint64_t>(*v);
}

template <>
float ParsedArguments::Get<float>(std::string_view name) const
{
    ArgumentType type{};
    const ArgumentValue* v = Find(name, type);
    if (!Readable(Declared(specs_, name), v, type, name, {ArgumentType::Float}, "float")) return 0.0f;
    return static_cast<float>(std::get<double>(*v));
}

template <>
double ParsedArguments::Get<double>(std::string_view name) const
{
    ArgumentType type{};
    const ArgumentValue* v = Find(name, type);
    if (!Readable(Declared(specs_, name), v, type, name, {ArgumentType::Double}, "double")) return 0.0;
    return std::get<double>(*v);
}

std::vector<std::string> ParsedArguments::GetList(std::string_view name) const
{
    ArgumentType type{};
    const ArgumentValue* v = Find(name, type);
    if (!Declared(specs_, name))
        return {};                                              // Find has already reported it
    if (type != ArgumentType::List)
    {
        AssertionFailed("type == List", std::string(name) + " is declared as " + std::string(TypeWord(type)) + ", not a list");
        return {};
    }
    return v ? std::get<std::vector<std::string>>(*v) : std::vector<std::string>{};
}

bool ParsedArguments::Has(std::string_view name) const
{
    return values_.find(name) != values_.end();
}

bool ParsedArguments::WasGiven(std::string_view name) const
{
    return given_.find(name) != given_.end();
}
//@@ end

//@@ step 22
namespace
{
bool TakesValue(ArgumentType type)
{
    return type != ArgumentType::Flag && type != ArgumentType::Positional;
}
} // namespace

std::string_view ValueNameOf(ArgumentType type) noexcept
{
    switch (type)
    {
    case ArgumentType::Path:    return "path";
    case ArgumentType::Boolean: return "true|false";
    case ArgumentType::Choice:  return "choice";
    case ArgumentType::Int32:
    case ArgumentType::Int64:
    case ArgumentType::UInt32:
    case ArgumentType::UInt64:
    case ArgumentType::Float:
    case ArgumentType::Double:  return "number";
    default:                    return "text";
    }
}

std::string Arguments::Help() const
{
    const auto valueName = [](const ArgumentSpec& spec) {
        return spec.valueName.empty() ? std::string(ValueNameOf(spec.type)) : spec.valueName;
    };
    // Each row is a left column (names) and a description; positionals and options are listed apart.
    std::vector<std::pair<std::string, std::string>> arguments, options;
    for (const ArgumentSpec& spec : specs_)
    {
        std::string description = spec.help;
        if (spec.type == ArgumentType::Positional)
        {
            arguments.push_back({"  " + (spec.required ? "<" + spec.name + ">" : "[<" + spec.name + ">]"), description});
            continue;
        }
        std::string left = "  " + (spec.shortName ? std::string("-") + spec.shortName + ", " : std::string("    ")) +
                           (spec.type == ArgumentType::Flag && spec.defaultText == "true" ? "--[no-]" : "--") + spec.name;
        if (TakesValue(spec.type)) left += " <" + valueName(spec) + ">";
        if (spec.type == ArgumentType::Choice) description += ": " + ChoiceList(spec.choices);
        if (spec.hasRange) description += ", " + Shortest(spec.rangeMin) + " to " + Shortest(spec.rangeMax);
        if (spec.type == ArgumentType::List) description += " (repeatable)";
        if (spec.required) description += " (required)";
        else if (spec.hasDefault && spec.type != ArgumentType::Flag) description += " (default: " + spec.defaultText + ")";
        else if (spec.type == ArgumentType::Flag && spec.defaultText == "true") description += " (default: on)";
        if (!spec.environment.empty()) description += " (or $" + spec.environment + ")";
        options.push_back({left, description});
    }
    options.push_back({"  -h, --help", "Show this help and exit"});

    // The description column starts two past the widest left column of at most 28; a wider one gets a line of its own.
    size_t width = 0;
    for (const auto* rows : {&arguments, &options})
        for (const auto& [left, description] : *rows)
            if (left.size() <= 28) width = std::max(width, left.size());
    const size_t column = width + 2;
    const auto row = [&](const std::string& left, const std::string& description) {
        std::string out = left.size() <= width ? left + std::string(column - left.size(), ' ')
                                               : left + "\n" + std::string(column, ' ');
        size_t used = column;
        bool lineStart = true;
        for (size_t from = 0; from <= description.size();)     // word by word, wrapping before column 80
        {
            size_t to = description.find(' ', from);
            if (to == std::string::npos) to = description.size();
            const std::string word = description.substr(from, to - from);
            if (!lineStart && used + 1 + word.size() > 80)
            {
                out += "\n" + std::string(column, ' ');
                used = column;
                lineStart = true;
            }
            if (!lineStart)
            {
                out += ' ';
                ++used;
            }
            out += word;
            used += word.size();
            lineStart = false;
            from = to + 1;
        }
        return out + "\n";
    };

    std::string help = program_ + (description_.empty() ? "" : " — " + description_) + "\n\nUsage: " + program_ + " [options]";
    for (const ArgumentSpec& spec : specs_)                     // required options first, as they must be written
        if (spec.required && spec.type != ArgumentType::Positional)
            help += " --" + spec.name + (TakesValue(spec.type) ? " <" + valueName(spec) + ">" : "");
    for (const ArgumentSpec& spec : specs_)
        if (spec.type == ArgumentType::Positional)
            help += spec.required ? " <" + spec.name + ">" : " [<" + spec.name + ">]";
    help += "\n";
    if (!arguments.empty())
    {
        help += "\nArguments:\n";
        for (const auto& [left, description] : arguments) help += row(left, description);
    }
    help += "\nOptions:\n";
    for (const auto& [left, description] : options) help += row(left, description);
    return help;
}

ParsedArguments Arguments::ParseOrExit(int argc, const char* const* argv) const
{
    auto parsed = Parse(argc, argv);
    if (!parsed)
        std::exit(1);                                           // Parse has logged why
    if (parsed->HelpRequested())
    {
        std::cout << Help();
        std::exit(0);
    }
    return std::move(parsed).Value();
}
//@@ end
} // namespace FRG::Core
