# Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
"""Lesson 10's mutations: each one change to the reference's Lesson 10 code; the run shows which test catches it.
    python mutations.py <course folder> > mutations.out      (Git Bash or cmd; TestEngine.bat finds cl)
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 and Mesa's lavapipe,
`llvmpipe (LLVM 21.1.7, 256 bits)`, as TestEngine.bat builds: cl, /W3.
Each mutation edits refimpl.cpp (list M) or the reference's Core/Result.hpp, where Result's templates are written (dict
MH), puts it in a copy of the course's frg/ (refimpl.cpp as its only source, src/Reference.cpp; the reference headers
over the course's), and runs TestEngine.bat 10 there, as the learner runs it from a Windows prompt (Git's Unix tools
off PATH). TestEngine.bat builds every file again on each run.
ONLY='name|name' runs only those (a name that matches none runs only "unchanged"). PART='k/n' runs every n-th
mutation from the k-th (k from 1), so that n copies can run side by side. REPEAT=n runs each chosen mutation n times.
SANITIZE=1 runs TestEngine.bat 10 sanitize (cl's AddressSanitizer) in place of TestEngine.bat 10.
DRYRUN=1 checks every search string and stops before any compile. Each search string must occur exactly once in the
text it edits.
Verdicts: CAUGHT (a test failed or crashed), MISSED (every test passed), NOT BUILT (the compiler refused the mistake:
cl's first error is printed), NO COUNT (the run ended with neither: its last lines are printed)."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path
C = Path(sys.argv[1]); H = Path('MAINTAINERS/engine_reference')
REF = (H / 'refimpl.cpp').read_text(encoding='utf-8')
HDR = (H / 'include' / 'Core' / 'Result.hpp').read_text(encoding='utf-8')

M = [
    # Step 15: names, frames and one line
    ('15 context: a frame put first, not appended', [(
        'Error& Error::Context(std::string what, std::source_location where) & { frames_.push_back({std::move(what), where}); return *this; }',
        'Error& Error::Context(std::string what, std::source_location where) & { frames_.insert(frames_.begin(), Error::Frame{std::move(what), where}); return *this; }')]),
    ('15 place: the whole path, not the file name', [(
        'return std::filesystem::path(where.file_name()).filename().string() + ":" + std::to_string(where.line());',
        'return std::string(where.file_name()) + ":" + std::to_string(where.line());')]),
    ('15 tostring: one space before the place', [('self += "  (" + Place(where_) + ")";', 'self += " (" + Place(where_) + ")";')]),
    ('15 tostring: frames oldest first', [(
        'std::string out = frames_.back().what + "  (" + Place(frames_.back().where) + ")";\n'
        '    for (size_t i = frames_.size() - 1; i-- > 0;) out += "\\n<- " + frames_[i].what + "  (" + Place(frames_[i].where) + ")";',
        'std::string out = frames_.front().what + "  (" + Place(frames_.front().where) + ")";\n'
        '    for (size_t i = 1; i < frames_.size(); ++i) out += "\\n<- " + frames_[i].what + "  (" + Place(frames_[i].where) + ")";')]),
    ('15 tostring: a VkResult with no name left blank', [(
        '(n.empty() ? "VkResult(" + std::to_string(int(vk_)) + ")" : std::string(n))', 'std::string(n)')]),
    ('15 nameof: a code spelt otherwise', [('case ErrorCode::ValidationFailed: return "ValidationFailed";',
                                            'case ErrorCode::ValidationFailed: return "Validation";')]),
    # Step 16: into the log
    ('16 log: the detail, not the whole story', [(
        'LogMessage& operator<<(LogMessage& message, const Error& error) { return message << error.ToString(); }',
        'LogMessage& operator<<(LogMessage& message, const Error& error) { return message << error.Detail(); }')]),
    ('16 log: the temporary message gets the detail only', [(
        'LogMessage& operator<<(LogMessage&& message, const Error& error) { return message << error.ToString(); }',
        'LogMessage& operator<<(LogMessage&& message, const Error& error) { return message << error.Detail(); }')]),
    # Step 17: declaring options
    ('17 declare: a name declared twice accepted', [(
        'const bool twice = std::any_of(specs_.begin(), specs_.end(), [&](const ArgumentSpec& s) { return s.name == spec.name; });',
        'const bool twice = false;')]),
    ('17 declare: a Set before any option not reported', [(
        'if (specs_.empty()) { AssertionFailed("!specs_.empty()", std::string(what) + " called before any option was declared"); scratch = {}; return scratch; }',
        'if (specs_.empty()) { scratch = {}; return scratch; }')]),
    ('17 declare: SetRange on a path accepted', [('if (!IsNumeric(s.type)) { AssertionFailed', 'if (false) { AssertionFailed')]),
    ('17 declare: a default outside its range accepted', [('if (v < min || v > max) { AssertionFailed("default in range"',
                                                            'if (false) { AssertionFailed("default in range"')]),
    ('17 declare: a double default kept with std::to_string', [('ArgumentType::Double, Shortest(d), true', 'ArgumentType::Double, std::to_string(d), true')]),
    ('17 declare: a text default typed as a boolean', [(
        'ArgumentType::Text, d ? d : "", true', 'ArgumentType::Boolean, d ? "true" : "false", true')]),
    ('17 declare: a flag always off by default', [('ArgumentType::Flag, on ? "true" : "false", true', 'ArgumentType::Flag, "false", true')]),
    ('17 declare: SetRequired keeps the default', [('s.required = true; s.hasDefault = false; return *this;', 's.required = true; return *this;')]),
    # Step 18: reading one value strictly
    ('18 value: a number need not fill the word', [(
        'return r.ec == std::errc{} && r.ptr == text.data() + text.size(); };', 'return r.ec == std::errc{}; };')]),
    ('18 value: no 32-bit limit for an int', [(
        'if (spec.type == ArgumentType::Int32 && (v < std::numeric_limits<int32_t>::min() || v > std::numeric_limits<int32_t>::max()))',
        'if (false)')]),
    ('float: no abs, a large negative accepted', [(
        'spec.type == ArgumentType::Float && std::abs(v) > std::numeric_limits<float>::max()',
        'spec.type == ArgumentType::Float && v > std::numeric_limits<float>::max()')]),
    ('18 value: a boolean takes only true and false', [(
        'if (text == "true" || text == "on" || text == "1" || text == "yes") return ArgumentValue{true};',
        'if (text == "true") return ArgumentValue{true};')]),
    ('18 value: the choices joined with commas only', [('(i + 1 == c.size() ? " or " : ", ")', '", "')]),
    ('18 value: no range check', [('if (spec.hasRange && (v < spec.rangeMin || v > spec.rangeMax))', 'if (false)')]),
    # Step 19: describing a run
    ('19 describe: no quotes round a space', [('std::string Quoted(const std::string& s) { return s.find(\' \') == std::string::npos ? s : "\\"" + s + "\\""; }',
                                               'std::string Quoted(const std::string& s) { return s; }')]),
    ('19 describe: a double with std::to_string', [('if (auto* d = std::get_if<double>(&v)) return Shortest(*d);',
                                                    'if (auto* d = std::get_if<double>(&v)) return std::to_string(*d);')]),
    ('19 describe: a flag turned off not written', [('else if (s.defaultText == "true") add("--no-" + s.name); continue; }', 'continue; }')]),
    # Step 20: parsing
    ('20 parse: argv[0] taken as an argument', [('for (int i = 1; i < argc; ++i) words.emplace_back(argv[i]);',
                                                 'for (int i = 0; i < argc; ++i) words.emplace_back(argv[i]);')]),
    ('20 parse: --help not looked for first', [('if (w == "--help" || w == "-h") { out.helpRequested_ = true; return out; } }',
                                                'if (w == "--help-never") { out.helpRequested_ = true; return out; } }')]),
    ('20 parse: a failure not logged', [(
        'Error e{ErrorCode::InvalidArgument, std::move(why)};\n        LogError() << LogCategory() << e << End();',
        'Error e{ErrorCode::InvalidArgument, std::move(why)};')]),
    ('unknown: a suggestion three edits away', [('std::string best; size_t bestD = 3;', 'std::string best; size_t bestD = 4;')]),
    ('20 parse: an option given twice accepted', [(
        'if (out.given_.count(s.name)) return Error{ErrorCode::InvalidArgument, "--" + s.name + " given more than once"};', '')]),
    ('20 parse: -- does not end the options', [('if (!afterDashes && w == "--") { afterDashes = true; continue; }',
                                                'if (!afterDashes && w == "--") { continue; }')]),
    ('20 parse: a value letter not last in its group', [('if (k + 1 != w.size() || i + 1 >= words.size()) return fail',
                                                         'if (i + 1 >= words.size()) return fail')]),
    ('20 parse: a dash and a digit read as short names', [("w[0] == '-' && w[1] != '-' && !(w[1] >= '0' && w[1] <= '9')) {",
                                                           "w[0] == '-' && w[1] != '-') {")]),
    ('environment: set but empty read as a value', [('std::getenv(s.environment.c_str()); env && *env) {', 'std::getenv(s.environment.c_str()); env) {')]),
    ('20 parse: a variable counted as given', [(
        'out.values_[s.name] = std::move(parsed).Value(); continue;\n            }\n        }',
        'out.values_[s.name] = std::move(parsed).Value(); out.given_[s.name] = true; continue;\n            }\n        }')]),
    ('20 parse: success not logged', [('LogInfo() << LogCategory() << program_ << " " << out.Describe() << End();', '')]),
    # Step 21: reading the values
    ('21 get: the declared type not checked', [('if (std::find(std::begin(allowed), std::end(allowed), type) == std::end(allowed)) {',
                                                'if (false) {')]),
    ('21 get: an undeclared name not reported', [(
        'if (spec == specs_.end()) { AssertionFailed("declared", "there is no option named " + std::string(name)); return nullptr; }',
        'if (spec == specs_.end()) { return nullptr; }')]),
    ('21 get: WasGiven reads the values', [('bool ParsedArguments::WasGiven(std::string_view name) const { return given_.find(name) != given_.end(); }',
                                            'bool ParsedArguments::WasGiven(std::string_view name) const { return values_.find(name) != values_.end(); }')]),
    # Step 22: the help
    ('help: no 28-character cap on the column', [('for (const auto& [l, d] : *list) if (l.size() <= 28) width = std::max(width, l.size());',
                                                  'for (const auto& [l, d] : *list) width = std::max(width, l.size());')]),
    ('22 help: wrapped at 100, not 80', [('if (!firstWord && used + 1 + word.size() > 80)', 'if (!firstWord && used + 1 + word.size() > 100)')]),
    ('22 help: a hyphen for the em dash', [('(description_.empty() ? "" : " — " + description_)', '(description_.empty() ? "" : " - " + description_)')]),
    ('22 help: required options not in the usage line', [('if (s.required && s.type != ArgumentType::Positional)\n',
                                                         'if (false)\n')]),
    ('22 help: a flag on by default not said', [('else if (s.type == ArgumentType::Flag && s.defaultText == "true") d += " (default: on)";', '')]),
    ('22 help: a path\'s value name', [('case ArgumentType::Path: return "path"; case ArgumentType::Boolean: return "true|false";',
                                        'case ArgumentType::Path: return "file"; case ArgumentType::Boolean: return "true|false";')]),
    # Step 23: what the loader offers
    ('23 loader: the last extension dropped', [('for (uint32_t i = 0; i < n; ++i) names.emplace_back(p[i].extensionName); return names;',
                                                'for (uint32_t i = 0; i + 1 < n; ++i) names.emplace_back(p[i].extensionName); return names;')]),
    ("23 loader: the layer's name not passed on", [
        ('if (vkEnumerateInstanceExtensionProperties(layerName, &n, nullptr) != VK_SUCCESS) return {};', 'if (vkEnumerateInstanceExtensionProperties(nullptr, &n, nullptr) != VK_SUCCESS) return {};'),
        ('if (vkEnumerateInstanceExtensionProperties(layerName, &n, p.data()) < 0) return {};', 'if (vkEnumerateInstanceExtensionProperties(nullptr, &n, p.data()) < 0) return {};')]),
    ('23 loader: the last layer dropped', [('for (uint32_t i = 0; i < n; ++i) names.emplace_back(p[i].layerName); return names;',
                                            'for (uint32_t i = 0; i + 1 < n; ++i) names.emplace_back(p[i].layerName); return names;')]),
    # Step 24: the messenger's callback and the deleters
    ('24 callback: both your callback and the log', [('if (user) (*static_cast<DebugCallback*>(user))(ToSeverity(severity), message);\n    else LogValidationMessage',
                                                      'if (user) (*static_cast<DebugCallback*>(user))(ToSeverity(severity), message);\n    LogValidationMessage')]),
    ('24 callback: an error read as a warning', [('ToSeverity(VkDebugUtilsMessageSeverityFlagBitsEXT s) noexcept {\n    if (s & VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT) return MessageSeverity::Error;',
                                                  'ToSeverity(VkDebugUtilsMessageSeverityFlagBitsEXT s) noexcept {\n    if (s & VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT) return MessageSeverity::Warning;')]),
    ('24 deleter: the messenger never destroyed', [(
        'if (auto f = reinterpret_cast<PFN_vkDestroyDebugUtilsMessengerEXT>(vkGetInstanceProcAddr(owner, "vkDestroyDebugUtilsMessengerEXT"))) f(owner, h, nullptr);',
        '(void)h;')]),
    # Step 25: creating the instance
    ('instance: desired below minimum not checked', [(
        'if (desc.desiredApiVersion.WithoutPatch() < desc.minimumApiVersion.WithoutPatch())   // the caller', 'if (false)   // the caller')]),
    ('25 instance: the desired version, not the lower', [(
        'const ApiVersion negotiated = desc.desiredApiVersion.WithoutPatch() < loader ? desc.desiredApiVersion.WithoutPatch() : loader;',
        'const ApiVersion negotiated = desc.desiredApiVersion.WithoutPatch();')]),
    ('25 instance: only the last missing extension named', [(
        'all += (all.empty() ? "" : ", ") + m;\n        return fail(Error(ErrorCode::ExtensionMissing, "required instance',
        'all = m;\n        return fail(Error(ErrorCode::ExtensionMissing, "required instance')]),
    ("25 instance: the layers' own extensions not counted", [(
        'for (const auto& l : lay.enable) for (auto& e : EnumerateInstanceExtensions(l.c_str())) offered.push_back(std::move(e));', '')]),
    ('25 instance: a missing extension named before a missing layer', [(
        '    if (!lay.missingRequired.empty()) {\n'
        '        std::string all; for (const auto& m : lay.missingRequired) all += (all.empty() ? "" : ", ") + m;\n'
        '        return fail(Error(ErrorCode::LayerMissing, "required layers missing: " + all));\n'
        '    }\n'
        '    if (!ext.missingRequired.empty()) {\n'
        '        std::string all; for (const auto& m : ext.missingRequired) all += (all.empty() ? "" : ", ") + m;\n'
        '        return fail(Error(ErrorCode::ExtensionMissing, "required instance extensions missing: " + all));\n'
        '    }\n',
        '    if (!ext.missingRequired.empty()) {\n'
        '        std::string all; for (const auto& m : ext.missingRequired) all += (all.empty() ? "" : ", ") + m;\n'
        '        return fail(Error(ErrorCode::ExtensionMissing, "required instance extensions missing: " + all));\n'
        '    }\n'
        '    if (!lay.missingRequired.empty()) {\n'
        '        std::string all; for (const auto& m : lay.missingRequired) all += (all.empty() ? "" : ", ") + m;\n'
        '        return fail(Error(ErrorCode::LayerMissing, "required layers missing: " + all));\n'
        '    }\n')]),
    ('instance: validating from the request alone', [('const bool validating = desc.enableValidation && planUtils && planLayer;',
                                                      'const bool validating = desc.enableValidation;')]),
    ('25 instance: the messenger not chained into creation', [(
        'ci.pNext = LinkExtensionStructs(desc.extensionStructs, validating ? static_cast<void*>(&mi) : nullptr);',
        'ci.pNext = LinkExtensionStructs(desc.extensionStructs, nullptr);')]),
    ('25 instance: the callback not on the heap', [(
        'out.callback_ = std::make_unique<DebugCallback>(desc.debugCallback); user = out.callback_.get();',
        'DebugCallback local = desc.debugCallback; user = &local;')]),
    # Step 26: what the instance can tell you
    ('26 instance: every extension reported enabled', [(
        'return std::find(enabledExtensions_.begin(), enabledExtensions_.end(), name) != enabledExtensions_.end();\n}\nstd::vector<VkPhysicalDevice> Instance::EnumeratePhysicalDevices',
        'return true;\n}\nstd::vector<VkPhysicalDevice> Instance::EnumeratePhysicalDevices')]),
    ('26 instance: the list of GPUs not resized', [('d.resize(n); return d;', 'return d;')]),
    # Step 27: describing a GPU
    ('27 describe: the version not read', [('d.apiVersion = ApiVersion::FromPacked(p.apiVersion);', 'd.apiVersion = ApiVersion::FromPacked(VK_API_VERSION_1_3);')]),
    ('27 describe: the last extension dropped', [('for (uint32_t i = 0; i < n; ++i) d.extensions.emplace_back(ext[i].extensionName);',
                                                  'for (uint32_t i = 0; i + 1 < n; ++i) d.extensions.emplace_back(ext[i].extensionName);')]),
    ('describe: transfer from the transfer bit alone', [(
        '(q[i].queueFlags & (VK_QUEUE_TRANSFER_BIT | VK_QUEUE_GRAPHICS_BIT | VK_QUEUE_COMPUTE_BIT)) != 0;', '(q[i].queueFlags & VK_QUEUE_TRANSFER_BIT) != 0;')]),
    # Step 28: the device's deleter and accessors
    ('28 deleter: the device never destroyed', [('void Device::DeviceDeleter::operator()(VkDevice h) const noexcept { if (h) vkDestroyDevice(h, nullptr); }',
                                                 'void Device::DeviceDeleter::operator()(VkDevice h) const noexcept { (void)h; }')]),
    # Step 29: what the GPU has, and what is missing
    ('29 query: the 1.2 structure not chained', [('if (v12) query.Add(reinterpret_cast<ChainNode*>(&h12));', '')]),
    ('device: viewportIndexFromVertex needs only the index', [(
        'h12.shaderOutputViewportIndex && h12.shaderOutputLayer, "viewportIndexFromVertex"', 'h12.shaderOutputViewportIndex, "viewportIndexFromVertex"')]),
    ('29 lacking: descriptorIndexing by any one field', [(
        'need(want.descriptorIndexing, h12.descriptorIndexing && h12.runtimeDescriptorArray', 'need(want.descriptorIndexing, h12.descriptorIndexing || h12.runtimeDescriptorArray')]),
    # Step 30: the engine's structures, and yours merged in
    ('30 wanted: timeline semaphores never switched on', [('e12.timelineSemaphore = want.timelineSemaphores;', 'e12.timelineSemaphore = VK_FALSE;')]),
    ('30 wanted: demote to helper never switched on', [('e13.shaderDemoteToHelperInvocation = want.shaderDemoteToHelperInvocation;', 'e13.shaderDemoteToHelperInvocation = VK_FALSE;')]),
    ('device: Vulkan 1.2 merged up to sizeof', [(
        'offsetof(VkPhysicalDeviceVulkan12Features, subgroupBroadcastDynamicId) + sizeof(VkBool32), "Vulkan 1.2',
        'sizeof(VkPhysicalDeviceVulkan12Features), "Vulkan 1.2')]),
    ('30 merge: your fields not switched on', [('            d[k] = VK_TRUE;\n', '')]),
    # Step 31: creating the device
    ('31 create: a merged feature it lacks not refused', [(
        'if (!lacking.empty()) return fail(Error(ErrorCode::FeatureUnsupported, std::string(props.deviceName) + " lacks: " + lacking));\n    // A DeviceDesc',
        '// A DeviceDesc')]),
    ('31 create: the extensions not planned again', [('if (!plan.missingRequired.empty()) {', 'if (false) {')]),
    ('31 create: the engine\'s chain left off', [('ci.pNext = LinkExtensionStructs(others, chain.Head());', 'ci.pNext = LinkExtensionStructs(others, nullptr);')]),
    ('device: queue priority not passed', [('qi.pQueuePriorities = &desc.queuePriority;', 'static const float one = 1.0f; qi.pQueuePriorities = &one;')]),
    ('31 create: a repeated structure not refused', [('if (others[i] == others[j] || (t == static_cast<VkBaseOutStructure*>(others[j])->sType && !MayRepeatInChain(t)))',
                                                      'if (false)')]),
    # Step 32: choosing the GPU
    ('32 build: the choice not announced', [('<< "Selected " << chosen.name', '<< "Chose " << chosen.name')]),
    ('32 build: family 0, not the verdict\'s', [('desc.queueFamilyIndex = ScoreDevice(chosen, requirements_).queueFamily.value_or(0u);', 'desc.queueFamilyIndex = 0u;')]),
    ('32 build: no GPU suitable, no reasons', [('"no physical device meets the requirements:\\n" + reasons', '"no physical device meets the requirements"')]),
    # Step 33: what the device can find
    ('33 memory: typeBits ignored', [('if ((typeBits >> i & 1u) && (mem.memoryTypes[i].propertyFlags & properties) == properties) return i;',
                                      'if ((mem.memoryTypes[i].propertyFlags & properties) == properties) return i;')]),
    ('33 memory: walked from the last type', [('for (uint32_t i = 0; i < mem.memoryTypeCount; ++i)\n        if ((typeBits >> i & 1u)',
                                               'for (uint32_t i = mem.memoryTypeCount; i-- > 0;)\n        if ((typeBits >> i & 1u)')]),
    ('33 format: the linear features for any tiling', [('tiling == VK_IMAGE_TILING_LINEAR ? p.linearTilingFeatures : p.optimalTilingFeatures', 'p.linearTilingFeatures')]),
    ('33 samples: the colour counts alone', [(
        'properties_.limits.framebufferColorSampleCounts & properties_.limits.framebufferDepthSampleCounts;', 'properties_.limits.framebufferColorSampleCounts;')]),
    # Step 35: steps that stop at the first failure
    ('35 bool: true read as a failure', [('if (!succeeded) error_ = Error{ErrorCode::StepFailed', 'if (succeeded) error_ = Error{ErrorCode::StepFailed')]),
    ('35 bool: the StepFailed error at its own line', [(
        '"an earlier step failed: its error was logged where it happened", where};', '"an earlier step failed: its error was logged where it happened"};')]),
    ('35 ok: a failure', [('Result<void> Ok() noexcept { return {}; }', 'Result<void> Ok() noexcept { return Result<void>{false}; }')]),
    ('35 failed: not logged', [('    LogError(where) << LogCategoryName{"Failed"} << error << End();\n', '')]),
    ('35 failed: logged at its own line', [('LogError(where) << LogCategoryName{"Failed"}', 'LogError() << LogCategoryName{"Failed"}')]),
    ('35 failed: another category', [('LogError(where) << LogCategoryName{"Failed"}', 'LogError(where) << LogCategoryName{"Result"}')]),
    # Step 36: asking a GPU what it lacks
    ('36 missing: the extensions not checked', [('for (const std::string& e : requiredExtensions_) if (!Listed(have, e)) out.push_back("extension " + e);', '')]),
    ('36 missing: an optional feature counted', [('        if (!r.required) continue;\n        const FeatureStructInfo* s = FindFeatureStruct(r.sType);\n        bool present',
                                                  '        const FeatureStructInfo* s = FindFeatureStruct(r.sType);\n        bool present')]),
    ('36 missing: a structure the GPU cannot know chained', [(
        'if (s && askable(*s) && r.sType != VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2) zeroOnly.push_back',
        'if (s && r.sType != VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2) zeroOnly.push_back')]),
    # Step 37: enabling what was asked
    ('37 apply: a GPU lacking a requirement not refused', [('const std::vector<std::string> missing = Missing(gpu);\n    if (!missing.empty()) {',
                                                            'const std::vector<std::string> missing = Missing(gpu);\n    if (false) {')]),
    ('37 apply: the refusal not logged', [('        LogError() << LogCategoryName{"Device"} << e << End();\n        return e;\n    }\n    const std::vector<std::string> have = DeviceExtensionNames(gpu);',
                                           '        return e;\n    }\n    const std::vector<std::string> have = DeviceExtensionNames(gpu);')]),
    ('37 apply: the builder touched before the refusal', [('Error e(ErrorCode::FeatureUnsupported, std::string(props.deviceName) + " lacks: " + list);',
                                                           'builder.SetPhysicalDevice(gpu); Error e(ErrorCode::FeatureUnsupported, std::string(props.deviceName) + " lacks: " + list);')]),
    ('37 apply: an optional feature enabled unasked', [('if (probe.Missing(gpu).empty()) enabled_.push_back', 'if (true) enabled_.push_back')]),
    ('37 apply: an optional feature the GPU has left off', [('if (probe.Missing(gpu).empty()) enabled_.push_back', 'if (false) enabled_.push_back')]),
    ('37 apply: the structures not kept', [('structures_ = MakeStructures(enabled_);\n    for (void* p : structures_.Pointers()) builder.AddExtensionStruct(p);',
                                            'FeatureStructures local = MakeStructures(enabled_);\n    for (void* p : local.Pointers()) builder.AddExtensionStruct(p);')]),
    ('37 isenabled: the structure type alone', [('for (const FeatureRequest& f : enabled_) if (f.sType == sType && f.offset == offset) return true;',
                                                 'for (const FeatureRequest& f : enabled_) if (f.sType == sType) return true;')]),
    # Step 38: a device's extension functions
    ('38 load: nothing asked for', [('const PFN_vkVoidFunction p = vkGetDeviceProcAddr(device, e.name);', 'const PFN_vkVoidFunction p = nullptr; (void)device;')]),
    ('38 require: a missing function called unknown', [('return Error(ErrorCode::NotSupported, std::string(name) + " was not loaded',
                                                        'return Error(ErrorCode::InvalidArgument, std::string(name) + " was not loaded')]),
    ('38 require: an unknown name called missing', [('return Error(ErrorCode::InvalidArgument, std::string(name) + " is not a device extension function");',
                                                     'return Error(ErrorCode::NotSupported, std::string(name) + " is not a device extension function");')]),
    ('38 count: every entry counted', [('n += p != nullptr;', 'n += 1;')]),
]

# Core/Result.hpp (the reference's, with Result's templates written in): {name: [(search, replacement), ...]}.
MH = {
    '12 hasvalue: the error read as the value': [('bool Result<T>::HasValue() const noexcept { return storage_.index()==0u; }',
                                                  'bool Result<T>::HasValue() const noexcept { return storage_.index()==1u; }')],
    '12 hasvalue: Result<void> success read as failure': [('inline bool Result<void>::HasValue() const noexcept { return error_.Code()==ErrorCode::None; }',
                                                           'inline bool Result<void>::HasValue() const noexcept { return error_.Code()!=ErrorCode::None; }')],
    '12 bool: always true': [('template <typename T> Result<T>::operator bool() const noexcept { return HasValue(); }',
                              'template <typename T> Result<T>::operator bool() const noexcept { return true; }')],
    '13 value: the && version without std::move': [('template <typename T> T&& Result<T>::Value() && { return std::get<T>(std::move(storage_)); }',
                                                    'template <typename T> T&& Result<T>::Value() && { return std::get<T>(storage_); }')],
    '14 valueor: no HasValue first': [('{ return HasValue()?std::get<T>(storage_):std::move(f); }', '{ return std::get<T>(storage_); }')],
    '35 moveinto: a new error, without its frames': [('if (!HasValue()) return Result<void>{std::get<Error>(std::move(storage_))};',
                                                      'if (!HasValue()) return Result<void>{Error{std::get<Error>(storage_).Code(), std::get<Error>(storage_).Detail()}};')],
}

for name, pairs in M:
    for a, _ in pairs: assert REF.count(a) == 1, (name, REF.count(a), a[:80])
for name, pairs in MH.items():
    for a, _ in pairs: assert HDR.count(a) == 1, (name, HDR.count(a), a[:80])

if os.environ.get('DRYRUN'):
    print(f'{len(M)} mutations of refimpl.cpp and {len(MH)} of Result.hpp: every search string found exactly once'); sys.exit(0)

W = Path(tempfile.mkdtemp(prefix='mut10-'))
shutil.copytree(C / 'frg', W / 'frg', ignore=shutil.ignore_patterns('build'))
for d in ('lessons', 'apps', 'progress'): (W / d).mkdir()
shutil.copytree(C / 'tools' / 'course', W / 'tools' / 'course')
for f in (C / 'lessons').glob('*.html'): (W / 'lessons' / f.name).touch()
for f in (W / 'frg' / 'src').rglob('*.cpp'): f.unlink()
for f in (H / 'include').rglob('*.hpp'):                       # the reference's headers, its templates written in
    (W / 'frg' / 'include' / f.relative_to(H / 'include')).parent.mkdir(parents=True, exist_ok=True)
    shutil.copy(f, W / 'frg' / 'include' / f.relative_to(H / 'include'))
HDR_PATH = W / 'frg' / 'include' / 'Core' / 'Result.hpp'
# As from a Windows prompt: Git's Unix folders off PATH, or `find` and `sort` in the .bat resolve to the Unix tools.
PATH = [p for p in os.environ['PATH'].split(os.pathsep)
        if not any(s in p.lower().replace('\\', '/') + '/' for s in ('/git/usr/', '/git/mingw64/', '/git/bin/'))]
env = {**os.environ, 'PATH': os.pathsep.join(PATH), 'FRG_NO_RECORD': '1'}


def run(ref, hdr):
    (W / 'frg' / 'src' / 'Reference.cpp').write_text(ref, encoding='utf-8')
    HDR_PATH.write_text(hdr, encoding='utf-8')
    r = subprocess.run(['cmd', '/c', str(W / 'frg' / 'TestEngine.bat'), '10'] + (['sanitize'] if os.environ.get('SANITIZE') else []), cwd=W / 'frg', capture_output=True, text=True,
                       errors='replace', env=env)
    lines = r.stdout.splitlines()
    passing = next((l.strip() for l in lines if re.match(r'^\s+\d+ of \d+ passing', l)), None)
    failed = [l.strip() for l in lines if l.startswith('  FAILED') or l.startswith('  CRASHED')]
    if 'BUILD FAILED' in lines:      # cl's first error, without its folder: "file(line): error Cnnnn: ..."
        err = next((re.sub(r'^.*\\frg\\', '', l.strip()) for l in lines if re.search(r'error C\d', l)), 'see build.log')
        return 'NOT BUILT', 'BUILD FAILED', [err[:200]]
    if passing is None and any('they crashed' in l for l in lines):
        return 'CAUGHT', 'the run crashed', [next(l.strip() for l in lines if 'they crashed' in l)]
    if passing is None:              # neither a count nor a crash: say what the run ended with
        said = [l.strip() for l in (r.stdout + r.stderr).splitlines() if l.strip()]
        return 'NO COUNT', 'no count', [l for l in said if 'AddressSanitizer' in l and 'building' not in l][:2] or said[-6:]
    return ('CAUGHT' if failed else 'MISSED'), (passing or 'no count').split('.')[0], failed


ONLY = os.environ.get('ONLY', '')
k, n = (int(x) for x in os.environ.get('PART', '1/1').split('/'))
REPEAT = int(os.environ.get('REPEAT', '1'))
JOBS = [(name, pairs, False) for name, pairs in M] + [(name, pairs, True) for name, pairs in MH.items()]
JOBS = [j for i, j in enumerate(JOBS) if i % n == k - 1 and (not ONLY or j[0] in ONLY.split('|'))]
if k == 1:
    v, p, f = run(REF, HDR)
    print(f'{"unchanged":40s} {p}  {f}', flush=True)
for name, pairs, header in JOBS:
    for _ in range(REPEAT):
        text = HDR if header else REF
        for a, b in pairs: text = text.replace(a, b)
        v, p, f = run(REF, text) if header else run(text, HDR)
        print(f'{name:40s} {v} {p}  {f}', flush=True)
shutil.rmtree(W, ignore_errors=True)
